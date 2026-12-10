//
// BaseOnboardArbitrationService.h
//
// Library: OASBase
// Package: OnboardArbitrationService
// Module:  OASBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _OASBASE_BASE_ONBOARD_ARBITRATION_SERVICE_H
#define _OASBASE_BASE_ONBOARD_ARBITRATION_SERVICE_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1Lock.h>

#include <E1ServiceArbitration/E1OASService.h>

namespace Sera {
    class SeraLayout;
    //  keeps the layout copy (W3 item "Layout"): the leader answers resource capacities from it, ACS reads it from the AS.
    class BaseOnboardArbitrationService : public Ella::E1OASService {
    public:
        BaseOnboardArbitrationService(std::shared_ptr<Ella::E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName, B1String&& serverAddress, int32 adminPort);
        virtual ~BaseOnboardArbitrationService();
    private:
        const int32 _adminPort;
        mutable B1Lock _layoutLock;
        std::shared_ptr<SeraLayout> _layout;
    protected:
        B1RedisDirectClient* initializeRedisClient(B1RedisDirectClientMessageListener* messageListener) override;
        int32 implResourceCapacity(int32 resourceID) const override;
        std::map<B1String, int32> implSiteInfoItemVersions() const override;
        void implOnRecvSiteInfoItem(const B1String& message) override;
        bool implStart() override;
    };
}   //  !Sera

#endif  // !_OASBASE_BASE_ONBOARD_ARBITRATION_SERVICE_H
