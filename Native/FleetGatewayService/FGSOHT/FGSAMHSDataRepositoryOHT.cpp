//
// FGSAMHSDataRepositoryOHT.cpp
//
// Library: FGSOHT
// Package: FleetGatewayService
// Module:  FGSOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "FGSOHT.h"
#include "FGSAMHSDataRepositoryOHT.h"
#include "OHTFleetGatewayService.h"

using namespace Sera;

FGSAMHSDataRepositoryOHT::FGSAMHSDataRepositoryOHT(const OHTFleetGatewayService* owner)
    : OHTAMHSDataRepositoryStandard()
    , _owner(owner)
{
}

bool FGSAMHSDataRepositoryOHT::findTransferInfo(int64 taskID, OHTAMHSTransferInfo* info) const
{
    return _owner->findTransferInfo(taskID, info);
}
