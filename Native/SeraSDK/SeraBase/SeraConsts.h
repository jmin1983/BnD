//
// SeraConsts.h
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERABASE_CONSTS_H
#define _SERABASE_CONSTS_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

namespace Sera {
    namespace SeraConsts {
        enum PORT {
            PORT_HOST = 5000,                   //  HSMS port of FGS for the Host.
            PORT_EQUIPMENT_EMULATOR = 41101,    //  EquipmentEmulator for ACS EMUL.
        };
    }
}   //  !Sera

#endif  // !_SERABASE_CONSTS_H
