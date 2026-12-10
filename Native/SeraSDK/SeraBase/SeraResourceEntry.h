//
// SeraResourceEntry.h
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERABASE_RESOURCE_ENTRY_H
#define _SERABASE_RESOURCE_ENTRY_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1DataType.h>
#include <B1Base/B1Object.h>

namespace Sera {
    class SeraResourceEntry : public B1Object {
    public:
        SeraResourceEntry();
        SeraResourceEntry(SeraResourceEntry&& r) noexcept;
        virtual ~SeraResourceEntry();
    protected:
        DataInt32 _requestLocationID;
        DataInt32 _stopLimitLocationID;
    protected:
        void archiveTo(B1Archive* archive) const final;
        void unarchiveFrom(const B1Archive& archive) final;
    public:
        int32 requestLocationID() const { return _requestLocationID.second; }
        int32 stopLimitLocationID() const { return _stopLimitLocationID.second; }

        void setRequestLocationID(int32 value) { _requestLocationID.second = value; }
        void setStopLimitLocationID(int32 value) { _stopLimitLocationID.second = value; }
    };
}   //  !Sera

#endif  // !_SERABASE_RESOURCE_ENTRY_H
