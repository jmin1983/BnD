//
// BaseFleetArbitrationService.cpp
//
// Library: FASBase
// Package: FleetArbitrationService
// Module:  FASBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "FASBase.h"
#include "BaseFleetArbitrationService.h"

#include <B1Redic/B1RedisDirectClient.h>

#include <SeraBase/SeraLayout.h>

using namespace Ella;
using namespace Sera;

BaseFleetArbitrationService::BaseFleetArbitrationService(std::shared_ptr<E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName, int32 adminPort)
    : E1FASService(productIdentifier, version, std::move(buildDate), std::move(systemName))
    , _adminPort(adminPort)
    , _layoutLock()
    , _layout()
{
}

BaseFleetArbitrationService::~BaseFleetArbitrationService()
{
}

B1RedisDirectClient* BaseFleetArbitrationService::initializeRedisClient(B1RedisDirectClientMessageListener* messageListener)
{
    auto client = new B1RedisDirectClient(messageListener);
    if (client->initialize("127.0.0.1", static_cast<uint16>(_adminPort), 0) != true) {
        delete client;
        return nullptr;
    }
    return client;
}

auto BaseFleetArbitrationService::implSiteInfoItem(const B1String& name, int32* version) const -> std::shared_ptr<const E1NotifiableObject>
{
    if (name != SeraLayout::itemName()) {
        return nullptr;
    }
    B1AutoLock al(_layoutLock);
    if (nullptr == _layout) {
        auto layout = std::make_shared<SeraLayout>();
        B1String reason;
        if (layout->readFromRedis(redisDirectClient()) != true) {
            B1LOG("no layout in the AS");
            return nullptr;
        }
        if (layout->validate(&reason) != true) {
            B1LOG("invalid layout: %s", reason.cString());
            return nullptr;
        }
        _layout = layout;
    }
    *version = _layout->version();
    return _layout;
}
