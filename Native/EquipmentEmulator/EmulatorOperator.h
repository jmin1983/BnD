//
// EmulatorOperator.h
//
// Library: EquipmentEmulator
// Package: EquipmentEmulator
// Module:  EquipmentEmulator
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _EQUIPMENT_EMULATOR_EMULATOR_OPERATOR_H
#define _EQUIPMENT_EMULATOR_EMULATOR_OPERATOR_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1Lock.h>
#include <B1Redic/B1RedisDirectClientMessageListener.h>

#include <map>
#include <memory>
#include <tuple>

namespace BnD {
    class B1RedisDirectClient;
}

namespace Sera {
    //  a virtual operator for the emulator: clears the alarm of a Worker a while after it is published on the server AS.
    //  the clear request goes to the AS of the Worker directly (the path through the server is not made yet).
    class EmulatorOperator : protected B1RedisDirectClientMessageListener {
    public:
        EmulatorOperator(int32 serverAdminPort, int32 adminPortBegin);
        virtual ~EmulatorOperator();
    private:
        enum CONSTS {
            CONSTS_ALARM_CLEAR_DELAY = 10000,
        };
        typedef std::tuple<int32, int32, int64> AlarmKey;   //  tuple<site_worker_id, service_id, serial_number>
        const int32 _serverAdminPort;
        const int32 _adminPortBegin;    //  AdminPort = _adminPortBegin + SiteWorkerID.
        std::shared_ptr<B1RedisDirectClient> _serverClient;
        B1Lock _alarmsLock;
        std::map<AlarmKey, uint64> _alarms; //  map<alarm, tick at which the clear request is sent>
    private:
        bool connect();
        bool requestAlarmClear(const AlarmKey& alarmKey);
    protected:
        void onRecvMessagePublish(const B1String& channel, const B1String& message) final;
    public:
        void process();
        void stop();
    };
}   //  !Sera

#endif  // !_EQUIPMENT_EMULATOR_EMULATOR_OPERATOR_H
