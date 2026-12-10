//
// BaseOnboardGatewayService.h
//
// Library: OGSBase
// Package: OnboardGatewayService
// Module:  OGSBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _OGSBASE_BASE_ONBOARD_GATEWAY_SERVICE_H
#define _OGSBASE_BASE_ONBOARD_GATEWAY_SERVICE_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1ServiceGateway/E1OGSService.h>

namespace Sera {
    class BaseOnboardGatewayService : public Ella::E1OGSService {
    public:
        BaseOnboardGatewayService(std::shared_ptr<Ella::E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName,
                                  B1String&& serverAddress, int32 adminPort);
        virtual ~BaseOnboardGatewayService();
    private:
        const int32 _adminPort;
    protected:
        B1RedisDirectClient* initializeRedisClient(B1RedisDirectClientMessageListener* messageListener) override;
    };
}   //  !Sera

#endif  // !_OGSBASE_BASE_ONBOARD_GATEWAY_SERVICE_H
