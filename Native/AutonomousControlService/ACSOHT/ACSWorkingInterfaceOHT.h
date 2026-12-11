//
// ACSWorkingInterfaceOHT.h
//
// Library: ACSOHT
// Package: AutonomousControlService
// Module:  ACSOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _ACSOHT_ACS_WORKING_INTERFACE_OHT_H
#define _ACSOHT_ACS_WORKING_INTERFACE_OHT_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1PIO/B1E84SignalSequence.h>

#include <E1Base/E1Consts.h>

#include <vector>

namespace Sera {
    //  hardware boundary of ACS (same idea as Singal DCSWorkingInterface): chosen by ControllerType.
    class ACSWorkingInterfaceOHT {
    public:
        virtual ~ACSWorkingInterfaceOHT() {}
    public:
        struct State {
            State() : _locationID(Ella::E1Consts::ID_INVALID), _moving(false), _frontSensor(false) {}
            int32 _locationID;
            bool _moving;
            bool _frontSensor;
        };
    public:
        virtual bool initialize() = 0;
        virtual void finalize() = 0;
        virtual bool state(State* state) const = 0;
        virtual bool moveTo(int32 nextLocationID) = 0;  //  to one of the next Locations of the current one.
        virtual bool e84Signals(std::vector<bool>* signals) const = 0; //  E84 signals with the port in front. false if no port.
        virtual bool setE84Signal(BnD::B1E84SignalSequence::SIGNAL signal, bool on) = 0;   //  active signals only.
    };
}   //  !Sera

#endif  // !_ACSOHT_ACS_WORKING_INTERFACE_OHT_H
