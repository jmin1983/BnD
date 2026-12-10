//
// FleetArbitrationService.h
//
// Library: FASIntegrated
// Package: FleetArbitrationService
// Module:  FASIntegrated
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _FASINTEGRATED_FLEET_ARBITRATION_SERVICE_H
#define _FASINTEGRATED_FLEET_ARBITRATION_SERVICE_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Service/E1BaseServiceWrapper.h>

#include <BaseFleetArbitrationService.h>

namespace Sera {
    class FleetArbitrationService : public Ella::E1BaseServiceWrapper<BaseFleetArbitrationService, FleetArbitrationService> {
    public:
        FleetArbitrationService(const Ella::E1ConfFileReader& config);
    private:
        const int32 _adminPort;
    protected:
        std::shared_ptr<BaseFleetArbitrationService> createMainService(std::shared_ptr<Ella::E1ProductIdentifier> productIdentifier) final;
        int32 serviceID() const final;
        Ella::E1ProductIdentifier* createProductIdentifier(int32 serviceID) final;
        bool requireRegisteredWorker() const final { return true; }
    };
}   //  !Sera

#endif  // !_FASINTEGRATED_FLEET_ARBITRATION_SERVICE_H
