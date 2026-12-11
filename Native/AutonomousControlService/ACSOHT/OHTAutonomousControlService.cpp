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
#include <SeraOHT/SeraOHTTaskRecovery.h>

#include <algorithm>
#include <vector>

using namespace Ella;
using namespace Sera;

OHTAutonomousControlService::OHTAutonomousControlService(std::shared_ptr<E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName,
                                                         int32 adminPort, std::shared_ptr<ACSWorkingInterfaceOHT> workingInterface)
    : BaseAutonomousControlService(productIdentifier, version, std::move(buildDate), std::move(systemName), adminPort)
    , SeraOHTMessageAnalyzerListener()
    , _workingInterface(workingInterface)
    , _productAnalyzer()
    , _driveLock()
    , _destinationLocationID(E1Consts::ID_INVALID)
    , _parkingResourceID(E1Consts::ID_INVALID)
    , _fullParkingTicks()
    , _transferFailed(false)
    , _taskRecoveryChecked(false)
    , _transferCommandID()
    , _transferCarrierID()
    , _transferSourcePortID(E1Consts::ID_INVALID)
    , _transferDestPortID(E1Consts::ID_INVALID)
    , _transferStep(SeraOHTACSMsgTransferEventNtf::STEP_NONE)
    , _finishedCommandID()
    , _finishedCarrierID()
    , _finishedResult(0)
    , _carrierOnBoard(false)
    , _e84Started(false)
    , _e84Sequence()
    , _publishedState()
    , _republishRequested(false)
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
    int32 nextLocationID = E1Consts::ID_INVALID;
    {
        B1AutoLock al(_driveLock);
        if (state._locationID == _destinationLocationID) {
            B1LOG("arrived: location_id[%d]", _destinationLocationID);
            _destinationLocationID = E1Consts::ID_INVALID;
            _parkingResourceID = E1Consts::ID_INVALID;
        }
        if (E1Consts::isValidID(_destinationLocationID) != true && SeraOHTACSMsgTransferEventNtf::STEP_NONE == _transferStep && _transferFailed != true) {
            park(state._locationID, *layout);
        }
        if (E1Consts::isValidID(_destinationLocationID)) {
            std::vector<int32> path;
            int32 length = 0;
            if (layout->shortestPath(state._locationID, _destinationLocationID, &path, &length) != true || path.size() < 2) {
                B1LOG("no path: location_id[%d], destination_location_id[%d]", state._locationID, _destinationLocationID);
                _destinationLocationID = E1Consts::ID_INVALID;
                _parkingResourceID = E1Consts::ID_INVALID;
            }
            else {
                nextLocationID = path[1];
            }
        }
    }
    std::vector<int32> keptResourceIDs = layout->resourceIDsAt(state._locationID);
    if (E1Consts::isValidID(nextLocationID)) {
        auto next = layout->resourceIDsAt(nextLocationID);
        keptResourceIDs.insert(keptResourceIDs.end(), next.begin(), next.end());
    }
    returnPermitsExcept(keptResourceIDs);
    if (E1Consts::isValidID(nextLocationID) != true) {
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
            const int32 exitID = layout.exitLocationID(*resource);
            if (E1Consts::isValidID(exitID) && exitID != locationID) {
                _destinationLocationID = exitID;
                _parkingResourceID = resourceID;
            }
            return;
        }
    }
    const uint64 now = B1TickUtil::currentTick();
    int32 nearestLength = 0;
    int32 nearestResourceID = E1Consts::ID_INVALID;
    int32 nearestDestinationID = E1Consts::ID_INVALID;
    for (bool skipFull : { true, false }) {
        for (const auto& resource : layout.resources()) {
            if (resource.isParking() != true) {
                continue;
            }
            auto full = _fullParkingTicks.find(resource.resourceID());
            if (skipFull && full != _fullParkingTicks.end() && now < full->second) {
                continue;
            }
            const int32 exitID = layout.exitLocationID(resource);
            std::vector<int32> path;
            int32 length = 0;
            if (E1Consts::isValidID(exitID) != true || layout.shortestPath(locationID, exitID, &path, &length) != true) {
                continue;
            }
            if (E1Consts::isValidID(nearestResourceID) != true || length < nearestLength) {
                nearestLength = length;
                nearestResourceID = resource.resourceID();
                nearestDestinationID = exitID;
            }
        }
        if (E1Consts::isValidID(nearestResourceID)) {
            break;
        }
    }
    if (E1Consts::isValidID(nearestResourceID) != true) {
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
    if (SeraOHTACSMsgTransferEventNtf::STEP_NONE == _transferStep || nullptr == layout) {
        return;
    }
    const bool stopped = state._moving != true && E1Consts::isValidID(_destinationLocationID) != true;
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
    publishTransferEvent(SeraOHTACSMsgTransferEventNtf::STEP_TRANSFER_COMPLETED, result, E1Consts::ID_INVALID, locationID);
    if (result != SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_SUCCESS) {
        switch (result) {
            case SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_E84_TIMEOUT:
            case SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_INTERRUPTED:
                break;
            case SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_E84_SIGNAL_INVALID:
                setE84Signal(B1E84SignalSequence::SIGNAL_VALID, false);
                break;
            default:
                turnOffE84Signals();
                break;
        }
        publishAlarm(ALARM_TRANSFER_FAILED, result);
        _destinationLocationID = E1Consts::ID_INVALID;
        _transferFailed = true;
    }
    _e84Sequence.resetSequence();
    _e84Started = false;
    _finishedCommandID = _transferCommandID.copy();
    _finishedCarrierID = _transferCarrierID.copy();
    _finishedResult = result;
    _transferCommandID.clear();
    _transferCarrierID.clear();
    _transferSourcePortID = E1Consts::ID_INVALID;
    _transferDestPortID = E1Consts::ID_INVALID;
    _transferStep = SeraOHTACSMsgTransferEventNtf::STEP_NONE;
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
    writeTaskRecovery(step, result);
    if (publishEventMessage(ntf) != true) {
        B1LOG("publish transfer event failed: %s", ntf.toString().cString());
        return;
    }
    B1LOG("transfer event: %s", ntf.toString().cString());
}

void OHTAutonomousControlService::republishTransferCompleted(int32 locationID)
{
    SeraOHTACSMsgTransferEventNtf ntf;
    ntf.setSerialNumber(generateSerialNumber());
    ntf.setCommandID(_finishedCommandID.copy());
    ntf.setStep(SeraOHTACSMsgTransferEventNtf::STEP_TRANSFER_COMPLETED);
    ntf.setResult(_finishedResult);
    ntf.setCarrierID(_finishedCarrierID.copy());
    ntf.setPortID(E1Consts::ID_INVALID);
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
    B1LOG("transfer event again: %s", ntf.toString().cString());
}

void OHTAutonomousControlService::writeTaskRecovery(int32 step, int32 result)
{
    SeraOHTTaskRecovery recovery;
    recovery.setCommandID(_transferCommandID.copy());
    recovery.setCarrierID(_transferCarrierID.copy());
    recovery.setSourcePortID(_transferSourcePortID);
    recovery.setDestPortID(_transferDestPortID);
    recovery.setStep(step);
    recovery.setCarrierOnBoard(_carrierOnBoard);
    recovery.setResult(result);
    if (recovery.writeToRedisNow(redisDirectClient()) != true) {
        B1LOG("write Task Recovery failed: step[%d]", step);
    }
}

void OHTAutonomousControlService::recoverTask()
{
    ACSWorkingInterfaceOHT::State state;
    if (epoch() <= 0 || _workingInterface->state(&state) != true) {
        return;
    }
    SeraOHTTaskRecovery recovery;
    const bool found = recovery.readFromRedis(redisDirectClient()) && recovery.commandID().isEmpty() != true;
    B1AutoLock al(_driveLock);
    if (found && SeraOHTACSMsgTransferEventNtf::STEP_TRANSFER_COMPLETED == recovery.step()) {
        _finishedCommandID = recovery.commandID().copy();
        _finishedCarrierID = recovery.carrierID().copy();
        _finishedResult = recovery.result();
        _carrierOnBoard = recovery.isCarrierOnBoard();
    }
    else if (found) {
        B1LOG("Task Recovery found: not continued: command_id[%s], step[%d], carrier_on_board[%d]",
              recovery.commandID().cString(), recovery.step(), recovery.isCarrierOnBoard() ? 1 : 0);
        _transferCommandID = recovery.commandID().copy();
        _transferCarrierID = recovery.carrierID().copy();
        _transferSourcePortID = recovery.sourcePortID();
        _transferDestPortID = recovery.destPortID();
        _carrierOnBoard = recovery.isCarrierOnBoard();
        finishTransfer(SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_INTERRUPTED, state._locationID);
    }
    _taskRecoveryChecked = true;
}

void OHTAutonomousControlService::publishOHTState()
{
    ACSWorkingInterfaceOHT::State workingState;
    if (_workingInterface->state(&workingState) != true) {
        return;
    }
    SeraOHTState state;
    state.setLocationID(workingState._locationID);
    {
        B1AutoLock al(_driveLock);
        if (_taskRecoveryChecked != true) {
            state.setState(SeraOHTState::ZONE_STATE_UNKNOWN);
        }
        else {
            state.setState(_transferFailed ? SeraOHTState::ZONE_STATE_OUT_OF_SERVICE : SeraOHTState::ZONE_STATE_IN_SERVICE);
        }
        state.setCommandID(_transferCommandID.copy());
        state.setTransferStep(_transferStep);
        state.setCarrierID(_transferStep != SeraOHTACSMsgTransferEventNtf::STEP_NONE ? _transferCarrierID.copy() : _carrierOnBoard ? _finishedCarrierID.copy() : B1String());
    }
    if (_republishRequested.exchange(false) != true && state == _publishedState) {
        return;
    }
    if (state.writeToRedis(redisDirectClient()) != true || publishState(state) != true) {
        B1LOG("publish OHT state failed: state[%d], location_id[%d]", state.state(), state.locationID());
        return;
    }
    _publishedState.setState(state.state());
    _publishedState.setLocationID(state.locationID());
    _publishedState.setCommandID(state.commandID().copy());
    _publishedState.setTransferStep(state.transferStep());
    _publishedState.setCarrierID(state.carrierID().copy());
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
    if (E1Consts::isValidID(_parkingResourceID) != true || std::find(resourceIDs.begin(), resourceIDs.end(), _parkingResourceID) == resourceIDs.end()) {
        return;
    }
    B1LOG("parking full: resource_id[%d]", _parkingResourceID);
    _fullParkingTicks[_parkingResourceID] = B1TickUtil::currentTick() + CONSTS_PARKING_FULL_INTERVAL;
    _destinationLocationID = E1Consts::ID_INVALID;
    _parkingResourceID = E1Consts::ID_INVALID;
}

bool OHTAutonomousControlService::implOnAlarmClearReq(int32 code, int64 serialNumber)
{
    if (ALARM_TRANSFER_FAILED == code) {
        B1AutoLock al(_driveLock);
        turnOffE84Signals();
        _e84Sequence.resetSequence();
        _e84Started = false;
        _transferFailed = false;
    }
    return true;
}

void OHTAutonomousControlService::implRepublish()
{
    _republishRequested = true;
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
    std::vector<uint32> e84Timeouts(B1E84SignalSequence::TIMEOUT_COUNTS, CONSTS_E84_TIMEOUT);
    e84Timeouts[B1E84SignalSequence::TIMEOUT_TP3] = CONSTS_E84_TRANSFER_TIMEOUT;
    e84Timeouts[B1E84SignalSequence::TIMEOUT_TP4] = CONSTS_E84_TRANSFER_TIMEOUT;
    B1E84SignalSequence::initTimeoutValues(e84Timeouts);
    if (_workingInterface->initialize() != true) {
        B1LOG("initialize working interface failed");
        return false;
    }
    return BaseAutonomousControlService::implStart();
}

bool OHTAutonomousControlService::implWorking()
{
    const bool result = BaseAutonomousControlService::implWorking();
    if (_taskRecoveryChecked != true) {
        recoverTask();
    }
    else {
        drive();
        processTransfer();
    }
    publishOHTState();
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
    if (_transferStep != SeraOHTACSMsgTransferEventNtf::STEP_NONE) {
        if (_transferCommandID == req.commandID()) {
            return SeraOHTFGSMsgTransferRsp::RESULT_SUCCESS;
        }
        return SeraOHTFGSMsgTransferRsp::RESULT_BUSY;
    }
    if (_taskRecoveryChecked != true) {
        return SeraOHTFGSMsgTransferRsp::RESULT_NOT_IN_SERVICE;
    }
    if (_finishedCommandID.isEmpty() != true && _finishedCommandID == req.commandID()) {
        ACSWorkingInterfaceOHT::State finishedState;
        _workingInterface->state(&finishedState);
        republishTransferCompleted(finishedState._locationID);
        return SeraOHTFGSMsgTransferRsp::RESULT_SUCCESS;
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
    if (_workingInterface->state(&state) != true || layout->waitingBehindParkingExit(state._locationID)) {
        return SeraOHTFGSMsgTransferRsp::RESULT_BUSY;
    }
    for (const auto& held : heldPermits()) {
        const SeraResource* resource = layout->findResource(held.first);
        if (resource && resource->isParking() && layout->exitLocationID(*resource) != state._locationID) {
            return SeraOHTFGSMsgTransferRsp::RESULT_BUSY;   //  entering the Parking resource.
        }
    }
    _parkingResourceID = E1Consts::ID_INVALID;
    _transferCommandID = req.commandID().copy();
    _transferCarrierID = req.carrierID().copy();
    _transferSourcePortID = req.sourcePortID();
    _transferDestPortID = req.destPortID();
    _transferStep = SeraOHTACSMsgTransferEventNtf::STEP_DEPARTED;
    _destinationLocationID = sourcePort->locationID();
    publishTransferEvent(_transferStep, SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_SUCCESS, E1Consts::ID_INVALID, state._locationID);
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
