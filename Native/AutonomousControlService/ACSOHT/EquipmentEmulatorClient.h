//
// EquipmentEmulatorClient.h
//
// Library: ACSOHT
// Package: AutonomousControlService
// Module:  ACSOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _ACSOHT_EQUIPMENT_EMULATOR_CLIENT_H
#define _ACSOHT_EQUIPMENT_EMULATOR_CLIENT_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Network/E1BaseClient.h>

namespace Ella {
    class E1BaseClientSessionMessageListener;
    class E1BaseMessage;
}

namespace Sera {
    //  ACS EMUL -> EquipmentEmulator.
    class EquipmentEmulatorClient : public Ella::E1BaseClient {
    public:
        EquipmentEmulatorClient(int32 maxAliveCount, int32 aliveInterval, Ella::E1BaseClientSessionMessageListener* listener);
        virtual ~EquipmentEmulatorClient();
    protected:
        Ella::E1BaseClientSessionMessageListener* _listener;
    protected:
        B1BaseClientSession* createE1BaseClientSession(B1ClientSocket* clientSocket, void* param) final;
    public:
        SEND_RESULT sendMessage(int32 handleID, const Ella::E1BaseMessage& message);
    };
}   //  !Sera

#endif  // !_ACSOHT_EQUIPMENT_EMULATOR_CLIENT_H
