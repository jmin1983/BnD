//
// BaseFleetGatewayService.cpp
//
// Library: FGSBase
// Package: FleetGatewayService
// Module:  FGSBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "FGSBase.h"
#include "BaseFleetGatewayService.h"

#include <B1Redic/B1RedisDirectClient.h>

#include <SeraBase/SeraLayout.h>

using namespace Ella;
using namespace Sera;

BaseFleetGatewayService::BaseFleetGatewayService(std::shared_ptr<E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName,
                                                 int32 adminPort)
    : E1FGSService(productIdentifier, version, std::move(buildDate), std::move(systemName))
    , _adminPort(adminPort)
    , _layout()
{
}

BaseFleetGatewayService::~BaseFleetGatewayService()
{
}

B1RedisDirectClient* BaseFleetGatewayService::initializeRedisClient(B1RedisDirectClientMessageListener* messageListener)
{
    auto client = new B1RedisDirectClient(messageListener);
    if (client->initialize("127.0.0.1", static_cast<uint16>(_adminPort), 0) != true) {
        delete client;
        return nullptr;
    }
    return client;
}

bool BaseFleetGatewayService::implStart()
{
    if (E1FGSService::implStart() != true) {
        return false;
    }
    auto layout = std::make_shared<SeraLayout>();
    if (layout->readFromRedis(redisDirectClient()) != true) {
        B1LOG("read layout failed");
        return false;
    }
    _layout = layout;
    return true;
}

const SeraLayout* BaseFleetGatewayService::layout() const
{
    return _layout.get();
}
