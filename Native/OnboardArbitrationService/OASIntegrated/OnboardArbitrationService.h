//
// OnboardArbitrationService.h
//
// Library: OASIntegrated
// Package: OnboardArbitrationService
// Module:  OASIntegrated
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _OASINTEGRATED_ONBOARD_ARBITRATION_SERVICE_H
#define _OASINTEGRATED_ONBOARD_ARBITRATION_SERVICE_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Service/E1BaseServiceWrapper.h>

#include <BaseOnboardArbitrationService.h>

namespace Sera {
    class OnboardArbitrationService : public Ella::E1BaseServiceWrapper<BaseOnboardArbitrationService, OnboardArbitrationService> {
    public:
        OnboardArbitrationService(const Ella::E1ConfFileReader& config);
    private:
        const int32 _adminPort;
        const B1String _serverAddress;
    protected:
        std::shared_ptr<BaseOnboardArbitrationService> createMainService(std::shared_ptr<Ella::E1ProductIdentifier> productIdentifier) final;
        int32 serviceID() const final;
        Ella::E1ProductIdentifier* createProductIdentifier(int32 serviceID) final;
        bool requireRegisteredWorker() const final { return true; }
    };
}   //  !Sera

#endif  // !_OASINTEGRATED_ONBOARD_ARBITRATION_SERVICE_H
