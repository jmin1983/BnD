//
// AMHSFleetGatewayService.h
//
// Library: FGSAMHS
// Package: FleetGatewayService
// Module:  FGSAMHS
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _FGSAMHS_AMHS_FLEET_GATEWAY_SERVICE_H
#define _FGSAMHS_AMHS_FLEET_GATEWAY_SERVICE_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <BaseFleetGatewayService.h>

namespace Sera {
    class FGSAMHSServer;
    //  FGS with the Host by E153 (SEMI AMHS SEM).
    class AMHSFleetGatewayService : public BaseFleetGatewayService {
    public:
        AMHSFleetGatewayService(std::shared_ptr<Ella::E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName,
                                int32 adminPort, int32 hostPort);
        virtual ~AMHSFleetGatewayService();
    private:
        const int32 _hostPort;
        std::shared_ptr<FGSAMHSServer> _amhsServer;
    protected:
        virtual std::shared_ptr<FGSAMHSServer> implCreateAMHSServer() = 0;
    protected:
        bool implStart() override;
        void implStop() override;
    protected:
        FGSAMHSServer* amhsServer() const;
    };
}   //  !Sera

#endif  // !_FGSAMHS_AMHS_FLEET_GATEWAY_SERVICE_H
