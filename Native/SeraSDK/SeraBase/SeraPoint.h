//
// SeraPoint.h
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERABASE_POINT_H
#define _SERABASE_POINT_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1DataType.h>
#include <B1Base/B1Object.h>

namespace Sera {
    //  a point on the screen, mm.
    class SeraPoint : public B1Object {
    public:
        SeraPoint();
        SeraPoint(SeraPoint&& r) noexcept;
        virtual ~SeraPoint();
    protected:
        DataInt32 _x;
        DataInt32 _y;
    protected:
        void archiveTo(B1Archive* archive) const final;
        void unarchiveFrom(const B1Archive& archive) final;
    public:
        int32 x() const { return _x.second; }
        int32 y() const { return _y.second; }

        void setX(int32 value) { _x.second = value; }
        void setY(int32 value) { _y.second = value; }
    };
}   //  !Sera

#endif  // !_SERABASE_POINT_H
