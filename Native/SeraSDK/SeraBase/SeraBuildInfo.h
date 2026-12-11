//
// SeraBuildInfo.h
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERABASE_BUILD_INFO_H
#define _SERABASE_BUILD_INFO_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1String.h>

namespace Sera {
    const static BnD::B1String g_buildDate("20261210");
    enum VERSION_ACS {
        VERSION_ACS_1_0_0_0 = 1000,

        VERSION_ACS_LATEST = VERSION_ACS_1_0_0_0,
    };
    enum VERSION_FAS {
        VERSION_FAS_1_0_0_0 = 1000,

        VERSION_FAS_LATEST = VERSION_FAS_1_0_0_0,
    };
    enum VERSION_FGS {
        VERSION_FGS_1_0_0_0 = 1000,

        VERSION_FGS_LATEST = VERSION_FGS_1_0_0_0,
    };
    enum VERSION_OAS {
        VERSION_OAS_1_0_0_0 = 1000,

        VERSION_OAS_LATEST = VERSION_OAS_1_0_0_0,
    };
    enum VERSION_OGS {
        VERSION_OGS_1_0_0_0 = 1000,

        VERSION_OGS_LATEST = VERSION_OGS_1_0_0_0,
    };
}   //  !Sera

#endif  // !_SERABASE_BUILD_INFO_H
