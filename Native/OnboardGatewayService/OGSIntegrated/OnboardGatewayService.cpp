//
// OnboardGatewayService.cpp
//
// Library: OGSIntegrated
// Package: OnboardGatewayService
// Module:  OGSIntegrated
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "OGSIntegrated.h"
#include "OnboardGatewayService.h"

#include <OHTOnboardGatewayService.h>

#include <E1Base/E1Consts.h>

#include <SeraBase/SeraBuildInfo.h>
#include <SeraBase/SeraProductIdentifier.h>

using namespace Ella;
using namespace Sera;

OnboardGatewayService::OnboardGatewayService(const E1ConfFileReader& config)
    : _adminPort(config.adminPort())
    , _serverAddress(config.serverAddress().copy())
{
}

auto OnboardGatewayService::createMainService(std::shared_ptr<E1ProductIdentifier> productIdentifier) -> std::shared_ptr<BaseOnboardGatewayService>
{
    return std::make_shared<OHTOnboardGatewayService>(productIdentifier, VERSION_OGS_LATEST, g_buildDate.copy(), "Sera", _serverAddress.copy(), _adminPort);
}

int32 OnboardGatewayService::serviceID() const
{
    return E1Consts::SERVICE_ID_OGS;
}

E1ProductIdentifier* OnboardGatewayService::createProductIdentifier(int32 serviceID)
{
    return new SeraProductIdentifier(serviceID);
}
