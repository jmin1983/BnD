//
// BaseFleetArbitrationService.h
//
// Library: FASBase
// Package: FleetArbitrationService
// Module:  FASBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _FASBASE_BASE_FLEET_ARBITRATION_SERVICE_H
#define _FASBASE_BASE_FLEET_ARBITRATION_SERVICE_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1Lock.h>

#include <E1ServiceArbitration/E1FASService.h>

namespace Sera {
    class SeraLayout;
    class BaseFleetArbitrationService : public Ella::E1FASService {
    public:
        BaseFleetArbitrationService(std::shared_ptr<Ella::E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName, int32 adminPort);
        virtual ~BaseFleetArbitrationService();
    private:
        const int32 _adminPort;
        mutable B1Lock _layoutLock;
        mutable std::shared_ptr<SeraLayout> _layout;
    protected:
        B1RedisDirectClient* initializeRedisClient(B1RedisDirectClientMessageListener* messageListener) override;
        std::shared_ptr<const Ella::E1NotifiableObject> implSiteInfoItem(const B1String& name, int32* version) const override;
    };
}   //  !Sera

#endif  // !_FASBASE_BASE_FLEET_ARBITRATION_SERVICE_H
