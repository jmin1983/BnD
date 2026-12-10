//
// BaseFleetGatewayService.h
//
// Library: FGSBase
// Package: FleetGatewayService
// Module:  FGSBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _FGSBASE_BASE_FLEET_GATEWAY_SERVICE_H
#define _FGSBASE_BASE_FLEET_GATEWAY_SERVICE_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1ServiceGateway/E1FGSService.h>

#include <memory>

namespace Sera {
    class SeraLayout;
    class BaseFleetGatewayService : public Ella::E1FGSService {
    public:
        BaseFleetGatewayService(std::shared_ptr<Ella::E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName,
                                int32 adminPort);
        virtual ~BaseFleetGatewayService();
    private:
        const int32 _adminPort;
        std::shared_ptr<const SeraLayout> _layout;
    protected:
        B1RedisDirectClient* initializeRedisClient(B1RedisDirectClientMessageListener* messageListener) override;
        bool implStart() override;
    protected:
        const SeraLayout* layout() const;
    };
}   //  !Sera

#endif  // !_FGSBASE_BASE_FLEET_GATEWAY_SERVICE_H
