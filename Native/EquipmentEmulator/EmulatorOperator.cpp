//
// EmulatorOperator.cpp
//
// Library: EquipmentEmulator
// Package: EquipmentEmulator
// Module:  EquipmentEmulator
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "pch.h"
#include "EmulatorOperator.h"

#include <B1Base/B1Archive.h>
#include <B1Base/B1TickUtil.h>
#include <B1Redic/B1RedisDirectClient.h>

#include <E1Base/E1Consts.h>
#include <E1Message/E1BaseMessage.h>
#include <E1Message/E1MsgAlarmClearReq.h>
#include <E1Message/E1MsgAlarmNtf.h>
#include <E1Service/E1BaseService.h>

#include <set>
#include <vector>

using namespace Ella;
using namespace Sera;

EmulatorOperator::EmulatorOperator(int32 serverAdminPort, int32 adminPortBegin)
    : B1RedisDirectClientMessageListener()
    , _serverAdminPort(serverAdminPort)
    , _adminPortBegin(adminPortBegin)
    , _serverClient()
    , _alarmsLock()
    , _alarms()
{
}

EmulatorOperator::~EmulatorOperator()
{
}

bool EmulatorOperator::connect()
{
    auto client = std::make_shared<B1RedisDirectClient>(static_cast<B1RedisDirectClientMessageListener*>(this));
    if (client->initialize("127.0.0.1", static_cast<uint16>(_serverAdminPort), 0) != true) {
        return false;
    }
    std::set<B1String> channels;
    channels.insert(E1BaseService::alarmEventChannel().copy());
    if (client->subscribe(std::move(channels)) != true) {
        client->finalize();
        return false;
    }
    _serverClient = client;
    return true;
}

bool EmulatorOperator::requestAlarmClear(const AlarmKey& alarmKey)
{
    E1MsgAlarmClearReq req;
    req.setSiteWorkerID(E1Consts::ID_INVALID);
    req.setServiceID(std::get<1>(alarmKey));
    req.setSerialNumber(std::get<2>(alarmKey));
    req.setResolvedBy("emulator");
    B1String json;
    if (req.composeToJson(&json) != true) {
        return false;
    }
    B1RedisDirectClient client(nullptr);
    if (client.initialize("127.0.0.1", static_cast<uint16>(_adminPortBegin + std::get<0>(alarmKey)), 0, false) != true) {
        return false;
    }
    const bool result = client.publish(E1BaseService::subscribingChannel(E1Consts::toServiceName(std::get<1>(alarmKey))), json, false);
    client.finalize();
    return result;
}

void EmulatorOperator::onRecvMessagePublish(const B1String& channel, const B1String& message)
{
    B1Archive archive;
    B1String messageID;
    if (archive.fromString(message) != true || archive.readData(E1BaseMessage::messageIDKey(), &messageID) != true || messageID != E1MsgAlarmNtf::messageString()) {
        return;
    }
    E1MsgAlarmNtf ntf;
    archive.toObject(&ntf);
    if (E1Consts::isValidID(ntf.siteWorkerID()) != true) {
        return; //  an alarm of the server itself.
    }
    const AlarmKey alarmKey(ntf.siteWorkerID(), ntf.serviceID(), ntf.serialNumber());
    B1AutoLock al(_alarmsLock);
    if (ntf.isCleared()) {
        _alarms.erase(alarmKey);
    }
    else if (_alarms.find(alarmKey) == _alarms.end()) {
        _alarms[alarmKey] = B1TickUtil::currentTick() + CONSTS_ALARM_CLEAR_DELAY;
    }
}

void EmulatorOperator::process()
{
    if (nullptr == _serverClient && connect() != true) {
        return;
    }
    std::vector<AlarmKey> alarmKeys;
    {
        const uint64 now = B1TickUtil::currentTick();
        B1AutoLock al(_alarmsLock);
        for (auto& alarm : _alarms) {
            if (alarm.second <= now) {
                alarm.second = now + CONSTS_ALARM_CLEAR_DELAY;  //  asked again if not cleared.
                alarmKeys.push_back(alarm.first);
            }
        }
    }
    for (const auto& alarmKey : alarmKeys) {
        const bool result = requestAlarmClear(alarmKey);
        B1LOG("operator: alarm clear requested: site_worker_id[%d], service_id[%d], serial_number[%lld], sent[%d]",
              std::get<0>(alarmKey), std::get<1>(alarmKey), std::get<2>(alarmKey), result ? 1 : 0);
    }
}

void EmulatorOperator::stop()
{
    if (_serverClient) {
        _serverClient->resetMessageListener();
        _serverClient->finalize();
        _serverClient.reset();
    }
}
