//
// SeraProductIdentifier.cpp
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraBase.h"
#include "SeraProductIdentifier.h"

using namespace Ella;
using namespace Sera;

SeraProductIdentifier::SeraProductIdentifier(int32 serviceID)
    : E1ProductIdentifier(serviceID)
{
}

SeraProductIdentifier::~SeraProductIdentifier()
{
}

bool SeraProductIdentifier::implToProductSiteString(B1String* result) const
{
    switch (_site) {
        case SERA_SITE_EMUL:
            result->from("Emulator");
            return true;
        default:
            break;
    }
    return false;
}

bool SeraProductIdentifier::implToProductTypeString(B1String* result) const
{
    switch (_type) {
        case SERA_TYPE_FIXED_WORKER:
            result->from("Fixed Worker");
            return true;
        case SERA_TYPE_OHT:
            result->from("OHT");
            return true;
        default:
            break;
    }
    return false;
}

bool SeraProductIdentifier::implIsLeaderCandidateType(int32 type) const
{
    return SERA_TYPE_FIXED_WORKER == type;
}

bool SeraProductIdentifier::implIsPermitHolderType(int32 type) const
{
    return SERA_TYPE_OHT == type;
}
