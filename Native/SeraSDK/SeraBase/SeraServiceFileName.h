//
// SeraServiceFileName.h
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERABASE_SERVICE_FILE_NAME_H
#define _SERABASE_SERVICE_FILE_NAME_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1String.h>

namespace Sera {
    namespace SeraServiceFileName {
#if defined(_WIN32)
#define SERA_SERVICE_FILE_NAME(name) (name ".exe")
#else
#define SERA_SERVICE_FILE_NAME(name) (name)
#endif
        const static BnD::B1String _serviceFileNameACS SERA_SERVICE_FILE_NAME("AutonomousControlService");
        const static BnD::B1String _serviceFileNameFAS SERA_SERVICE_FILE_NAME("FleetArbitrationService");
        const static BnD::B1String _serviceFileNameFGS SERA_SERVICE_FILE_NAME("FleetGatewayService");
        const static BnD::B1String _serviceFileNameOAS SERA_SERVICE_FILE_NAME("OnboardArbitrationService");
        const static BnD::B1String _serviceFileNameOGS SERA_SERVICE_FILE_NAME("OnboardGatewayService");
        const static BnD::B1String _serviceFileNameHostEmulator SERA_SERVICE_FILE_NAME("HostEmulator");
#undef SERA_SERVICE_FILE_NAME
    }
}   //  !Sera

#endif  // !_SERABASE_SERVICE_FILE_NAME_H
