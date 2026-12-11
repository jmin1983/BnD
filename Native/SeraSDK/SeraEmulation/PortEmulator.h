//
// PortEmulator.h
//
// Library: SeraEmulation
// Package: SeraSDK
// Module:  SeraEmulation
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERAEMULATION_PORT_EMULATOR_H
#define _SERAEMULATION_PORT_EMULATOR_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1Lock.h>
#include <B1PIO/B1E84SignalSequence.h>

#include <E1Base/E1Consts.h>

#include <atomic>
#include <map>
#include <memory>
#include <thread>
#include <vector>

namespace Sera {
    class SeraLayout;
    //  load ports of the equipment (basic operation): E84 passive side of every port in the layout.
    //  a port with a carrier runs the unload sequence (U_REQ), an empty port the load sequence (L_REQ).
    //  the carrier is handed off a fixed time after BUSY on. later: carrier ID, fault injection.
    class PortEmulator {
    public:
        PortEmulator();
        virtual ~PortEmulator();
    private:
        enum CONSTS {
            CONSTS_PROCESS_INTERVAL = 50,
            CONSTS_HANDOFF_TIME = 1000,
        };
        struct PortState {
            PortState() : _locationID(Ella::E1Consts::ID_INVALID), _carrierPresent(false), _isLoadingSequence(false), _handoffEndTick(0), _sequence() {}
            int32 _locationID;
            bool _carrierPresent;
            bool _isLoadingSequence;
            uint64 _handoffEndTick;     //  0 if no handoff is in progress.
            BnD::B1E84SignalSequence _sequence;
        };
        mutable B1Lock _lock;
        std::shared_ptr<const SeraLayout> _layout;
        std::map<int32, std::unique_ptr<PortState> > _ports;    //  map<port_id, state>
        std::atomic<bool> _running;
        std::thread _thread;
    private:
        void process();
        void processPort(int32 portID, PortState* port);
        void resetPort(int32 portID, PortState* port);
        PortState* findPortAt(int32 locationID) const;
    public:
        bool start(std::shared_ptr<const SeraLayout> layout, uint32 e84Timeout);
        void stop();
        bool setCarrierPresent(int32 portID, bool present);
        bool isCarrierPresent(int32 portID) const;
        bool e84Signals(int32 locationID, std::vector<bool>* signals) const;  //  false if no port at the Location.
        bool setE84Signal(int32 locationID, BnD::B1E84SignalSequence::SIGNAL signal, bool on); //  active signals only.
    };
}   //  !Sera

#endif  // !_SERAEMULATION_PORT_EMULATOR_H
