//
// OnboardGatewayService.h
//
// Library: OGSIntegrated
// Package: OnboardGatewayService
// Module:  OGSIntegrated
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _OGSINTEGRATED_ONBOARD_GATEWAY_SERVICE_H
#define _OGSINTEGRATED_ONBOARD_GATEWAY_SERVICE_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Service/E1BaseServiceWrapper.h>

#include <BaseOnboardGatewayService.h>

namespace Sera {
    class OnboardGatewayService : public Ella::E1BaseServiceWrapper<BaseOnboardGatewayService, OnboardGatewayService> {
    public:
        OnboardGatewayService(const Ella::E1ConfFileReader& config);
    private:
        const int32 _adminPort;
        const B1String _serverAddress;
    protected:
        std::shared_ptr<BaseOnboardGatewayService> createMainService(std::shared_ptr<Ella::E1ProductIdentifier> productIdentifier) final;
        int32 serviceID() const final;
        Ella::E1ProductIdentifier* createProductIdentifier(int32 serviceID) final;
        bool requireRegisteredWorker() const final { return true; }
    };
}   //  !Sera

#endif  // !_OGSINTEGRATED_ONBOARD_GATEWAY_SERVICE_H
