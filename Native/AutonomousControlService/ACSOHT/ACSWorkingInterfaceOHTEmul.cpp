//
// ACSWorkingInterfaceOHTEmul.cpp
//
// Library: ACSOHT
// Package: AutonomousControlService
// Module:  ACSOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "ACSOHT.h"
#include "ACSWorkingInterfaceOHTEmul.h"
#include "EquipmentEmulatorClient.h"

#include <B1Base/B1TickUtil.h>

#include <E1Base/E1Consts.h>

#include <SeraBase/SeraConsts.h>
#include <SeraOHT/SeraOHTACSMsgE84SignalNtf.h>
#include <SeraOHT/SeraOHTACSMsgMoveNtf.h>
#include <SeraOHT/SeraOHTEmulMsgVehicleStateNtf.h>
#include <SeraOHT/SeraOHTMessageAnalyzer.h>

using namespace Ella;
using namespace Sera;

ACSWorkingInterfaceOHTEmul::ACSWorkingInterfaceOHTEmul(B1String&& emulatorAddress, int32 siteWorkerID, B1String&& workerID, int32 buildNum)
    : ACSWorkingInterfaceOHT()
    , E1BaseClientSessionMessageListener()
    , SeraOHTMessageAnalyzerListener()
    , _emulatorAddress(std::move(emulatorAddress))
    , _siteWorkerID(siteWorkerID)
    , _workerID(std::move(workerID))
    , _buildNum(buildNum)
    , _client()
    , _analyzer()
    , _lock()
    , _stateReceived(false)
    , _locationID(E1Consts::ID_INVALID)
    , _nextLocationID(E1Consts::ID_INVALID)
    , _frontSensor(false)
    , _portFound(false)
    , _e84Signals(0)
    , _activeE84Signals(0)
    , _moveSentTick(0)
{
}

ACSWorkingInterfaceOHTEmul::~ACSWorkingInterfaceOHTEmul()
{
}

bool ACSWorkingInterfaceOHTEmul::isActiveSignal(int32 signal)
{
    switch (signal) {
        case B1E84SignalSequence::SIGNAL_VALID:
        case B1E84SignalSequence::SIGNAL_CS_0:
        case B1E84SignalSequence::SIGNAL_CS_1:
        case B1E84SignalSequence::SIGNAL_TR_REQ:
        case B1E84SignalSequence::SIGNAL_BUSY:
        case B1E84SignalSequence::SIGNAL_COMPT:
        case B1E84SignalSequence::SIGNAL_CONT:
            return true;
        default:
            break;
    }
    return false;
}

bool ACSWorkingInterfaceOHTEmul::isMovingNoLock() const
{
    return E1Consts::isValidID(_nextLocationID) || (_moveSentTick > 0 && B1TickUtil::diffTick(_moveSentTick, B1TickUtil::currentTick()) < CONSTS_MOVE_WAITING_TIME);
}

void ACSWorkingInterfaceOHTEmul::onClientSessionDisconnected(int32 handleID)
{
    B1AutoLock al(_lock);
    _stateReceived = false;
}

void ACSWorkingInterfaceOHTEmul::onRecvClientDataTextMessage(int32 handleID, int32 siteWorkerID, B1String&& message)
{
    _analyzer->analyzeMessage(message, siteWorkerID);
}

bool ACSWorkingInterfaceOHTEmul::onMessageSeraOHTEmulMsgVehicleStateNtf(const SeraOHTEmulMsgVehicleStateNtf& data, int32 siteWorkerID, uint32 requestNumber)
{
    B1AutoLock al(_lock);
    if (data.locationID() != _locationID || data.nextLocationID() >= 0) {
        _moveSentTick = 0;
    }
    _stateReceived = true;
    _locationID = data.locationID();
    _nextLocationID = data.nextLocationID();
    _frontSensor = data.frontSensor();
    _portFound = data.portFound();
    _e84Signals = data.e84Signals();
    return true;
}

bool ACSWorkingInterfaceOHTEmul::initialize()
{
    _analyzer = std::make_shared<SeraOHTMessageAnalyzer>(static_cast<SeraOHTMessageAnalyzerListener*>(this));
    if (_analyzer->initialize() != true) {
        return false;
    }
    _client = std::make_shared<EquipmentEmulatorClient>(CONSTS_MAX_ALIVE_COUNT, CONSTS_ALIVE_INTERVAL, static_cast<E1BaseClientSessionMessageListener*>(this));
    _client->setHello(_siteWorkerID, _workerID.copy(), _buildNum);
    if (_client->initialize() != true) {
        return false;
    }
    if (_client->connect(_emulatorAddress, SeraConsts::PORT_EQUIPMENT_EMULATOR, CONSTS_HANDLE_ID) != true) {
        B1LOG("connect EquipmentEmulator failed: address[%s], port[%d]: retried by the client", _emulatorAddress.cString(), SeraConsts::PORT_EQUIPMENT_EMULATOR);
    }
    return true;
}

void ACSWorkingInterfaceOHTEmul::finalize()
{
    if (_client) {
        _client->finalize();
        _client.reset();
    }
    if (_analyzer) {
        _analyzer->finalize();
        _analyzer.reset();
    }
}

bool ACSWorkingInterfaceOHTEmul::state(State* state) const
{
    B1AutoLock al(_lock);
    if (_stateReceived != true) {
        return false;
    }
    state->_locationID = _locationID;
    state->_moving = isMovingNoLock();
    state->_frontSensor = _frontSensor;
    return true;
}

bool ACSWorkingInterfaceOHTEmul::moveTo(int32 nextLocationID)
{
    SeraOHTACSMsgMoveNtf message;
    message.setNextLocationID(nextLocationID);
    {
        B1AutoLock al(_lock);
        if (_stateReceived != true || isMovingNoLock()) {
            return false;
        }
        _moveSentTick = B1TickUtil::currentTick();
        _activeE84Signals = 0;
    }
    return E1BaseClient::SEND_RESULT_SUCCESS == _client->sendMessage(CONSTS_HANDLE_ID, message);
}

bool ACSWorkingInterfaceOHTEmul::e84Signals(std::vector<bool>* signals) const
{
    B1AutoLock al(_lock);
    if (_stateReceived != true || isMovingNoLock() || _portFound != true) {
        return false;
    }
    signals->assign(B1E84SignalSequence::SIGNAL_COUNTS, false);
    for (int32 signal = 0; signal < B1E84SignalSequence::SIGNAL_COUNTS; ++signal) {
        const int32 bits = isActiveSignal(signal) ? _activeE84Signals : _e84Signals;
        (*signals)[signal] = (bits & (1 << signal)) != 0;
    }
    return true;
}

bool ACSWorkingInterfaceOHTEmul::setE84Signal(B1E84SignalSequence::SIGNAL signal, bool on)
{
    if (isActiveSignal(signal) != true) {
        return false;
    }
    SeraOHTACSMsgE84SignalNtf message;
    message.setSignal(signal);
    message.setOn(on);
    {
        B1AutoLock al(_lock);
        if (_stateReceived != true || isMovingNoLock() || _portFound != true) {
            return false;
        }
        if (on) {
            _activeE84Signals |= (1 << signal);
        }
        else {
            _activeE84Signals &= ~(1 << signal);
        }
    }
    return E1BaseClient::SEND_RESULT_SUCCESS == _client->sendMessage(CONSTS_HANDLE_ID, message);
}
