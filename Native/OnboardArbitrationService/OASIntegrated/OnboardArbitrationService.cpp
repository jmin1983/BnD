//
// OnboardArbitrationService.cpp
//
// Library: OASIntegrated
// Package: OnboardArbitrationService
// Module:  OASIntegrated
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "OASIntegrated.h"
#include "OnboardArbitrationService.h"

#include <E1Base/E1Consts.h>

#include <SeraBase/SeraBuildInfo.h>
#include <SeraBase/SeraProductIdentifier.h>

using namespace Ella;
using namespace Sera;

OnboardArbitrationService::OnboardArbitrationService(const E1ConfFileReader& config)
    : _adminPort(config.adminPort())
    , _serverAddress(config.serverAddress().copy())
{
}

auto OnboardArbitrationService::createMainService(std::shared_ptr<E1ProductIdentifier> productIdentifier) -> std::shared_ptr<BaseOnboardArbitrationService>
{
    return std::make_shared<BaseOnboardArbitrationService>(productIdentifier, VERSION_OAS_LATEST, g_buildDate.copy(), "Sera", _serverAddress.copy(), _adminPort);
}

int32 OnboardArbitrationService::serviceID() const
{
    return E1Consts::SERVICE_ID_OAS;
}

E1ProductIdentifier* OnboardArbitrationService::createProductIdentifier(int32 serviceID)
{
    return new SeraProductIdentifier(serviceID);
}
