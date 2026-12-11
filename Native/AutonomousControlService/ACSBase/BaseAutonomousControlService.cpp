//
// BaseAutonomousControlService.cpp
//
// Library: ACSBase
// Package: AutonomousControlService
// Module:  ACSBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "ACSBase.h"
#include "BaseAutonomousControlService.h"

#include <B1Base/B1TickUtil.h>
#include <B1Redic/B1RedisDirectClient.h>

#include <E1Base/E1Consts.h>
#include <E1Base/E1ProductIdentifier.h>
#include <E1Network/E1BaseProtocol.h>
#include <E1ServiceArbitration/E1ACSMsgHeldPermitsReq.h>
#include <E1ServiceArbitration/E1ACSMsgHeldPermitsRsp.h>
#include <E1ServiceArbitration/E1ACSMsgPermitReq.h>
#include <E1ServiceArbitration/E1ACSMsgPermitReturnReq.h>
#include <E1ServiceArbitration/E1ACSMsgPermitReturnRsp.h>
#include <E1ServiceArbitration/E1ACSMsgPermitRsp.h>
#include <E1ServiceArbitration/E1LeaderConfig.h>
#include <E1ServiceArbitration/E1OASClient.h>
#include <E1ServiceArbitration/E1OASMsgLeaderActiveNtf.h>
#include <E1ServiceArbitration/E1OASMsgRollCallReq.h>
#include <E1ServiceArbitration/E1OASMsgRollCallRsp.h>
#include <E1ServiceArbitration/E1Permit.h>
#include <E1ServiceArbitration/E1ServiceArbitrationMessageAnalyzer.h>

#include <SeraBase/SeraLayout.h>

#include <algorithm>

using namespace Ella;
using namespace Sera;

BaseAutonomousControlService::BaseAutonomousControlService(std::shared_ptr<E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName,
                                                           int32 adminPort)
    : E1BaseService(productIdentifier, version, std::move(buildDate), std::move(systemName))
    , E1BaseClientSessionMessageListener()
    , E1ServiceArbitrationMessageAnalyzerListener()
    , _adminPort(adminPort)
    , _analyzer()
    , _oasClient()
    , _leaderLock()
    , _layout()
    , _leaderAddress()
    , _epoch(0)
    , _heldPermits()
    , _permitRequestNumber(E1BaseProtocol::REQUEST_NUMBER_NONE)
    , _permitResourceIDs()
    , _nextPermitRequestTick(0)
    , _nextSiteInfoCheckTick(0)
{
}

BaseAutonomousControlService::~BaseAutonomousControlService()
{
}

void BaseAutonomousControlService::checkSiteInfo()
{
    const uint64 now = B1TickUtil::currentTick();
    {
        B1AutoLock al(_leaderLock);
        if (now < _nextSiteInfoCheckTick) {
            return;
        }
        _nextSiteInfoCheckTick = now + CONSTS_SITE_INFO_CHECK_INTERVAL;
    }
    auto layout = std::make_shared<SeraLayout>();
    const bool hasLayout = layout->readFromRedis(redisDirectClient());
    E1LeaderConfig config;
    if (config.readFromRedis(redisDirectClient()) != true) {
        return;
    }
    B1String leaderAddress;
    for (const auto& leader : config.leaders()) {
        if (leader.siteWorkerID() == config.activeSiteWorkerID()) {
            leaderAddress = leader.ip().copy();
        }
    }
    bool connect = false;
    bool epochChanged = false;
    {
        B1AutoLock al(_leaderLock);
        if (hasLayout && (nullptr == _layout || _layout->version() != layout->version())) {
            _layout = layout;
            B1LOG("layout: version[%d]", _layout->version());
        }
        if (_epoch != config.epoch()) {
            B1LOG("epoch: %d -> %d", _epoch, config.epoch());
            _epoch = config.epoch();
            epochChanged = true;
        }
        if (leaderAddress.isEmpty() != true && leaderAddress != _leaderAddress) {
            _leaderAddress = leaderAddress.copy();
            connect = true;
        }
    }
    if (connect) {
        B1LOG("connect to the active leader: address[%s]", leaderAddress.cString());
        _oasClient->connect(leaderAddress, E1Consts::PORT_OAS, CONSTS_LEADER_HANDLE_ID);
    }
    else if (epochChanged) {
        requestHeldPermits();
    }
}

void BaseAutonomousControlService::requestHeldPermits()
{
    E1ACSMsgHeldPermitsReq req;
    {
        B1AutoLock al(_leaderLock);
        if (_epoch <= 0) {
            return;
        }
        req.setEpoch(_epoch);
    }
    _oasClient->sendHeldPermitsReq(CONSTS_LEADER_HANDLE_ID, req, CONSTS_REQUEST_TIMEOUT);
}

void BaseAutonomousControlService::onClientSessionHelloResult(int32 handleID, int32 result, const B1String& reason)
{
    B1LOG("leader hello result: result[%d], reason[%s]", result, reason.cString());
    if (E1BaseProtocol::HELLO_RESULT_ACCEPTED == result) {
        requestHeldPermits();
    }
}

void BaseAutonomousControlService::onRecvClientDataTextMessage(int32 handleID, int32 siteWorkerID, B1String&& message)
{
    _analyzer->analyzeMessage(message, siteWorkerID);
}

void BaseAutonomousControlService::onRecvClientDataTextMessageReq(int32 handleID, int32 siteWorkerID, uint32 requestNumber, B1String&& message)
{
    _analyzer->analyzeMessage(message, siteWorkerID, requestNumber);
}

void BaseAutonomousControlService::onClientSessionRequestResult(int32 handleID, uint32 requestNumber, int32 result, B1String&& response)
{
    if (E1BaseProtocol::REQUEST_RESULT_SUCCESS == result) {
        _analyzer->analyzeMessage(response, E1Consts::ID_INVALID, requestNumber);
        return;
    }
    B1AutoLock al(_leaderLock);
    if (requestNumber == _permitRequestNumber) {
        B1LOG("permit request failed: result[%d]", result);
        _permitRequestNumber = E1BaseProtocol::REQUEST_NUMBER_NONE;
        _permitResourceIDs.clear();
        _nextPermitRequestTick = B1TickUtil::currentTick() + CONSTS_PERMIT_RETRY_INTERVAL;
    }
}

bool BaseAutonomousControlService::onMessageE1OASMsgRollCallReq(const E1OASMsgRollCallReq& data, int32 siteWorkerID, uint32 requestNumber)
{
    E1OASMsgRollCallRsp rsp;
    std::vector<int32> resourceIDs;
    if (implCurrentResourceIDs(&resourceIDs) != true) {
        rsp.setResult(E1OASMsgRollCallRsp::RESULT_CHECKING);
    }
    else {
        B1AutoLock al(_leaderLock);
        for (const auto& permit : _heldPermits) {
            if (std::find(resourceIDs.begin(), resourceIDs.end(), permit.first) == resourceIDs.end()) {
                resourceIDs.push_back(permit.first);
            }
        }
        _heldPermits.clear();
        rsp.setResult(E1OASMsgRollCallRsp::RESULT_SUCCESS);
    }
    B1LOG("roll call: epoch[%d], resources[%u]", data.epoch(), static_cast<uint32>(resourceIDs.size()));
    rsp.setResourceIDs(std::move(resourceIDs));
    _oasClient->sendRollCallRsp(CONSTS_LEADER_HANDLE_ID, requestNumber, rsp);
    return true;
}

bool BaseAutonomousControlService::onMessageE1OASMsgLeaderActiveNtf(const E1OASMsgLeaderActiveNtf& data, int32 siteWorkerID, uint32 requestNumber)
{
    B1LOG("leader active: epoch[%d]", data.epoch());
    requestHeldPermits();
    return true;
}

bool BaseAutonomousControlService::onMessageE1ACSMsgPermitRsp(const E1ACSMsgPermitRsp& data, int32 siteWorkerID, uint32 requestNumber)
{
    std::vector<int32> resourceIDs;
    {
        B1AutoLock al(_leaderLock);
        if (requestNumber != _permitRequestNumber) {
            return true;
        }
        _permitRequestNumber = E1BaseProtocol::REQUEST_NUMBER_NONE;
        resourceIDs.swap(_permitResourceIDs);
        if (data.isSuccess()) {
            for (const auto& permit : data.permits()) {
                _heldPermits[permit.resourceID()] = permit.permitNumber();
            }
            B1LOG("permit: %s", data.toString().cString());
        }
        else {
            if (E1ACSMsgPermitRsp::RESULT_NOT_ACTIVE_LEADER == data.result()) {
                _nextSiteInfoCheckTick = 0;
            }
            _nextPermitRequestTick = B1TickUtil::currentTick() + CONSTS_PERMIT_RETRY_INTERVAL;
        }
    }
    implOnPermitResult(resourceIDs, data.result());
    return true;
}

bool BaseAutonomousControlService::onMessageE1ACSMsgPermitReturnRsp(const E1ACSMsgPermitReturnRsp& data, int32 siteWorkerID, uint32 requestNumber)
{
    if (data.isSuccess() != true) {
        B1LOG("permit return failed: result[%d]", data.result());
        B1AutoLock al(_leaderLock);
        _nextSiteInfoCheckTick = 0;
    }
    return true;
}

bool BaseAutonomousControlService::onMessageE1ACSMsgHeldPermitsRsp(const E1ACSMsgHeldPermitsRsp& data, int32 siteWorkerID, uint32 requestNumber)
{
    if (data.isSuccess() != true) {
        return true;
    }
    B1AutoLock al(_leaderLock);
    _heldPermits.clear();
    for (const auto& permit : data.permits()) {
        _heldPermits[permit.resourceID()] = permit.permitNumber();
    }
    B1LOG("held permits: %s", data.toString().cString());
    return true;
}

B1RedisDirectClient* BaseAutonomousControlService::initializeRedisClient(B1RedisDirectClientMessageListener* messageListener)
{
    auto client = new B1RedisDirectClient(messageListener);
    if (client->initialize("127.0.0.1", static_cast<uint16>(_adminPort), 0) != true) {
        delete client;
        return nullptr;
    }
    return client;
}

bool BaseAutonomousControlService::implStart()
{
    if (E1BaseService::implStart() != true) {
        return false;
    }
    _analyzer = std::make_shared<E1ServiceArbitrationMessageAnalyzer>(static_cast<E1ServiceArbitrationMessageAnalyzerListener*>(this));
    if (_analyzer->initialize() != true) {
        return false;
    }
    _oasClient = std::make_shared<E1OASClient>(3, 2000, static_cast<E1BaseClientSessionMessageListener*>(this));
    _oasClient->setHello(productIdentifier()->siteWorkerID(), productIdentifier()->workerID().copy(), version());
    return _oasClient->initialize();
}

bool BaseAutonomousControlService::implWorking()
{
    checkSiteInfo();
    return E1BaseService::implWorking();
}

void BaseAutonomousControlService::implStop()
{
    if (_oasClient) {
        _oasClient->finalize();
    }
    if (_analyzer) {
        _analyzer->finalize();
    }
    E1BaseService::implStop();
}

std::shared_ptr<const SeraLayout> BaseAutonomousControlService::layout() const
{
    B1AutoLock al(_leaderLock);
    return _layout;
}

int32 BaseAutonomousControlService::epoch() const
{
    B1AutoLock al(_leaderLock);
    return _epoch;
}

bool BaseAutonomousControlService::requestPermits(std::vector<int32>&& resourceIDs)
{
    B1AutoLock al(_leaderLock);
    if (E1BaseProtocol::isValidRequestNumber(_permitRequestNumber) || B1TickUtil::currentTick() < _nextPermitRequestTick) {
        return false;
    }
    E1ACSMsgPermitReq req;
    req.setEpoch(_epoch);
    req.setResourceIDs(std::vector<int32>(resourceIDs));
    _permitRequestNumber = _oasClient->sendPermitReq(CONSTS_LEADER_HANDLE_ID, req, CONSTS_REQUEST_TIMEOUT);
    if (E1BaseProtocol::isValidRequestNumber(_permitRequestNumber) != true) {
        _nextPermitRequestTick = B1TickUtil::currentTick() + CONSTS_PERMIT_RETRY_INTERVAL;
        return false;
    }
    _permitResourceIDs = std::move(resourceIDs);
    return true;
}

void BaseAutonomousControlService::returnPermitsExcept(const std::vector<int32>& keptResourceIDs)
{
    E1ACSMsgPermitReturnReq req;
    {
        B1AutoLock al(_leaderLock);
        if (E1BaseProtocol::isValidRequestNumber(_permitRequestNumber)) {
            return;
        }
        for (auto itr = _heldPermits.begin(); itr != _heldPermits.end();) {
            if (std::find(keptResourceIDs.begin(), keptResourceIDs.end(), itr->first) == keptResourceIDs.end()) {
                req.addPermit(E1Permit(itr->first, itr->second));
                itr = _heldPermits.erase(itr);
            }
            else {
                ++itr;
            }
        }
        if (req.permits().empty()) {
            return;
        }
        req.setEpoch(_epoch);
    }
    B1LOG("return permits: %s", req.toString().cString());
    _oasClient->sendPermitReturnReq(CONSTS_LEADER_HANDLE_ID, req, CONSTS_REQUEST_TIMEOUT);
}

std::map<int32, int32> BaseAutonomousControlService::heldPermits() const
{
    B1AutoLock al(_leaderLock);
    return _heldPermits;
}
