//
// FleetGatewayService.h
//
// Library: FGSIntegrated
// Package: FleetGatewayService
// Module:  FGSIntegrated
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _FGSINTEGRATED_FLEET_GATEWAY_SERVICE_H
#define _FGSINTEGRATED_FLEET_GATEWAY_SERVICE_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Service/E1BaseServiceWrapper.h>

#include <BaseFleetGatewayService.h>

namespace Sera {
    class FleetGatewayService : public Ella::E1BaseServiceWrapper<BaseFleetGatewayService, FleetGatewayService> {
    public:
        FleetGatewayService(const Ella::E1ConfFileReader& config);
    private:
        const int32 _adminPort;
    protected:
        std::shared_ptr<BaseFleetGatewayService> createMainService(std::shared_ptr<Ella::E1ProductIdentifier> productIdentifier) final;
        int32 serviceID() const final;
        Ella::E1ProductIdentifier* createProductIdentifier(int32 serviceID) final;
        bool requireRegisteredWorker() const final { return true; }
    };
}   //  !Sera

#endif  // !_FGSINTEGRATED_FLEET_GATEWAY_SERVICE_H
