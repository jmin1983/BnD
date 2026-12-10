//
// BaseOnboardGatewayService.cpp
//
// Library: OGSBase
// Package: OnboardGatewayService
// Module:  OGSBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "OGSBase.h"
#include "BaseOnboardGatewayService.h"

#include <B1Redic/B1RedisDirectClient.h>

using namespace Ella;
using namespace Sera;

BaseOnboardGatewayService::BaseOnboardGatewayService(std::shared_ptr<E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName,
                                                     B1String&& serverAddress, int32 adminPort)
    : E1OGSService(productIdentifier, version, std::move(buildDate), std::move(systemName), std::move(serverAddress))
    , _adminPort(adminPort)
{
}

BaseOnboardGatewayService::~BaseOnboardGatewayService()
{
}

B1RedisDirectClient* BaseOnboardGatewayService::initializeRedisClient(B1RedisDirectClientMessageListener* messageListener)
{
    auto client = new B1RedisDirectClient(messageListener);
    if (client->initialize("127.0.0.1", static_cast<uint16>(_adminPort), 0) != true) {
        delete client;
        return nullptr;
    }
    return client;
}
