//
// SeraProductIdentifier.h
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERABASE_PRODUCT_IDENTIFIER_H
#define _SERABASE_PRODUCT_IDENTIFIER_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Base/E1ProductIdentifier.h>

namespace Sera {
    class SeraProductIdentifier : public Ella::E1ProductIdentifier {
    public:
        SeraProductIdentifier(int32 serviceID);
        virtual ~SeraProductIdentifier();
    public:
        enum SERA_SITE {
            SERA_SITE_EMUL = SITE_RESERVED_BEGIN,
        };
        enum SERA_TYPE {
            SERA_TYPE_FIXED_WORKER = TYPE_RESERVED_BEGIN,
            SERA_TYPE_OHT = TYPE_RESERVED_BEGIN + 1,
        };
        enum SERA_CONTROLLER_TYPE {
            SERA_CONTROLLER_TYPE_EMUL = CONTROLLER_TYPE_RESERVED_BEGIN,
        };
    protected:
        bool implToProductSiteString(B1String* result) const override;
        bool implToProductTypeString(B1String* result) const override;
        bool implIsLeaderCandidateType(int32 type) const final;
        bool implIsPermitHolderType(int32 type) const final;
    };
}   //  !Sera

#endif  // !_SERABASE_PRODUCT_IDENTIFIER_H
