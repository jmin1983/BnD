//
// OHTEmulator.h
//
// Library: SeraEmulation
// Package: SeraSDK
// Module:  SeraEmulation
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERAEMULATION_OHT_EMULATOR_H
#define _SERAEMULATION_OHT_EMULATOR_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1Lock.h>

#include <E1Base/E1Consts.h>

#include <atomic>
#include <map>
#include <memory>
#include <thread>

namespace Sera {
    class SeraLayout;
    //  OHTs on the rails (basic operation): vehicles move Location by Location at a fixed speed.
    //  front sensor: on when the next Location is taken by another vehicle. later: acceleration, detection area, fault injection.
    class OHTEmulator {
    public:
        OHTEmulator();
        virtual ~OHTEmulator();
    public:
        struct VehicleState {
            VehicleState() : _locationID(Ella::E1Consts::ID_INVALID), _nextLocationID(Ella::E1Consts::ID_INVALID), _progress(0), _frontSensor(false) {}
            int32 _locationID;
            int32 _nextLocationID;  //  -1 if stopped.
            int32 _progress;        //  mm moved into the next Location.
            bool _frontSensor;
        };
    private:
        enum CONSTS {
            CONSTS_PROCESS_INTERVAL = 50,
        };
        mutable B1Lock _lock;
        std::shared_ptr<const SeraLayout> _layout;
        int32 _speed;   //  mm/s
        std::map<int32, VehicleState> _vehicles;    //  map<site_worker_id, state>
        std::atomic<bool> _running;
        std::thread _thread;
    private:
        void process(int32 elapsedMilliseconds);
    public:
        bool start(std::shared_ptr<const SeraLayout> layout, int32 speed);
        void stop();
        bool addVehicle(int32 siteWorkerID, int32 locationID);
        bool moveTo(int32 siteWorkerID, int32 nextLocationID);  //  to one of the next Locations of the current one.
        bool vehicleState(int32 siteWorkerID, VehicleState* state) const;
        std::map<int32, VehicleState> vehicles() const;
    };
}   //  !Sera

#endif  // !_SERAEMULATION_OHT_EMULATOR_H
