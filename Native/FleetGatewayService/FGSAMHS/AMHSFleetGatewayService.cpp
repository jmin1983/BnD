//
// AMHSFleetGatewayService.cpp
//
// Library: FGSAMHS
// Package: FleetGatewayService
// Module:  FGSAMHS
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "FGSAMHS.h"
#include "AMHSFleetGatewayService.h"
#include "FGSAMHSServer.h"

using namespace Ella;
using namespace Sera;

AMHSFleetGatewayService::AMHSFleetGatewayService(std::shared_ptr<E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName,
                                                 int32 adminPort, int32 hostPort)
    : BaseFleetGatewayService(productIdentifier, version, std::move(buildDate), std::move(systemName), adminPort)
    , _hostPort(hostPort)
    , _amhsServer()
{
}

AMHSFleetGatewayService::~AMHSFleetGatewayService()
{
}

bool AMHSFleetGatewayService::implStart()
{
    if (BaseFleetGatewayService::implStart() != true) {
        return false;
    }
    _amhsServer = implCreateAMHSServer();
    if (nullptr == _amhsServer || _amhsServer->initialize(_hostPort) != true) {
        B1LOG("initialize amhs server failed: port[%d]", _hostPort);
        return false;
    }
    return true;
}

void AMHSFleetGatewayService::implStop()
{
    if (_amhsServer) {
        _amhsServer->finalize();
    }
    BaseFleetGatewayService::implStop();
}

FGSAMHSServer* AMHSFleetGatewayService::amhsServer() const
{
    return _amhsServer.get();
}
