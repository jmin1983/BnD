//
// FleetArbitrationService.cpp
//
// Library: FASIntegrated
// Package: FleetArbitrationService
// Module:  FASIntegrated
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "FASIntegrated.h"
#include "FleetArbitrationService.h"

#include <E1Base/E1Consts.h>

#include <SeraBase/SeraBuildInfo.h>
#include <SeraBase/SeraProductIdentifier.h>

using namespace Ella;
using namespace Sera;

FleetArbitrationService::FleetArbitrationService(const E1ConfFileReader& config)
    : _adminPort(config.adminPort())
{
}

auto FleetArbitrationService::createMainService(std::shared_ptr<E1ProductIdentifier> productIdentifier) -> std::shared_ptr<BaseFleetArbitrationService>
{
    return std::make_shared<BaseFleetArbitrationService>(productIdentifier, VERSION_FAS_LATEST, g_buildDate.copy(), "Sera", _adminPort);
}

int32 FleetArbitrationService::serviceID() const
{
    return E1Consts::SERVICE_ID_FAS;
}

E1ProductIdentifier* FleetArbitrationService::createProductIdentifier(int32 serviceID)
{
    return new SeraProductIdentifier(serviceID);
}
