//
// FleetGatewayService.cpp
//
// Library: FGSIntegrated
// Package: FleetGatewayService
// Module:  FGSIntegrated
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "FGSIntegrated.h"
#include "FleetGatewayService.h"

#include <OHTFleetGatewayService.h>

#include <E1Base/E1Consts.h>

#include <SeraBase/SeraBuildInfo.h>
#include <SeraBase/SeraConsts.h>
#include <SeraBase/SeraProductIdentifier.h>

using namespace Ella;
using namespace Sera;

FleetGatewayService::FleetGatewayService(const E1ConfFileReader& config)
    : _adminPort(config.adminPort())
{
}

auto FleetGatewayService::createMainService(std::shared_ptr<E1ProductIdentifier> productIdentifier) -> std::shared_ptr<BaseFleetGatewayService>
{
    return std::make_shared<OHTFleetGatewayService>(productIdentifier, VERSION_FGS_LATEST, g_buildDate.copy(), "Sera", _adminPort, SeraConsts::PORT_HOST);
}

int32 FleetGatewayService::serviceID() const
{
    return E1Consts::SERVICE_ID_FGS;
}

E1ProductIdentifier* FleetGatewayService::createProductIdentifier(int32 serviceID)
{
    return new SeraProductIdentifier(serviceID);
}
