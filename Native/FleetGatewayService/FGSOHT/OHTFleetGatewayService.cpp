//
// OHTFleetGatewayService.cpp
//
// Library: FGSOHT
// Package: FleetGatewayService
// Module:  FGSOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "FGSOHT.h"
#include "OHTFleetGatewayService.h"
#include "FGSAMHSServerOHT.h"

#include <B1Base/B1TickUtil.h>
#include <B1Base/B1Time.h>
#include <B1Redic/B1RedisDirectClient.h>
#include <B1SEM/B1AMHSCarrierTransferState.h>
#include <B1SEM/B1AMHSStates.h>
#include <B1SEM/B1AMHSTransferCommand.h>

#include <E1Base/E1Consts.h>
#include <E1Network/E1BaseProtocol.h>
#include <E1Service/E1RegistrationList.h>

#include <GEMDataOHTStandard/OHTAMHSDataRepositoryStandard.h>

#include <SeraBase/SeraLayout.h>
#include <SeraBase/SeraPort.h>
#include <SeraBase/SeraProductIdentifier.h>
#include <SeraOHT/SeraOHTACSMsgTransferEventNtf.h>
#include <SeraOHT/SeraOHTFGSMsgTransferReq.h>
#include <SeraOHT/SeraOHTFGSMsgTransferRsp.h>
#include <SeraOHT/SeraOHTHostTaskInfo.h>
#include <SeraOHT/SeraOHTMessageAnalyzer.h>
#include <SeraOHT/SeraOHTState.h>
#include <SeraOHT/SeraOHTStateMsg.h>

#include <algorithm>
#include <iterator>
#include <set>

using namespace Ella;
using namespace Sera;

OHTFleetGatewayService::OHTFleetGatewayService(std::shared_ptr<E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName,
                                               int32 adminPort, int32 hostPort)
    : AMHSFleetGatewayService(productIdentifier, version, std::move(buildDate), std::move(systemName), adminPort, hostPort)
    , SeraOHTMessageAnalyzerListener()
    , _analyzer()
    , _ohtSiteWorkerIDs()
    , _siteWorkerIDs()
    , _disconnectedTicks()
    , _disconnectAlarms()
    , _nextDispatchTick(0)
    , _transferLock()
    , _hostTasks()
    , _taskSteps()
    , _transferRequests()
    , _rejectedTicks()
    , _transferProgressTicks()
    , _stayingAlarms()
    , _transferRetryTicks()
    , _ohtStates()
{
}

OHTFleetGatewayService::~OHTFleetGatewayService()
{
}

bool OHTFleetGatewayService::onMessageSeraOHTFGSMsgTransferRsp(const SeraOHTFGSMsgTransferRsp& data, int32 siteWorkerID, uint32 requestNumber)
{
    B1LOG("transfer rsp: site_worker_id[%d], %s", siteWorkerID, data.toString().cString());
    int64 taskID = E1Consts::ID_INVALID;
    {
        B1AutoLock al(_transferLock);
        auto itr = _transferRequests.find(std::make_pair(siteWorkerID, requestNumber));
        if (itr == _transferRequests.end()) {
            return true;
        }
        taskID = itr->second;
        _transferRequests.erase(itr);
        auto task = _hostTasks.find(taskID);
        if (task == _hostTasks.end()) {
            return true;
        }
        if (task->second->siteWorkerID() != siteWorkerID) {
            return true;
        }
        if (data.isSuccess() != true) {
            _rejectedTicks[siteWorkerID] = B1TickUtil::currentTick() + CONSTS_REJECTED_VEHICLE_INTERVAL;
            if (static_cast<int32>(B1AMHSSEM::TRANSFER_COMMAND_STATE::NOT_ACTIVE_QUEUED) == task->second->transferState()) {
                task->second->setSiteWorkerID(E1Consts::ID_INVALID);   //  queued again.
                task->second->writeToRedis(redisDirectClient());
                _transferRetryTicks.erase(taskID);
            }
            else {
                B1LOG("accepted transfer is rejected now: task_id[%lld], site_worker_id[%d], result[%d]", taskID, siteWorkerID, data.result());
            }
            return true;
        }
    }
    acceptTransfer(taskID, siteWorkerID);
    return true;
}

void OHTFleetGatewayService::acceptTransfer(int64 taskID, int32 siteWorkerID)
{
    {
        B1AutoLock al(_transferLock);
        auto task = _hostTasks.find(taskID);
        if (task == _hostTasks.end() || static_cast<int32>(B1AMHSSEM::TRANSFER_COMMAND_STATE::NOT_ACTIVE_QUEUED) != task->second->transferState()) {
            return;
        }
        task->second->setTransferState(static_cast<int32>(B1AMHSSEM::TRANSFER_COMMAND_STATE::NOT_ACTIVE_WAITING));
        task->second->writeToRedis(redisDirectClient());
        setTransferProceeded(taskID);
    }
    ohtAMHSServer()->setTransferCommandStateWaiting(taskID);
    ohtAMHSServer()->setVehicleStateEnroute(siteWorkerID);
}

bool OHTFleetGatewayService::onMessageSeraOHTACSMsgTransferEventNtf(const SeraOHTACSMsgTransferEventNtf& data, int32 siteWorkerID, uint32 requestNumber)
{
    SeraOHTACSMsgTransferEventNtf ntf;
    ntf.setSiteWorkerID(siteWorkerID);
    ntf.setSerialNumber(data.serialNumber());
    ntf.setCommandID(data.commandID().copy());
    ntf.setStep(data.step());
    ntf.setResult(data.result());
    ntf.setCarrierID(data.carrierID().copy());
    ntf.setPortID(data.portID());
    ntf.setLocationID(data.locationID());
    ntf.setTime(data.time());
    ntf.setMicrosecond(data.microsecond());
    if (publishEventMessage(ntf) != true) {
        B1LOG("publish transfer event failed: %s", ntf.toString().cString());
    }
    processTransferEvent(data, siteWorkerID);
    return true;
}

bool OHTFleetGatewayService::onMessageSeraOHTStateMsg(const SeraOHTStateMsg& data, int32 siteWorkerID, uint32 requestNumber)
{
    const SeraOHTState* state = data.toObject();
    if (nullptr == state) {
        return true;
    }
    if (state->writeWorkerToRedis(redisDirectClient(), siteWorkerID) != true) {
        B1LOG("write OHT state failed: site_worker_id[%d]", siteWorkerID);
    }
    auto copied = std::make_shared<SeraOHTState>();
    copied->setState(state->state());
    copied->setLocationID(state->locationID());
    copied->setCommandID(state->commandID().copy());
    copied->setTransferStep(state->transferStep());
    copied->setCarrierID(state->carrierID().copy());
    B1AutoLock al(_transferLock);
    _ohtStates[siteWorkerID] = copied;
    return true;
}

bool OHTFleetGatewayService::readOHTSiteWorkerIDs()
{
    E1RegistrationList registrationList;
    if (registrationList.readFromRedis(redisDirectClient()) != true) {
        B1LOG("read registration list failed");
        return false;
    }
    _ohtSiteWorkerIDs.clear();
    _siteWorkerIDs.clear();
    for (const auto& worker : registrationList.workers()) {
        if (worker.isWithdrawn()) {
            continue;
        }
        _siteWorkerIDs.push_back(worker.siteWorkerID());
        if (SeraProductIdentifier::SERA_TYPE_OHT == worker.type()) {
            _ohtSiteWorkerIDs.push_back(worker.siteWorkerID());
        }
    }
    return true;
}

void OHTFleetGatewayService::checkWorkerConnections()
{
    const uint64 now = B1TickUtil::currentTick();
    for (int32 siteWorkerID : _siteWorkerIDs) {
        auto alarm = _disconnectAlarms.find(siteWorkerID);
        if (isWorkerConnected(siteWorkerID)) {
            _disconnectedTicks.erase(siteWorkerID);
            if (alarm != _disconnectAlarms.end()) {
                clearAlarm(alarm->second);
                _disconnectAlarms.erase(alarm);
            }
            continue;
        }
        auto disconnected = _disconnectedTicks.find(siteWorkerID);
        if (disconnected == _disconnectedTicks.end()) {
            _disconnectedTicks[siteWorkerID] = now;
        }
        else if (alarm == _disconnectAlarms.end() && B1TickUtil::diffTick(disconnected->second, now) >= CONSTS_DISCONNECT_ALARM_DELAY) {
            const int64 serialNumber = publishAlarm(ALARM_WORKER_DISCONNECTED, siteWorkerID);
            if (serialNumber != E1Consts::ID_INVALID) {
                _disconnectAlarms[siteWorkerID] = serialNumber;
            }
        }
    }
}

void OHTFleetGatewayService::checkStayingTransfers()
{
    std::vector<int64> clearedSerialNumbers;
    std::vector<std::pair<int64, int32> > stayingTasks; //  vector<pair<task_id, site_worker_id> >
    {
        B1AutoLock al(_transferLock);
        const uint64 now = B1TickUtil::currentTick();
        for (auto itr = _stayingAlarms.begin(); itr != _stayingAlarms.end();) {
            auto progress = _transferProgressTicks.find(itr->first);
            if (_hostTasks.find(itr->first) == _hostTasks.end() || progress == _transferProgressTicks.end() ||
                B1TickUtil::diffTick(progress->second, now) < CONSTS_TRANSFER_STAYING_TIMEOUT) {
                clearedSerialNumbers.push_back(itr->second);
                itr = _stayingAlarms.erase(itr);
            }
            else {
                ++itr;
            }
        }
        for (auto itr = _transferProgressTicks.begin(); itr != _transferProgressTicks.end();) {
            itr = _hostTasks.find(itr->first) == _hostTasks.end() ? _transferProgressTicks.erase(itr) : std::next(itr);
        }
        for (const auto& task : _hostTasks) {
            auto progress = _transferProgressTicks.find(task.first);
            if (progress == _transferProgressTicks.end()) {
                _transferProgressTicks[task.first] = now;
            }
            else if (_stayingAlarms.find(task.first) == _stayingAlarms.end() && B1TickUtil::diffTick(progress->second, now) >= CONSTS_TRANSFER_STAYING_TIMEOUT) {
                stayingTasks.push_back(std::make_pair(task.first, task.second->siteWorkerID()));
            }
        }
    }
    for (int64 serialNumber : clearedSerialNumbers) {
        clearAlarm(serialNumber);
    }
    for (const auto& staying : stayingTasks) {
        B1LOG("transfer staying: task_id[%lld], site_worker_id[%d]", staying.first, staying.second);
        const int64 serialNumber = publishAlarm(ALARM_TRANSFER_STAYING, staying.second);
        if (serialNumber != E1Consts::ID_INVALID) {
            B1AutoLock al(_transferLock);
            _stayingAlarms[staying.first] = serialNumber;
        }
    }
}

void OHTFleetGatewayService::setTransferProceeded(int64 taskID)
{
    _transferProgressTicks[taskID] = B1TickUtil::currentTick();
}

bool OHTFleetGatewayService::implOnAlarmClearReq(int32 code, int64 serialNumber)
{
    return code != ALARM_WORKER_DISCONNECTED;
}

bool OHTFleetGatewayService::readHostTasks(std::map<int64, std::shared_ptr<B1AMHSCarrierTransferState> >* transfers, std::set<int32>* assignedVehicleIDs)
{
    const B1String sampleKey = SeraOHTHostTaskInfo::redisKey(0);
    std::set<B1String> keys;
    if (redisDirectClient()->scan(sampleKey.substring(0, sampleKey.length() - 1) + "*", &keys) != true) {
        B1LOG("scan host tasks failed");
        return false;
    }
    B1AutoLock al(_transferLock);
    for (const auto& key : keys) {
        const int64 taskID = key.substring(key.find(":") + 1).toInt64();
        auto task = std::make_shared<SeraOHTHostTaskInfo>(taskID);
        if (task->readFromRedis(redisDirectClient()) != true) {
            B1LOG("read host task failed: key[%s]", key.cString());
            continue;
        }
        const auto transferState = static_cast<B1AMHSSEM::TRANSFER_COMMAND_STATE>(task->transferState());
        if (task->siteWorkerID() != E1Consts::ID_INVALID && transferState != B1AMHSSEM::TRANSFER_COMMAND_STATE::NOT_ACTIVE_QUEUED) {
            assignedVehicleIDs->insert(task->siteWorkerID());
        }
        const bool transferring = B1AMHSSEM::TRANSFER_COMMAND_STATE::ACTIVE_TRANSFERRING == transferState;
        if (transferring) {
            _taskSteps[taskID] = SeraOHTACSMsgTransferEventNtf::STEP_ACQUIRE_COMPLETED;
        }
        (*transfers)[taskID] = std::make_shared<B1AMHSCarrierTransferState>(
            transferring ? B1AMHSSEM::CARRIER_STATE::INSTALLED_TRANSFERRING : B1AMHSSEM::CARRIER_STATE::INSTALLED_WAIT_IN, transferState);
        _hostTasks[taskID] = task;
        B1LOG("host task restored: task_id[%lld], command_id[%s], site_worker_id[%d], transfer_state[%d]",
              taskID, task->hostCommandID().cString(), task->siteWorkerID(), task->transferState());
    }
    return true;
}

FGSAMHSServerOHT* OHTFleetGatewayService::ohtAMHSServer() const
{
    return static_cast<FGSAMHSServerOHT*>(amhsServer());
}

void OHTFleetGatewayService::dispatch()
{
    if (ohtAMHSServer()->isSystemStatePausing()) {
        bool active = false;
        {
            B1AutoLock al(_transferLock);
            for (const auto& task : _hostTasks) {
                active |= task.second->siteWorkerID() != E1Consts::ID_INVALID;
            }
        }
        if (active != true) {
            ohtAMHSServer()->setSystemStatePaused();
        }
        return;
    }
    if (ohtAMHSServer()->isSystemStateAuto() != true || ohtAMHSServer()->isSessionEmpty()) {
        return;
    }
    std::vector<std::shared_ptr<SeraOHTHostTaskInfo> > queued;
    std::map<int32, int32> idleLocations;   //  map<site_worker_id, location_id>
    {
        B1AutoLock al(_transferLock);
        std::set<int32> busyVehicles;
        const uint64 now = B1TickUtil::currentTick();
        for (const auto& rejected : _rejectedTicks) {
            if (now < rejected.second) {
                busyVehicles.insert(rejected.first);
            }
        }
        for (const auto& task : _hostTasks) {
            if (task.second->siteWorkerID() != E1Consts::ID_INVALID) {
                busyVehicles.insert(task.second->siteWorkerID());
            }
            else {
                queued.push_back(task.second);
            }
        }
        for (int32 siteWorkerID : _ohtSiteWorkerIDs) {
            auto state = _ohtStates.find(siteWorkerID);
            if (busyVehicles.find(siteWorkerID) != busyVehicles.end() || state == _ohtStates.end() ||
                state->second->state() != SeraOHTState::ZONE_STATE_IN_SERVICE || state->second->transferStep() != SeraOHTACSMsgTransferEventNtf::STEP_NONE ||
                state->second->carrierID().isEmpty() != true || layout()->waitingBehindParkingExit(state->second->locationID())) {
                continue;
            }
            idleLocations[siteWorkerID] = state->second->locationID();
        }
    }
    std::stable_sort(queued.begin(), queued.end(), [](const std::shared_ptr<SeraOHTHostTaskInfo>& l, const std::shared_ptr<SeraOHTHostTaskInfo>& r) {
        return l->priority() > r->priority();
    });
    for (const auto& task : queued) {
        const SeraPort* sourcePort = layout()->findPort(task->sourcePortID());
        if (nullptr == sourcePort) {
            continue;
        }
        std::vector<std::pair<int32, int32> > candidates;   //  vector<pair<length, site_worker_id> >
        for (const auto& idle : idleLocations) {
            std::vector<int32> path;
            int32 length = 0;
            if (layout()->shortestPath(idle.second, sourcePort->locationID(), &path, &length)) {
                candidates.push_back(std::make_pair(length, idle.first));
            }
        }
        std::sort(candidates.begin(), candidates.end());
        for (const auto& candidate : candidates) {
            SeraOHTFGSMsgTransferReq req;
            req.setCommandID(task->commandID().copy());
            req.setCarrierID(task->carrierID().copy());
            req.setSourcePortID(task->sourcePortID());
            req.setDestPortID(task->destPortID());
            idleLocations.erase(candidate.second);
            if (requestTransfer(candidate.second, req, task->taskID())) {
                B1LOG("dispatch: task_id[%lld], site_worker_id[%d], length[%d]", task->taskID(), candidate.second, candidate.first);
                break;
            }
        }
    }
}

void OHTFleetGatewayService::processTransferEvent(const SeraOHTACSMsgTransferEventNtf& data, int32 siteWorkerID)
{
    const int64 taskID = findTaskIDByCommandID(data.commandID());
    if (E1Consts::ID_INVALID == taskID) {
        B1LOG("transfer event of no task: site_worker_id[%d], %s", siteWorkerID, data.toString().cString());
        return;
    }
    int32 lastStep = SeraOHTACSMsgTransferEventNtf::STEP_NONE;
    {
        B1AutoLock al(_transferLock);
        auto task = _hostTasks.find(taskID);
        if (task == _hostTasks.end() || task->second->siteWorkerID() != siteWorkerID) {
            B1LOG("transfer event of an OHT not assigned: site_worker_id[%d], %s", siteWorkerID, data.toString().cString());
            return;
        }
        auto step = _taskSteps.find(taskID);
        if (step != _taskSteps.end()) {
            lastStep = step->second;
        }
    }
    const bool completed = SeraOHTACSMsgTransferEventNtf::STEP_TRANSFER_COMPLETED == data.step();
    if (completed != true && data.step() <= lastStep) {
        return;
    }
    acceptTransfer(taskID, siteWorkerID);
    if (completed != true || SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_SUCCESS == data.result()) {
        for (int32 step = lastStep + 1; step < data.step(); ++step) {
            B1LOG("transfer step not reported: task_id[%lld], site_worker_id[%d], step[%d]", taskID, siteWorkerID, step);
            processTransferStep(taskID, siteWorkerID, step, SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_SUCCESS);
        }
    }
    processTransferStep(taskID, siteWorkerID, data.step(), data.result());
}

void OHTFleetGatewayService::processTransferStep(int64 taskID, int32 siteWorkerID, int32 step, int32 result)
{
    bool active = false;
    {
        B1AutoLock al(_transferLock);
        if (step != SeraOHTACSMsgTransferEventNtf::STEP_TRANSFER_COMPLETED) {
            _taskSteps[taskID] = step;
        }
        setTransferProceeded(taskID);
        auto task = _hostTasks.find(taskID);
        if (task != _hostTasks.end()) {
            if (SeraOHTACSMsgTransferEventNtf::STEP_ACQUIRE_COMPLETED == step) {
                task->second->setTransferState(static_cast<int32>(B1AMHSSEM::TRANSFER_COMMAND_STATE::ACTIVE_TRANSFERRING));
            }
            else if (SeraOHTACSMsgTransferEventNtf::STEP_TRANSFER_COMPLETED == step) {
                task->second->setResultCode(result);
            }
            active = static_cast<int32>(B1AMHSSEM::TRANSFER_COMMAND_STATE::ACTIVE_TRANSFERRING) == task->second->transferState();
            task->second->writeToRedis(redisDirectClient());
        }
    }
    switch (step) {
        case SeraOHTACSMsgTransferEventNtf::STEP_SOURCE_ARRIVED:
        case SeraOHTACSMsgTransferEventNtf::STEP_DEST_ARRIVED:
            ohtAMHSServer()->setVehicleStateParked(siteWorkerID);
            break;
        case SeraOHTACSMsgTransferEventNtf::STEP_ACQUIRE_STARTED:
            ohtAMHSServer()->setVehicleStateAcquiring(siteWorkerID);
            break;
        case SeraOHTACSMsgTransferEventNtf::STEP_ACQUIRE_COMPLETED:
            ohtAMHSServer()->setCarrierStateTransferring(taskID);
            ohtAMHSServer()->setVehicleStateParked(siteWorkerID);
            ohtAMHSServer()->setTransferCommandStateTransferring(taskID);
            ohtAMHSServer()->setVehicleStateEnroute(siteWorkerID);
            break;
        case SeraOHTACSMsgTransferEventNtf::STEP_DEPOSIT_STARTED:
            ohtAMHSServer()->setVehicleStateDepositing(siteWorkerID);
            break;
        case SeraOHTACSMsgTransferEventNtf::STEP_DEPOSIT_COMPLETED:
            ohtAMHSServer()->setVehicleStateParked(siteWorkerID);
            ohtAMHSServer()->setCarrierStateCompleted(taskID);
            break;
        case SeraOHTACSMsgTransferEventNtf::STEP_TRANSFER_COMPLETED: {
            ohtAMHSServer()->setVehicleStateNotAssigned(siteWorkerID);
            if (active) {
                ohtAMHSServer()->setTransferCommandStateNone(taskID);
            }
            else {
                ohtAMHSServer()->sendTransferCompleted(taskID);
            }
            ohtAMHSServer()->removeTransfer(taskID);
            B1AutoLock al(_transferLock);
            _hostTasks.erase(taskID);
            _taskSteps.erase(taskID);
            _transferRetryTicks.erase(taskID);
            redisDirectClient()->del(SeraOHTHostTaskInfo::redisKey(taskID));
            break;
        }
        default:
            break;
    }
}

int64 OHTFleetGatewayService::findTaskIDByCommandID(const B1String& commandID) const
{
    B1AutoLock al(_transferLock);
    for (const auto& task : _hostTasks) {
        if (task.second->commandID() == commandID) {
            return task.first;
        }
    }
    return E1Consts::ID_INVALID;
}

B1String OHTFleetGatewayService::portName(int32 portID) const
{
    auto port = layout()->findPort(portID);
    return port ? port->portName().copy() : B1String();
}

std::shared_ptr<FGSAMHSServer> OHTFleetGatewayService::implCreateAMHSServer()
{
    std::map<int64, std::shared_ptr<B1AMHSCarrierTransferState> > transfers;
    std::set<int32> assignedVehicleIDs;
    if (readOHTSiteWorkerIDs() != true || readHostTasks(&transfers, &assignedVehicleIDs) != true) {
        return nullptr;
    }
    auto ohtSiteWorkerIDs = _ohtSiteWorkerIDs;
    return std::make_shared<FGSAMHSServerOHT>(this, std::move(ohtSiteWorkerIDs), std::move(transfers), std::move(assignedVehicleIDs));
}

void OHTFleetGatewayService::implOnRecvWorkerMessage(int32 siteWorkerID, const B1String& message, uint32 requestNumber)
{
    if (E1MessageAnalyzer::MESSAGE_IGNORED == _analyzer->analyzeMessage(message, siteWorkerID, requestNumber)) {
        B1LOG("unknown worker message: site_worker_id[%d], message[%s]", siteWorkerID, message.cString());
    }
}

void OHTFleetGatewayService::implOnWorkerRequestResult(int32 siteWorkerID, uint32 requestNumber, int32 result, B1String&& response)
{
    if (E1BaseProtocol::REQUEST_RESULT_SUCCESS == result) {
        _analyzer->analyzeMessage(response, siteWorkerID, requestNumber);
        return;
    }
    B1AutoLock al(_transferLock);
    auto itr = _transferRequests.find(std::make_pair(siteWorkerID, requestNumber));
    if (itr == _transferRequests.end()) {
        return;
    }
    B1LOG("transfer request failed: site_worker_id[%d], task_id[%lld], result[%d]: requested again", siteWorkerID, itr->second, result);
    _transferRequests.erase(itr);
}

bool OHTFleetGatewayService::implStart()
{
    _analyzer = std::make_shared<SeraOHTMessageAnalyzer>(static_cast<SeraOHTMessageAnalyzerListener*>(this));
    if (_analyzer->initialize() != true) {
        B1LOG("initialize analyzer failed");
        return false;
    }
    return AMHSFleetGatewayService::implStart();
}

bool OHTFleetGatewayService::implWorking()
{
    const uint64 now = B1TickUtil::currentTick();
    if (_nextDispatchTick <= now) {
        _nextDispatchTick = now + CONSTS_DISPATCH_INTERVAL;
        checkWorkerConnections();
        checkStayingTransfers();
        requestTransfersAgain();
        dispatch();
    }
    return AMHSFleetGatewayService::implWorking();
}

void OHTFleetGatewayService::implStop()
{
    AMHSFleetGatewayService::implStop();
    if (_analyzer) {
        _analyzer->finalize();
    }
}

bool OHTFleetGatewayService::requestTransfer(int32 siteWorkerID, const SeraOHTFGSMsgTransferReq& req, int64 taskID)
{
    B1AutoLock al(_transferLock);
    const uint32 requestNumber = sendMessageReq(siteWorkerID, req, CONSTS_TRANSFER_REQUEST_TIMEOUT);
    if (E1BaseProtocol::isValidRequestNumber(requestNumber) != true) {
        B1LOG("transfer request not sent: site_worker_id[%d], %s", siteWorkerID, req.toString().cString());
        return false;
    }
    _transferRequests[std::make_pair(siteWorkerID, requestNumber)] = taskID;
    _transferRetryTicks[taskID] = B1TickUtil::currentTick() + CONSTS_TRANSFER_RETRY_INTERVAL;
    auto task = _hostTasks.find(taskID);
    if (task != _hostTasks.end() && task->second->siteWorkerID() != siteWorkerID) {
        task->second->setSiteWorkerID(siteWorkerID);
        task->second->writeToRedis(redisDirectClient());
        setTransferProceeded(taskID);
    }
    return true;
}

void OHTFleetGatewayService::requestTransfersAgain()
{
    std::vector<std::shared_ptr<SeraOHTHostTaskInfo> > tasks;
    {
        B1AutoLock al(_transferLock);
        const uint64 now = B1TickUtil::currentTick();
        std::set<int64> waitingTaskIDs;
        for (const auto& request : _transferRequests) {
            waitingTaskIDs.insert(request.second);
        }
        for (const auto& task : _hostTasks) {
            const int32 siteWorkerID = task.second->siteWorkerID();
            if (E1Consts::ID_INVALID == siteWorkerID || waitingTaskIDs.find(task.first) != waitingTaskIDs.end()) {
                continue;
            }
            auto retry = _transferRetryTicks.find(task.first);
            if (retry != _transferRetryTicks.end() && now < retry->second) {
                continue;
            }
            auto state = _ohtStates.find(siteWorkerID);
            const bool reported = state != _ohtStates.end() && state->second->commandID() == task.second->commandID();
            if (reported && static_cast<int32>(B1AMHSSEM::TRANSFER_COMMAND_STATE::NOT_ACTIVE_QUEUED) != task.second->transferState()) {
                continue;
            }
            _transferRetryTicks[task.first] = now + CONSTS_TRANSFER_RETRY_INTERVAL;
            tasks.push_back(task.second);
        }
    }
    for (const auto& task : tasks) {
        SeraOHTFGSMsgTransferReq req;
        req.setCommandID(task->commandID().copy());
        req.setCarrierID(task->carrierID().copy());
        req.setSourcePortID(task->sourcePortID());
        req.setDestPortID(task->destPortID());
        if (requestTransfer(task->siteWorkerID(), req, task->taskID())) {
            B1LOG("transfer requested again: task_id[%lld], site_worker_id[%d]", task->taskID(), task->siteWorkerID());
        }
    }
}

B1GEMDataHCACK::VALUE OHTFleetGatewayService::addHostTask(const B1AMHSTransferCommand& command)
{
    auto sourcePort = layout()->findPortByName(command._sourcePort);
    auto destPort = layout()->findPortByName(command._destPort);
    if (nullptr == sourcePort || nullptr == destPort) {
        return B1GEMDataHCACK::VALUE_AT_LEAST_ONE_PARAMETER_IS_INVALID;
    }
    int64 taskID = E1Consts::ID_INVALID;
    {
        B1AutoLock al(_transferLock);
        for (const auto& task : _hostTasks) {
            if (task.second->hostCommandID() == command._commandID) {
                return B1GEMDataHCACK::VALUE_REJECTED_ALREADY_IN_DESIRED_CONDITION;
            }
            if (task.second->carrierID() == command._carrierID) {
                return B1GEMDataHCACK::VALUE_CAN_NOT_PERFORM_NOW;
            }
        }
        taskID = generateSerialNumber();
        if (E1Consts::ID_INVALID == taskID) {
            return B1GEMDataHCACK::VALUE_CAN_NOT_PERFORM_NOW;
        }
        int64 second = 0;
        int32 microsecond = 0;
        B1Time::getCurrentTime(&second, &microsecond);
        auto task = std::make_shared<SeraOHTHostTaskInfo>(taskID);
        task->setHostCommandID(command._commandID.copy());
        task->setPriority(command._priority);
        task->setCarrierID(command._carrierID.copy());
        task->setSourcePortID(sourcePort->portID());
        task->setDestPortID(destPort->portID());
        task->setCommandID(B1String::formatAs("%032llx", taskID));
        task->setTransferState(static_cast<int32>(B1AMHSSEM::TRANSFER_COMMAND_STATE::NOT_ACTIVE_QUEUED));
        task->setReceivedTime(second);
        task->setReceivedMicrosecond(microsecond);
        task->writeToRedis(redisDirectClient());
        _hostTasks[taskID] = task;
    }
    ohtAMHSServer()->addTransfer(taskID);
    return B1GEMDataHCACK::VALUE_ACKNOWLEDGED_COMMAND_WILL_BE_PERFORMED_WITH_COMPLETION_SIGNALED_LATER_BY_AN_EVENT;
}

int64 OHTFleetGatewayService::findTaskIDOfVehicle(int32 siteWorkerID) const
{
    B1AutoLock al(_transferLock);
    for (const auto& task : _hostTasks) {
        if (task.second->siteWorkerID() == siteWorkerID) {
            return task.first;
        }
    }
    return E1Consts::ID_INVALID;
}

bool OHTFleetGatewayService::findTransferInfo(int64 taskID, OHTAMHSTransferInfo* info) const
{
    B1AutoLock al(_transferLock);
    auto task = _hostTasks.find(taskID);
    if (task == _hostTasks.end()) {
        return false;
    }
    auto step = _taskSteps.find(taskID);
    const int32 lastStep = step != _taskSteps.end() ? step->second : 0;
    const auto& t = task->second;
    info->_commandID = t->hostCommandID().copy();
    info->_carrierID = t->carrierID().copy();
    info->_sourcePort = portName(t->sourcePortID());
    info->_destPort = portName(t->destPortID());
    info->_vehicleID = t->siteWorkerID() != E1Consts::ID_INVALID ? B1String::formatAs("%d", t->siteWorkerID()) : B1String();
    if (lastStep < SeraOHTACSMsgTransferEventNtf::STEP_ACQUIRE_COMPLETED) {
        info->_carrierLoc = info->_sourcePort.copy();
    }
    else if (lastStep < SeraOHTACSMsgTransferEventNtf::STEP_DEPOSIT_COMPLETED) {
        info->_carrierLoc = info->_vehicleID.copy();
    }
    else {
        info->_carrierLoc = info->_destPort.copy();
    }
    info->_resultCode = t->resultCode();
    return true;
}
