//
// AutonomousControlService.h
//
// Library: ACSIntegrated
// Package: AutonomousControlService
// Module:  ACSIntegrated
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _ACSINTEGRATED_AUTONOMOUS_CONTROL_SERVICE_H
#define _ACSINTEGRATED_AUTONOMOUS_CONTROL_SERVICE_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Service/E1BaseServiceWrapper.h>

#include <BaseAutonomousControlService.h>

namespace Sera {
    class AutonomousControlService : public Ella::E1BaseServiceWrapper<BaseAutonomousControlService, AutonomousControlService> {
    public:
        AutonomousControlService(const Ella::E1ConfFileReader& config);
    private:
        const int32 _adminPort;
        const B1String _serverAddress;
    protected:
        std::shared_ptr<BaseAutonomousControlService> createMainService(std::shared_ptr<Ella::E1ProductIdentifier> productIdentifier) final;
        int32 serviceID() const final;
        Ella::E1ProductIdentifier* createProductIdentifier(int32 serviceID) final;
        bool requireRegisteredWorker() const final { return true; }
    };
}   //  !Sera

#endif  // !_ACSINTEGRATED_AUTONOMOUS_CONTROL_SERVICE_H
