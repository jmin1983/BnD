//
// BaseOnboardArbitrationService.cpp
//
// Library: OASBase
// Package: OnboardArbitrationService
// Module:  OASBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "OASBase.h"
#include "BaseOnboardArbitrationService.h"

#include <B1Base/B1Archive.h>
#include <B1Redic/B1RedisDirectClient.h>

#include <E1Base/E1Consts.h>
#include <E1Message/E1BaseMessage.h>

#include <SeraBase/SeraLayout.h>
#include <SeraBase/SeraLayoutMsg.h>

using namespace Ella;
using namespace Sera;

BaseOnboardArbitrationService::BaseOnboardArbitrationService(std::shared_ptr<E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName, B1String&& serverAddress, int32 adminPort)
    : E1OASService(productIdentifier, version, std::move(buildDate), std::move(systemName), std::move(serverAddress))
    , _adminPort(adminPort)
    , _layoutLock()
    , _layout()
{
}

BaseOnboardArbitrationService::~BaseOnboardArbitrationService()
{
}

B1RedisDirectClient* BaseOnboardArbitrationService::initializeRedisClient(B1RedisDirectClientMessageListener* messageListener)
{
    auto client = new B1RedisDirectClient(messageListener);
    if (client->initialize("127.0.0.1", static_cast<uint16>(_adminPort), 0) != true) {
        delete client;
        return nullptr;
    }
    return client;
}

int32 BaseOnboardArbitrationService::implResourceCapacity(int32 resourceID) const
{
    B1AutoLock al(_layoutLock);
    return _layout ? _layout->resourceCapacity(resourceID) : static_cast<int32>(E1Consts::RESOURCE_CAPACITY_UNKNOWN);
}

std::map<B1String, int32> BaseOnboardArbitrationService::implSiteInfoItemVersions() const
{
    std::map<B1String, int32> versions;
    B1AutoLock al(_layoutLock);
    versions[SeraLayout::itemName().copy()] = _layout ? _layout->version() : 0;
    return versions;
}

void BaseOnboardArbitrationService::implOnRecvSiteInfoItem(const B1String& message)
{
    B1Archive archive;
    B1String messageID;
    if (archive.fromString(message) != true || archive.readData(E1BaseMessage::messageIDKey(), &messageID) != true || messageID != SeraLayoutMsg::messageString()) {
        return;
    }
    SeraLayoutMsg msg;
    archive.toObject(&msg);
    const SeraLayout* received = msg.toObject();
    if (nullptr == received) {
        return;
    }
    auto layout = std::make_shared<SeraLayout>();
    B1String text;
    static_cast<const B1Object*>(received)->archiveToString(&text);
    static_cast<B1Object*>(layout.get())->unarchiveFromString(text);
    B1String reason;
    if (layout->validate(&reason) != true) {
        B1LOG("invalid layout received: version[%d], %s", layout->version(), reason.cString());
        return;
    }
    layout->writeToRedisNow(redisDirectClient());
    B1LOG("layout received: version[%d], locations[%u], resources[%u], ports[%u]",
          layout->version(), static_cast<uint32>(layout->locations().size()), static_cast<uint32>(layout->resources().size()), static_cast<uint32>(layout->ports().size()));
    B1AutoLock al(_layoutLock);
    _layout = layout;
}

bool BaseOnboardArbitrationService::implStart()
{
    if (E1OASService::implStart() != true) {
        return false;
    }
    auto layout = std::make_shared<SeraLayout>();
    if (layout->readFromRedis(redisDirectClient())) {
        B1AutoLock al(_layoutLock);
        _layout = layout;
    }
    return true;
}
