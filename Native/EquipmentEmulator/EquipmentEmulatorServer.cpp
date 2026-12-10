//
// EquipmentEmulatorServer.cpp
//
// Library: EquipmentEmulator
// Package: EquipmentEmulator
// Module:  EquipmentEmulator
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "pch.h"
#include "EquipmentEmulator.h"
#include "EquipmentEmulatorServer.h"

#include <E1Message/E1BaseMessage.h>
#include <E1Network/E1BaseServerSession.h>

using namespace Ella;
using namespace Sera;

EquipmentEmulatorServer::EquipmentEmulatorServer(int32 maxAliveCount, int32 aliveInterval, EquipmentEmulator* owner, E1BaseServerSessionMessageListener* listener)
    : E1BaseServer("EquipmentEmulator", maxAliveCount, aliveInterval)
    , _owner(owner)
    , _listener(listener)
{
}

EquipmentEmulatorServer::~EquipmentEmulatorServer()
{
}

void EquipmentEmulatorServer::implOnHelloChecked(const E1BaseProtocol::DataHelloReq& hello, const B1String& peerAddress, int32 result, const B1String& reason, int32 siteWorkerID)
{
    if (E1BaseProtocol::HELLO_RESULT_ACCEPTED == result) {
        _owner->onVehicleConnected(siteWorkerID);
    }
}

auto EquipmentEmulatorServer::createSession(B1ServerSocket* serverSocket) -> B1BaseServerSession*
{
    return new E1BaseServerSession(serverSocket, this, this, _maxAliveCount, _listener);
}

auto EquipmentEmulatorServer::sendMessage(int32 siteWorkerID, const E1BaseMessage& message) -> SEND_RESULT
{
    B1String json;
    if (message.composeToJson(&json) != true) {
        B1LOG("compose failed: site_worker_id[%d], %s", siteWorkerID, message.toString().cString());
        return SEND_RESULT_NETWORK_ERROR;
    }
    return sendTextMessage(siteWorkerID, json);
}
