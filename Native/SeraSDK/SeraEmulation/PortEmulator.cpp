//
// PortEmulator.cpp
//
// Library: SeraEmulation
// Package: SeraSDK
// Module:  SeraEmulation
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraEmulation.h"
#include "PortEmulator.h"

#include <B1Base/B1TickUtil.h>

#include <SeraBase/SeraLayout.h>

#include <chrono>

using namespace Sera;

PortEmulator::PortEmulator()
    : _lock()
    , _layout()
    , _ports()
    , _running(false)
    , _thread()
{
}

PortEmulator::~PortEmulator()
{
    stop();
}

void PortEmulator::process()
{
    B1AutoLock al(_lock);
    for (auto& port : _ports) {
        processPort(port.first, port.second.get());
    }
}

void PortEmulator::processPort(int32 portID, PortState* port)
{
    B1E84SignalSequence& sequence = port->_sequence;
    std::vector<bool>& signals = sequence.signals();
    if (sequence.isInSequence() != true && signals[B1E84SignalSequence::SIGNAL_VALID] != true) {
        port->_isLoadingSequence = port->_carrierPresent != true;
    }
    const bool isLoading = port->_isLoadingSequence;
    if (sequence.isSequenceSignalInvalid(isLoading)) {
        B1LOG("port e84 signal invalid: port_id[%d], %s", portID, sequence.toString().cString());
        resetPort(portID, port);
        return;
    }
    if (sequence.isSequenceTimedOut() != B1E84SignalSequence::TIMEOUT_NA) {
        B1LOG("port e84 timeout: port_id[%d], sequence[%d]", portID, sequence.sequence());
        resetPort(portID, port);
        return;
    }
    while (sequence.proceedNextSequence(isLoading)) {
    }
    if (sequence.passiveNeedToTurnOnLREQ(isLoading)) {
        signals[B1E84SignalSequence::SIGNAL_L_REQ] = true;
    }
    if (sequence.passiveNeedToTurnOnUREQ(isLoading)) {
        signals[B1E84SignalSequence::SIGNAL_U_REQ] = true;
    }
    if (sequence.passiveNeedToTurnOnREADY()) {
        signals[B1E84SignalSequence::SIGNAL_READY] = true;
    }
    if (sequence.isTransferBeginSequence()) {
        const uint64 now = B1TickUtil::currentTick();
        if (0 == port->_handoffEndTick) {
            port->_handoffEndTick = now + CONSTS_HANDOFF_TIME;
        }
        else if (now >= port->_handoffEndTick) {
            port->_handoffEndTick = 0;
            port->_carrierPresent = isLoading;
            signals[isLoading ? B1E84SignalSequence::SIGNAL_L_REQ : B1E84SignalSequence::SIGNAL_U_REQ] = false;
            B1LOG("port carrier %s: port_id[%d]", isLoading ? "placed" : "removed", portID);
        }
    }
    if (sequence.passiveNeedToTurnOffREADY()) {
        signals[B1E84SignalSequence::SIGNAL_READY] = false;
    }
}

void PortEmulator::resetPort(int32 portID, PortState* port)
{
    std::vector<bool>& signals = port->_sequence.signals();
    signals[B1E84SignalSequence::SIGNAL_L_REQ] = false;
    signals[B1E84SignalSequence::SIGNAL_U_REQ] = false;
    signals[B1E84SignalSequence::SIGNAL_READY] = false;
    port->_handoffEndTick = 0;
    port->_sequence.resetSequence();
}

auto PortEmulator::findPortAt(int32 locationID) const -> PortState*
{
    for (const auto& port : _ports) {
        if (port.second->_locationID == locationID) {
            return port.second.get();
        }
    }
    return nullptr;
}

bool PortEmulator::start(std::shared_ptr<const SeraLayout> layout, uint32 e84Timeout)
{
    if (_running || nullptr == layout) {
        return false;
    }
    B1E84SignalSequence::initTimeoutValues(std::vector<uint32>(B1E84SignalSequence::TIMEOUT_COUNTS, e84Timeout));
    {
        B1AutoLock al(_lock);
        _layout = layout;
        _ports.clear();
        for (const auto& port : _layout->ports()) {
            auto state = std::make_unique<PortState>();
            state->_locationID = port.locationID();
            state->_sequence.signals()[B1E84SignalSequence::SIGNAL_HO_AVBL] = true;
            state->_sequence.signals()[B1E84SignalSequence::SIGNAL_ES] = true;
            _ports[port.portID()] = std::move(state);
        }
    }
    _running = true;
    _thread = std::thread([this]() {
        while (_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(CONSTS_PROCESS_INTERVAL));
            process();
        }
    });
    return true;
}

void PortEmulator::stop()
{
    _running = false;
    if (_thread.joinable()) {
        _thread.join();
    }
}

bool PortEmulator::setCarrierPresent(int32 portID, bool present)
{
    B1AutoLock al(_lock);
    auto itr = _ports.find(portID);
    if (itr == _ports.end() || itr->second->_sequence.isInSequence()) {
        return false;
    }
    itr->second->_carrierPresent = present;
    return true;
}

bool PortEmulator::isCarrierPresent(int32 portID) const
{
    B1AutoLock al(_lock);
    auto itr = _ports.find(portID);
    return itr != _ports.end() && itr->second->_carrierPresent;
}

bool PortEmulator::e84Signals(int32 locationID, std::vector<bool>* signals) const
{
    B1AutoLock al(_lock);
    PortState* port = findPortAt(locationID);
    if (nullptr == port) {
        return false;
    }
    *signals = port->_sequence.signals();
    return true;
}

bool PortEmulator::setE84Signal(int32 locationID, B1E84SignalSequence::SIGNAL signal, bool on)
{
    switch (signal) {
        case B1E84SignalSequence::SIGNAL_VALID:
        case B1E84SignalSequence::SIGNAL_CS_0:
        case B1E84SignalSequence::SIGNAL_CS_1:
        case B1E84SignalSequence::SIGNAL_TR_REQ:
        case B1E84SignalSequence::SIGNAL_BUSY:
        case B1E84SignalSequence::SIGNAL_COMPT:
        case B1E84SignalSequence::SIGNAL_CONT:
            break;
        default:
            return false;
    }
    B1AutoLock al(_lock);
    PortState* port = findPortAt(locationID);
    if (nullptr == port) {
        return false;
    }
    port->_sequence.signals()[signal] = on;
    return true;
}
