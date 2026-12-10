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
#include <B1SEM/B1AMHSStates.h>
#include <B1SEM/B1AMHSTransferCommand.h>

#include <E1Base/E1Consts.h>
#include <E1Network/E1BaseProtocol.h>
#include <E1Service/E1RegistrationList.h>

#include <GEMDataOHTStandard/OHTAMHSDataRepositoryStandard.h>

#include <SeraBase/SeraLayout.h>
#include <SeraBase/SeraProductIdentifier.h>
#include <SeraOHT/SeraOHTACSMsgTransferEventNtf.h>
#include <SeraOHT/SeraOHTFGSMsgTransferReq.h>
#include <SeraOHT/SeraOHTFGSMsgTransferRsp.h>
#include <SeraOHT/SeraOHTHostTaskInfo.h>
#include <SeraOHT/SeraOHTMessageAnalyzer.h>

#include <algorithm>
#include <set>

using namespace Ella;
using namespace Sera;

OHTFleetGatewayService::OHTFleetGatewayService(std::shared_ptr<E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName,
                                               int32 adminPort, int32 hostPort)
    : AMHSFleetGatewayService(productIdentifier, version, std::move(buildDate), std::move(systemName), adminPort, hostPort)
    , SeraOHTMessageAnalyzerListener()
    , _analyzer()
    , _ohtSiteWorkerIDs()
    , _nextDispatchTick(0)
    , _transferLock()
    , _hostTasks()
    , _taskSteps()
    , _transferRequests()
    , _rejectedTicks()
{
}

OHTFleetGatewayService::~OHTFleetGatewayService()
{
}

bool OHTFleetGatewayService::onMessageSeraOHTFGSMsgTransferRsp(const SeraOHTFGSMsgTransferRsp& data, int32 siteWorkerID, uint32 requestNumber)
{
    B1LOG("transfer rsp: site_worker_id[%d], %s", siteWorkerID, data.toString().cString());
    int64 taskID = -1;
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
        if (data.isSuccess() != true) {
            task->second->setSiteWorkerID(0);   //  queued again.
            _rejectedTicks[siteWorkerID] = B1TickUtil::currentTick() + CONSTS_REJECTED_VEHICLE_INTERVAL;
            return true;
        }
        task->second->setTransferState(static_cast<int32>(B1AMHSSEM::TRANSFER_COMMAND_STATE::NOT_ACTIVE_WAITING));
        task->second->writeToRedis(redisDirectClient());
    }
    ohtAMHSServer()->setTransferCommandStateWaiting(taskID);
    ohtAMHSServer()->setVehicleStateEnroute(siteWorkerID);
    return true;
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

bool OHTFleetGatewayService::readOHTSiteWorkerIDs()
{
    E1RegistrationList registrationList;
    if (registrationList.readFromRedis(redisDirectClient()) != true) {
        B1LOG("read registration list failed");
        return false;
    }
    _ohtSiteWorkerIDs.clear();
    for (const auto& worker : registrationList.workers()) {
        if (SeraProductIdentifier::SERA_TYPE_OHT == worker.type() && worker.isWithdrawn() != true) {
            _ohtSiteWorkerIDs.push_back(worker.siteWorkerID());
        }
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
                active |= task.second->siteWorkerID() != 0;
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
    std::set<int32> busyVehicles;
    {
        B1AutoLock al(_transferLock);
        const uint64 now = B1TickUtil::currentTick();
        for (const auto& rejected : _rejectedTicks) {
            if (now < rejected.second) {
                busyVehicles.insert(rejected.first);
            }
        }
        for (const auto& task : _hostTasks) {
            if (task.second->siteWorkerID() != 0) {
                busyVehicles.insert(task.second->siteWorkerID());
            }
            else {
                queued.push_back(task.second);
            }
        }
    }
    std::stable_sort(queued.begin(), queued.end(), [](const std::shared_ptr<SeraOHTHostTaskInfo>& l, const std::shared_ptr<SeraOHTHostTaskInfo>& r) {
        return l->priority() > r->priority();
    });
    for (const auto& task : queued) {
        for (int32 siteWorkerID : _ohtSiteWorkerIDs) {
            if (busyVehicles.find(siteWorkerID) != busyVehicles.end()) {
                continue;
            }
            SeraOHTFGSMsgTransferReq req;
            req.setCommandID(task->commandID().copy());
            req.setCarrierID(task->carrierID().copy());
            req.setSourcePortID(task->sourcePortID());
            req.setDestPortID(task->destPortID());
            busyVehicles.insert(siteWorkerID);
            if (requestTransfer(siteWorkerID, req, task->taskID())) {
                break;
            }
        }
    }
}

void OHTFleetGatewayService::processTransferEvent(const SeraOHTACSMsgTransferEventNtf& data, int32 siteWorkerID)
{
    const int64 taskID = findTaskIDByCommandID(data.commandID());
    if (taskID < 0) {
        B1LOG("transfer event of no task: site_worker_id[%d], %s", siteWorkerID, data.toString().cString());
        return;
    }
    bool active = false;
    {
        B1AutoLock al(_transferLock);
        if (data.step() != SeraOHTACSMsgTransferEventNtf::STEP_TRANSFER_COMPLETED) {
            _taskSteps[taskID] = data.step();
        }
        auto task = _hostTasks.find(taskID);
        if (task != _hostTasks.end()) {
            if (SeraOHTACSMsgTransferEventNtf::STEP_ACQUIRE_COMPLETED == data.step()) {
                task->second->setTransferState(static_cast<int32>(B1AMHSSEM::TRANSFER_COMMAND_STATE::ACTIVE_TRANSFERRING));
            }
            else if (SeraOHTACSMsgTransferEventNtf::STEP_TRANSFER_COMPLETED == data.step()) {
                task->second->setResultCode(data.result());
            }
            active = static_cast<int32>(B1AMHSSEM::TRANSFER_COMMAND_STATE::ACTIVE_TRANSFERRING) == task->second->transferState();
            task->second->writeToRedis(redisDirectClient());
        }
    }
    switch (data.step()) {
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
    return -1;
}

B1String OHTFleetGatewayService::portName(int32 portID) const
{
    auto port = layout()->findPort(portID);
    return port ? port->portName().copy() : B1String();
}

std::shared_ptr<FGSAMHSServer> OHTFleetGatewayService::implCreateAMHSServer()
{
    if (readOHTSiteWorkerIDs() != true) {
        return nullptr;
    }
    auto ohtSiteWorkerIDs = _ohtSiteWorkerIDs;
    return std::make_shared<FGSAMHSServerOHT>(this, std::move(ohtSiteWorkerIDs));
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
    B1LOG("transfer request failed: site_worker_id[%d], task_id[%lld], result[%d]", siteWorkerID, itr->second, result);
    auto task = _hostTasks.find(itr->second);
    if (task != _hostTasks.end()) {
        task->second->setSiteWorkerID(0);   //  later: unknown result is reconciled, not queued again.
    }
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
    if (0 == requestNumber) {
        B1LOG("transfer request not sent: site_worker_id[%d], %s", siteWorkerID, req.toString().cString());
        return false;
    }
    _transferRequests[std::make_pair(siteWorkerID, requestNumber)] = taskID;
    auto task = _hostTasks.find(taskID);
    if (task != _hostTasks.end()) {
        task->second->setSiteWorkerID(siteWorkerID);
    }
    return true;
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
    return -1;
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
    info->_vehicleID = t->siteWorkerID() != 0 ? B1String::formatAs("%d", t->siteWorkerID()) : B1String();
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
