//
// EquipmentEmulatorClient.cpp
//
// Library: ACSOHT
// Package: AutonomousControlService
// Module:  ACSOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "ACSOHT.h"
#include "EquipmentEmulatorClient.h"

#include <E1Message/E1BaseMessage.h>
#include <E1Network/E1BaseClientSession.h>

using namespace Ella;
using namespace Sera;

EquipmentEmulatorClient::EquipmentEmulatorClient(int32 maxAliveCount, int32 aliveInterval, E1BaseClientSessionMessageListener* listener)
    : E1BaseClient("EquipmentEmulator", maxAliveCount, aliveInterval)
    , _listener(listener)
{
}

EquipmentEmulatorClient::~EquipmentEmulatorClient()
{
}

auto EquipmentEmulatorClient::createE1BaseClientSession(B1ClientSocket* clientSocket, void* param) -> B1BaseClientSession*
{
    return new E1BaseClientSession(clientSocket, this, this, _maxAliveCount, _listener);
}

auto EquipmentEmulatorClient::sendMessage(int32 handleID, const E1BaseMessage& message) -> SEND_RESULT
{
    B1String json;
    if (message.composeToJson(&json) != true) {
        B1LOG("compose failed: handle_id[%d], %s", handleID, message.toString().cString());
        return SEND_RESULT_NETWORK_ERROR;
    }
    return sendTextMessage(handleID, json);
}
