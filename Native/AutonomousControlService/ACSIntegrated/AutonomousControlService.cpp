//
// AutonomousControlService.cpp
//
// Library: ACSIntegrated
// Package: AutonomousControlService
// Module:  ACSIntegrated
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "ACSIntegrated.h"
#include "AutonomousControlService.h"

#include <ACSWorkingInterfaceOHT.h>
#include <ACSWorkingInterfaceOHTEmul.h>
#include <OHTAutonomousControlService.h>

#include <E1Base/E1Consts.h>

#include <SeraBase/SeraBuildInfo.h>
#include <SeraBase/SeraProductIdentifier.h>

using namespace Ella;
using namespace Sera;

AutonomousControlService::AutonomousControlService(const E1ConfFileReader& config)
    : _adminPort(config.adminPort())
    , _serverAddress(config.serverAddress().copy())
{
}

auto AutonomousControlService::createMainService(std::shared_ptr<E1ProductIdentifier> productIdentifier) -> std::shared_ptr<BaseAutonomousControlService>
{
    if (productIdentifier->type() != SeraProductIdentifier::SERA_TYPE_OHT) {
        B1LOG("not supported type: type[%d]", productIdentifier->type());
        return nullptr;
    }
    std::shared_ptr<ACSWorkingInterfaceOHT> workingInterface;
    switch (productIdentifier->controllerType()) {
        case SeraProductIdentifier::SERA_CONTROLLER_TYPE_EMUL:
            workingInterface = std::make_shared<ACSWorkingInterfaceOHTEmul>(_serverAddress.copy(), productIdentifier->siteWorkerID(), productIdentifier->workerID().copy(), VERSION_ACS_LATEST);
            break;
        default:
            B1LOG("not supported controller type: controller_type[%d]", productIdentifier->controllerType());
            return nullptr;
    }
    return std::make_shared<OHTAutonomousControlService>(productIdentifier, VERSION_ACS_LATEST, g_buildDate.copy(), "Sera", _adminPort, workingInterface);
}

int32 AutonomousControlService::serviceID() const
{
    return E1Consts::SERVICE_ID_ACS;
}

E1ProductIdentifier* AutonomousControlService::createProductIdentifier(int32 serviceID)
{
    return new SeraProductIdentifier(serviceID);
}
