//
// EquipmentEmulatorServer.h
//
// Library: EquipmentEmulator
// Package: EquipmentEmulator
// Module:  EquipmentEmulator
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _EQUIPMENT_EMULATOR_SERVER_H
#define _EQUIPMENT_EMULATOR_SERVER_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Network/E1BaseServer.h>

namespace Ella {
    class E1BaseMessage;
    class E1BaseServerSessionMessageListener;
}

namespace Sera {
    class EquipmentEmulator;
    //  ACS EMUL -> EquipmentEmulator. siteWorkerID: SiteWorkerID of the OHT on the other end of the session.
    class EquipmentEmulatorServer : public Ella::E1BaseServer {
    public:
        EquipmentEmulatorServer(int32 maxAliveCount, int32 aliveInterval, EquipmentEmulator* owner, Ella::E1BaseServerSessionMessageListener* listener);
        virtual ~EquipmentEmulatorServer();
    protected:
        EquipmentEmulator* _owner;
        Ella::E1BaseServerSessionMessageListener* _listener;
    protected:
        void implOnHelloChecked(const Ella::E1BaseProtocol::DataHelloReq& hello, const B1String& peerAddress, int32 result, const B1String& reason, int32 siteWorkerID) final;
        B1BaseServerSession* createSession(B1ServerSocket* serverSocket) final;
    public:
        SEND_RESULT sendMessage(int32 siteWorkerID, const Ella::E1BaseMessage& message);
    };
}   //  !Sera

#endif  // !_EQUIPMENT_EMULATOR_SERVER_H
