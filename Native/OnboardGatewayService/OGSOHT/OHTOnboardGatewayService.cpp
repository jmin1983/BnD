//
// OHTOnboardGatewayService.cpp
//
// Library: OGSOHT
// Package: OnboardGatewayService
// Module:  OGSOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "OGSOHT.h"
#include "OHTOnboardGatewayService.h"

#include <E1Base/E1Consts.h>
#include <E1Network/E1BaseProtocol.h>

#include <SeraOHT/SeraOHTFGSMsgTransferReq.h>
#include <SeraOHT/SeraOHTFGSMsgTransferRsp.h>
#include <SeraOHT/SeraOHTMessageAnalyzer.h>

using namespace Ella;
using namespace Sera;

OHTOnboardGatewayService::OHTOnboardGatewayService(std::shared_ptr<E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName,
                                                   B1String&& serverAddress, int32 adminPort)
    : BaseOnboardGatewayService(productIdentifier, version, std::move(buildDate), std::move(systemName), std::move(serverAddress), adminPort)
    , SeraOHTMessageAnalyzerListener()
    , _analyzer()
    , _transferLock()
    , _transferRequests()
{
}

OHTOnboardGatewayService::~OHTOnboardGatewayService()
{
}

bool OHTOnboardGatewayService::onMessageSeraOHTFGSMsgTransferReq(const SeraOHTFGSMsgTransferReq& data, int32 siteWorkerID, uint32 requestNumber)
{
    B1String json;
    if (data.composeToJson(&json) != true) {
        return true;
    }
    {
        B1AutoLock al(_transferLock);
        _transferRequests[data.commandID().copy()] = requestNumber;
    }
    if (publishToService(E1Consts::toServiceName(E1Consts::SERVICE_ID_ACS), json) != true) {
        B1LOG("pass transfer request failed: %s", data.toString().cString());
    }
    return true;
}

bool OHTOnboardGatewayService::onMessageSeraOHTFGSMsgTransferRsp(const SeraOHTFGSMsgTransferRsp& data, int32 siteWorkerID, uint32 requestNumber)
{
    uint32 fgsRequestNumber = E1BaseProtocol::REQUEST_NUMBER_NONE;
    {
        B1AutoLock al(_transferLock);
        auto itr = _transferRequests.find(data.commandID());
        if (itr == _transferRequests.end()) {
            B1LOG("no transfer request: %s", data.toString().cString());
            return true;
        }
        fgsRequestNumber = itr->second;
        _transferRequests.erase(itr);
    }
    if (sendMessageRsp(fgsRequestNumber, data) != true) {
        B1LOG("send transfer rsp failed: %s", data.toString().cString());
    }
    return true;
}

void OHTOnboardGatewayService::implOnRecvServerMessage(const B1String& message, uint32 requestNumber)
{
    if (E1MessageAnalyzer::MESSAGE_IGNORED == _analyzer->analyzeMessage(message, E1Consts::ID_INVALID, requestNumber)) {
        B1LOG("unknown server message: %s", message.cString());
    }
}

void OHTOnboardGatewayService::implOnRecvLocalMessage(const B1String& message)
{
    _analyzer->analyzeMessage(message, E1Consts::ID_INVALID);
}

bool OHTOnboardGatewayService::implStart()
{
    _analyzer = std::make_shared<SeraOHTMessageAnalyzer>(static_cast<SeraOHTMessageAnalyzerListener*>(this));
    if (_analyzer->initialize() != true) {
        B1LOG("initialize analyzer failed");
        return false;
    }
    return BaseOnboardGatewayService::implStart();
}

void OHTOnboardGatewayService::implStop()
{
    BaseOnboardGatewayService::implStop();
    if (_analyzer) {
        _analyzer->finalize();
    }
}
