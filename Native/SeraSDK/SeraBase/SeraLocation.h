//
// SeraLocation.h
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERABASE_LOCATION_H
#define _SERABASE_LOCATION_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1DataType.h>
#include <B1Base/B1Object.h>

#include <SeraBase/SeraPoint.h>

#include <vector>

namespace Sera {
    //  a place a Worker can be. Length(mm) is used by control, Points only by the screen (first point: start, last point: end).
    class SeraLocation : public B1Object {
    public:
        SeraLocation();
        SeraLocation(SeraLocation&& r) noexcept;
        virtual ~SeraLocation();
    protected:
        DataInt32 _locationID;
        DataInt32 _length;
        std::pair<const B1String, std::vector<int32> > _nextLocationIDs;
        std::pair<const B1String, std::vector<SeraPoint> > _points;
    protected:
        void archiveTo(B1Archive* archive) const final;
        void unarchiveFrom(const B1Archive& archive) final;
    public:
        int32 locationID() const { return _locationID.second; }
        int32 length() const { return _length.second; }
        const std::vector<int32>& nextLocationIDs() const { return _nextLocationIDs.second; }
        const std::vector<SeraPoint>& points() const { return _points.second; }

        void setLocationID(int32 value) { _locationID.second = value; }
        void setLength(int32 value) { _length.second = value; }
        void setNextLocationIDs(std::vector<int32>&& value) { _nextLocationIDs.second = std::move(value); }
        void addPoint(SeraPoint&& value) { _points.second.push_back(std::move(value)); }
    };
}   //  !Sera

#endif  // !_SERABASE_LOCATION_H
