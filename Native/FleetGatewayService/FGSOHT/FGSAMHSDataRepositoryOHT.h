//
// FGSAMHSDataRepositoryOHT.h
//
// Library: FGSOHT
// Package: FleetGatewayService
// Module:  FGSOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _FGSOHT_FGS_AMHS_DATA_REPOSITORY_OHT_H
#define _FGSOHT_FGS_AMHS_DATA_REPOSITORY_OHT_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <GEMDataOHTStandard/OHTAMHSDataRepositoryStandard.h>

namespace Sera {
    class OHTFleetGatewayService;
    class FGSAMHSDataRepositoryOHT : public OHTAMHSDataRepositoryStandard {
    public:
        FGSAMHSDataRepositoryOHT(const OHTFleetGatewayService* owner);
    private:
        const OHTFleetGatewayService* _owner;
    public:
        bool findTransferInfo(int64 taskID, OHTAMHSTransferInfo* info) const final;
    };
}   //  !Sera

#endif  // !_FGSOHT_FGS_AMHS_DATA_REPOSITORY_OHT_H
