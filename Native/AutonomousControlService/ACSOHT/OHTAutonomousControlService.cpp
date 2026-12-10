//
// OHTAutonomousControlService.cpp
//
// Library: ACSOHT
// Package: AutonomousControlService
// Module:  ACSOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "ACSOHT.h"
#include "ACSWorkingInterfaceOHT.h"
#include "OHTAutonomousControlService.h"

#include <B1Base/B1TickUtil.h>
#include <B1Base/B1Time.h>
#include <B1Redic/B1RedisDirectClient.h>

#include <E1Base/E1Consts.h>
#include <E1ServiceArbitration/E1ACSMsgPermitRsp.h>

#include <SeraBase/SeraLayout.h>
#include <SeraBase/SeraLocation.h>
#include <SeraBase/SeraResource.h>
#include <SeraOHT/SeraOHTACSMsgTransferEventNtf.h>
#include <SeraOHT/SeraOHTFGSMsgTransferReq.h>
#include <SeraOHT/SeraOHTFGSMsgTransferRsp.h>
#include <SeraOHT/SeraOHTMessageAnalyzer.h>

#include <algorithm>

using namespace Ella;
using namespace Sera;

namespace {
    int32 exitLocationID(const SeraLayout& layout, const SeraResource& resource)
    {
        const auto& locationIDs = resource.locationIDs();
        for (int32 parkingLocationID : locationIDs) {
            const SeraLocation* location = layout.findLocation(parkingLocationID);
            if (nullptr == location) {
                continue;
            }
            bool exit = true;
            for (int32 nextLocationID : location->nextLocationIDs()) {
                exit &= std::find(locationIDs.begin(), locationIDs.end(), nextLocationID) == locationIDs.end();
            }
            if (exit) {
                return parkingLocationID;
            }
        }
        return locationIDs.empty() ? -1 : locationIDs.back();
    }

    bool waitingBehindParkingExit(const SeraLayout& layout, int32 locationID)
    {
        for (int32 resourceID : layout.resourceIDsAt(locationID)) {
            const SeraResource* resource = layout.findResource(resourceID);
            if (resource && resource->isParking()) {
                return exitLocationID(layout, *resource) != locationID;
            }
        }
        return false;
    }
}

OHTAutonomousControlService::OHTAutonomousControlService(std::shared_ptr<E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName,
                                                         int32 adminPort, std::shared_ptr<ACSWorkingInterfaceOHT> workingInterface)
    : BaseAutonomousControlService(productIdentifier, version, std::move(buildDate), std::move(systemName), adminPort)
    , SeraOHTMessageAnalyzerListener()
    , _workingInterface(workingInterface)
    , _productAnalyzer()
    , _driveLock()
    , _destinationLocationID(-1)
    , _parkingResourceID(-1)
    , _fullParkingTicks()
    , _transferFailed(false)
    , _transferCommandID()
    , _transferCarrierID()
    , _transferSourcePortID(-1)
    , _transferDestPortID(-1)
    , _transferStep(0)
    , _carrierOnBoard(false)
    , _e84Started(false)
    , _e84Sequence()
{
}

OHTAutonomousControlService::~OHTAutonomousControlService()
{
}

void OHTAutonomousControlService::drive()
{
    ACSWorkingInterfaceOHT::State state;
    if (_workingInterface->state(&state) != true) {
        return;
    }
    auto layout = this->layout();
    if (nullptr == layout || epoch() <= 0 || state._moving) {
        return;
    }
    int32 nextLocationID = -1;
    {
        B1AutoLock al(_driveLock);
        if (state._locationID == _destinationLocationID) {
            B1LOG("arrived: location_id[%d]", _destinationLocationID);
            _destinationLocationID = -1;
            _parkingResourceID = -1;
        }
        if (_destinationLocationID < 0 && _transferStep <= 0 && _transferFailed != true) {
            park(state._locationID, *layout);
        }
        if (_destinationLocationID >= 0) {
            std::vector<int32> path;
            int32 length = 0;
            if (layout->shortestPath(state._locationID, _destinationLocationID, &path, &length) != true || path.size() < 2) {
                B1LOG("no path: location_id[%d], destination_location_id[%d]", state._locationID, _destinationLocationID);
                _destinationLocationID = -1;
                _parkingResourceID = -1;
            }
            else {
                nextLocationID = path[1];
            }
        }
    }
    std::vector<int32> keptResourceIDs = layout->resourceIDsAt(state._locationID);
    if (nextLocationID >= 0) {
        auto next = layout->resourceIDsAt(nextLocationID);
        keptResourceIDs.insert(keptResourceIDs.end(), next.begin(), next.end());
    }
    returnPermitsExcept(keptResourceIDs);
    if (nextLocationID < 0) {
        return;
    }
    const auto held = heldPermits();
    std::vector<int32> neededResourceIDs;
    for (int32 resourceID : layout->resourceIDsAt(nextLocationID)) {
        if (held.find(resourceID) == held.end()) {
            neededResourceIDs.push_back(resourceID);
        }
    }
    if (neededResourceIDs.empty() != true) {
        requestPermits(std::move(neededResourceIDs));
        return;
    }
    _workingInterface->moveTo(nextLocationID);
}

void OHTAutonomousControlService::park(int32 locationID, const SeraLayout& layout)
{
    for (int32 resourceID : layout.resourceIDsAt(locationID)) {
        const SeraResource* resource = layout.findResource(resourceID);
        if (resource && resource->isParking()) {
            const int32 exitID = exitLocationID(layout, *resource);
            if (exitID >= 0 && exitID != locationID) {
                _destinationLocationID = exitID;
                _parkingResourceID = resourceID;
            }
            return;
        }
    }
    const uint64 now = B1TickUtil::currentTick();
    int32 nearestLength = -1;
    int32 nearestResourceID = -1;
    int32 nearestDestinationID = -1;
    for (bool skipFull : { true, false }) {
        for (const auto& resource : layout.resources()) {
            if (resource.isParking() != true) {
                continue;
            }
            auto full = _fullParkingTicks.find(resource.resourceID());
            if (skipFull && full != _fullParkingTicks.end() && now < full->second) {
                continue;
            }
            const int32 exitID = exitLocationID(layout, resource);
            std::vector<int32> path;
            int32 length = 0;
            if (exitID < 0 || layout.shortestPath(locationID, exitID, &path, &length) != true) {
                continue;
            }
            if (nearestLength < 0 || length < nearestLength) {
                nearestLength = length;
                nearestResourceID = resource.resourceID();
                nearestDestinationID = exitID;
            }
        }
        if (nearestResourceID >= 0) {
            break;
        }
    }
    if (nearestResourceID < 0) {
        return;
    }
    _destinationLocationID = nearestDestinationID;
    _parkingResourceID = nearestResourceID;
    B1LOG("park: resource_id[%d], destination_location_id[%d]", _parkingResourceID, _destinationLocationID);
}

void OHTAutonomousControlService::processTransfer()
{
    ACSWorkingInterfaceOHT::State state;
    if (_workingInterface->state(&state) != true) {
        return;
    }
    auto layout = this->layout();
    B1AutoLock al(_driveLock);
    if (_transferStep <= 0 || nullptr == layout) {
        return;
    }
    const bool stopped = state._moving != true && _destinationLocationID < 0;
    switch (_transferStep) {
        case SeraOHTACSMsgTransferEventNtf::STEP_DEPARTED:
        case SeraOHTACSMsgTransferEventNtf::STEP_ACQUIRE_COMPLETED: {
            if (stopped != true) {
                return;
            }
            const bool toSource = SeraOHTACSMsgTransferEventNtf::STEP_DEPARTED == _transferStep;
            const int32 portID = toSource ? _transferSourcePortID : _transferDestPortID;
            const SeraPort* port = layout->findPort(portID);
            if (nullptr == port || port->locationID() != state._locationID) {
                finishTransfer(SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_NO_PATH, state._locationID);
                return;
            }
            publishTransferEvent(toSource ? SeraOHTACSMsgTransferEventNtf::STEP_SOURCE_ARRIVED : SeraOHTACSMsgTransferEventNtf::STEP_DEST_ARRIVED,
                                 0, portID, state._locationID);
            startE84();
            _transferStep = toSource ? SeraOHTACSMsgTransferEventNtf::STEP_ACQUIRE_STARTED : SeraOHTACSMsgTransferEventNtf::STEP_DEPOSIT_STARTED;
            publishTransferEvent(_transferStep, 0, portID, state._locationID);
            break;
        }
        case SeraOHTACSMsgTransferEventNtf::STEP_ACQUIRE_STARTED: {
            const int32 result = runE84(false);
            if (CONSTS_E84_IN_PROGRESS == result) {
                return;
            }
            if (result != SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_SUCCESS) {
                finishTransfer(result, state._locationID);
                return;
            }
            _carrierOnBoard = true;
            _transferStep = SeraOHTACSMsgTransferEventNtf::STEP_ACQUIRE_COMPLETED;
            publishTransferEvent(_transferStep, 0, _transferSourcePortID, state._locationID);
            const SeraPort* port = layout->findPort(_transferDestPortID);
            _destinationLocationID = port ? port->locationID() : state._locationID;
            break;
        }
        case SeraOHTACSMsgTransferEventNtf::STEP_DEPOSIT_STARTED: {
            const int32 result = runE84(true);
            if (CONSTS_E84_IN_PROGRESS == result) {
                return;
            }
            if (result != SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_SUCCESS) {
                finishTransfer(result, state._locationID);
                return;
            }
            _carrierOnBoard = false;
            publishTransferEvent(SeraOHTACSMsgTransferEventNtf::STEP_DEPOSIT_COMPLETED, 0, _transferDestPortID, state._locationID);
            finishTransfer(SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_SUCCESS, state._locationID);
            break;
        }
        default:
            break;
    }
}

void OHTAutonomousControlService::startE84()
{
    _e84Sequence.resetSequence();
    _e84Started = false;
}

int32 OHTAutonomousControlService::runE84(bool isLoadingSequence)
{
    std::vector<bool> signals;
    if (_workingInterface->e84Signals(&signals) != true) {
        return SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_E84_NO_PORT;
    }
    _e84Sequence.signals() = signals;
    if (_e84Sequence.isSequenceSignalInvalid(isLoadingSequence, true)) {
        B1LOG("e84 signal invalid: %s", _e84Sequence.toString().cString());
        return SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_E84_SIGNAL_INVALID;
    }
    if (_e84Sequence.isSequenceTimedOut(true) != B1E84SignalSequence::TIMEOUT_NA) {
        B1LOG("e84 timeout: sequence[%d]", _e84Sequence.sequence());
        return SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_E84_TIMEOUT;
    }
    bool changed = true;
    while (changed) {
        while (_e84Sequence.proceedNextSequence(isLoadingSequence, true)) {
        }
        changed = false;
        if (_e84Sequence.isInSequence() != true) {
            if (_e84Started) {
                return SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_SUCCESS;
            }
            _e84Started = true;
            changed = setE84Signal(B1E84SignalSequence::SIGNAL_CS_0, true);
            continue;
        }
        if (_e84Sequence.activeNeedToTurnOnVALID()) {
            changed = setE84Signal(B1E84SignalSequence::SIGNAL_VALID, true);
        }
        else if (_e84Sequence.activeNeedToTurnOnTRREQ()) {
            changed = setE84Signal(B1E84SignalSequence::SIGNAL_TR_REQ, true);
        }
        else if (_e84Sequence.activeNeedToTurnOnBUSY()) {
            changed = setE84Signal(B1E84SignalSequence::SIGNAL_BUSY, true);
        }
        else if (_e84Sequence.activeNeedToTurnOffBUSY()) {
            changed = setE84Signal(B1E84SignalSequence::SIGNAL_BUSY, false);
        }
        else if (_e84Sequence.activeNeedToTurnOffTRREQ()) {
            changed = setE84Signal(B1E84SignalSequence::SIGNAL_TR_REQ, false);
        }
        else if (_e84Sequence.activeNeedToTurnOnCOMPT()) {
            changed = setE84Signal(B1E84SignalSequence::SIGNAL_COMPT, true);
        }
        else if (_e84Sequence.activeNeedToTurnOffCOMPT()) {
            turnOffE84Signals();
            changed = true;
        }
    }
    return CONSTS_E84_IN_PROGRESS;
}

bool OHTAutonomousControlService::setE84Signal(B1E84SignalSequence::SIGNAL signal, bool on)
{
    if (_workingInterface->setE84Signal(signal, on) != true) {
        return false;
    }
    _e84Sequence.signals()[signal] = on;
    return true;
}

void OHTAutonomousControlService::turnOffE84Signals()
{
    setE84Signal(B1E84SignalSequence::SIGNAL_TR_REQ, false);
    setE84Signal(B1E84SignalSequence::SIGNAL_BUSY, false);
    setE84Signal(B1E84SignalSequence::SIGNAL_COMPT, false);
    setE84Signal(B1E84SignalSequence::SIGNAL_VALID, false);
    setE84Signal(B1E84SignalSequence::SIGNAL_CS_0, false);
}

void OHTAutonomousControlService::finishTransfer(int32 result, int32 locationID)
{
    publishTransferEvent(SeraOHTACSMsgTransferEventNtf::STEP_TRANSFER_COMPLETED, result, -1, locationID);
    if (result != SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_SUCCESS) {
        turnOffE84Signals();
        publishAlarm(ALARM_TRANSFER_FAILED, result);
        _destinationLocationID = -1;
        _transferFailed = true;
    }
    _e84Sequence.resetSequence();
    _e84Started = false;
    _transferCommandID.clear();
    _transferCarrierID.clear();
    _transferSourcePortID = -1;
    _transferDestPortID = -1;
    _transferStep = 0;
}

void OHTAutonomousControlService::publishTransferEvent(int32 step, int32 result, int32 portID, int32 locationID)
{
    SeraOHTACSMsgTransferEventNtf ntf;
    ntf.setSerialNumber(generateSerialNumber());
    ntf.setCommandID(_transferCommandID.copy());
    ntf.setStep(step);
    ntf.setResult(result);
    ntf.setCarrierID(_transferCarrierID.copy());
    ntf.setPortID(portID);
    ntf.setLocationID(locationID);
    int64 second = 0;
    int32 microsecond = 0;
    B1Time::getCurrentTime(&second, &microsecond);
    ntf.setTime(second);
    ntf.setMicrosecond(microsecond);
    if (publishEventMessage(ntf) != true) {
        B1LOG("publish transfer event failed: %s", ntf.toString().cString());
        return;
    }
    B1LOG("transfer event: %s", ntf.toString().cString());
}

bool OHTAutonomousControlService::onMessageSeraOHTFGSMsgTransferReq(const SeraOHTFGSMsgTransferReq& data, int32 siteWorkerID, uint32 requestNumber)
{
    SeraOHTFGSMsgTransferRsp rsp;
    rsp.setResult(transfer(data));
    rsp.setCommandID(data.commandID().copy());
    B1LOG("transfer: %s, result[%d]", data.toString().cString(), rsp.result());
    B1String json;
    if (rsp.composeToJson(&json) != true ||
        redisDirectClient()->publish(subscribingChannel(E1Consts::toServiceName(E1Consts::SERVICE_ID_OGS)), json, false) != true) {
        B1LOG("publish transfer rsp failed: %s", rsp.toString().cString());
    }
    return true;
}

bool OHTAutonomousControlService::implCurrentResourceIDs(std::vector<int32>* resourceIDs) const
{
    auto layout = this->layout();
    ACSWorkingInterfaceOHT::State state;
    if (nullptr == layout || _workingInterface->state(&state) != true) {
        return false;
    }
    if (state._moving) {
        B1LOG("roll call while moving: claims the current Location only");
    }
    *resourceIDs = layout->resourceIDsAt(state._locationID);
    B1LOG("current resources: location_id[%d], resources[%u]", state._locationID, static_cast<uint32>(resourceIDs->size()));
    return true;
}

void OHTAutonomousControlService::implOnPermitResult(const std::vector<int32>& resourceIDs, int32 result)
{
    if (result != E1ACSMsgPermitRsp::RESULT_OCCUPIED) {
        return;
    }
    B1AutoLock al(_driveLock);
    if (_parkingResourceID < 0 || std::find(resourceIDs.begin(), resourceIDs.end(), _parkingResourceID) == resourceIDs.end()) {
        return;
    }
    B1LOG("parking full: resource_id[%d]", _parkingResourceID);
    _fullParkingTicks[_parkingResourceID] = B1TickUtil::currentTick() + CONSTS_PARKING_FULL_INTERVAL;
    _destinationLocationID = -1;
    _parkingResourceID = -1;
}

bool OHTAutonomousControlService::implOnAlarmClearReq(int32 code, int64 serialNumber)
{
    if (ALARM_TRANSFER_FAILED == code) {
        B1AutoLock al(_driveLock);
        _transferFailed = false;
    }
    return true;
}

void OHTAutonomousControlService::implOnRecvMessagePublish(const B1String& channel, const B1String& message)
{
    if (channel == subscribingChannel(serviceName())) {
        _productAnalyzer->analyzeMessage(message, E1Consts::ID_INVALID);
    }
}

bool OHTAutonomousControlService::implStart()
{
    _productAnalyzer = std::make_shared<SeraOHTMessageAnalyzer>(static_cast<SeraOHTMessageAnalyzerListener*>(this));
    if (_productAnalyzer->initialize() != true) {
        return false;
    }
    B1E84SignalSequence::initTimeoutValues(std::vector<uint32>(B1E84SignalSequence::TIMEOUT_COUNTS, CONSTS_E84_TIMEOUT));
    if (_workingInterface->initialize() != true) {
        B1LOG("initialize working interface failed");
        return false;
    }
    return BaseAutonomousControlService::implStart();
}

bool OHTAutonomousControlService::implWorking()
{
    const bool result = BaseAutonomousControlService::implWorking();
    drive();
    processTransfer();
    return result;
}

void OHTAutonomousControlService::implStop()
{
    BaseAutonomousControlService::implStop();
    _workingInterface->finalize();
    if (_productAnalyzer) {
        _productAnalyzer->finalize();
    }
}

bool OHTAutonomousControlService::moveTo(int32 destinationLocationID)
{
    auto layout = this->layout();
    if (layout && nullptr == layout->findLocation(destinationLocationID)) {
        return false;
    }
    B1AutoLock al(_driveLock);
    _destinationLocationID = destinationLocationID;
    B1LOG("move to: destination_location_id[%d]", destinationLocationID);
    return true;
}

int32 OHTAutonomousControlService::destinationLocationID() const
{
    B1AutoLock al(_driveLock);
    return _destinationLocationID;
}

int32 OHTAutonomousControlService::transfer(const SeraOHTFGSMsgTransferReq& req)
{
    auto layout = this->layout();
    if (nullptr == layout || epoch() <= 0) {
        return SeraOHTFGSMsgTransferRsp::RESULT_NOT_IN_SERVICE;
    }
    B1AutoLock al(_driveLock);
    if (_transferStep > 0) {
        return _transferCommandID == req.commandID() ? SeraOHTFGSMsgTransferRsp::RESULT_SUCCESS : SeraOHTFGSMsgTransferRsp::RESULT_BUSY;
    }
    if (_transferFailed) {
        return SeraOHTFGSMsgTransferRsp::RESULT_NOT_IN_SERVICE;
    }
    if (_carrierOnBoard) {
        return SeraOHTFGSMsgTransferRsp::RESULT_CARRIER_ON_BOARD;
    }
    const SeraPort* sourcePort = layout->findPort(req.sourcePortID());
    if (nullptr == sourcePort || nullptr == layout->findPort(req.destPortID())) {
        return SeraOHTFGSMsgTransferRsp::RESULT_UNKNOWN_PORT;
    }
    ACSWorkingInterfaceOHT::State state;
    if (_workingInterface->state(&state) != true || _parkingResourceID >= 0 || waitingBehindParkingExit(*layout, state._locationID)) {
        return SeraOHTFGSMsgTransferRsp::RESULT_BUSY;
    }
    _transferCommandID = req.commandID().copy();
    _transferCarrierID = req.carrierID().copy();
    _transferSourcePortID = req.sourcePortID();
    _transferDestPortID = req.destPortID();
    _transferStep = SeraOHTACSMsgTransferEventNtf::STEP_DEPARTED;
    _destinationLocationID = sourcePort->locationID();
    _parkingResourceID = -1;
    publishTransferEvent(_transferStep, 0, -1, state._locationID);
    return SeraOHTFGSMsgTransferRsp::RESULT_SUCCESS;
}

int32 OHTAutonomousControlService::transferStep() const
{
    B1AutoLock al(_driveLock);
    return _transferStep;
}

bool OHTAutonomousControlService::isCarrierOnBoard() const
{
    B1AutoLock al(_driveLock);
    return _carrierOnBoard;
}
