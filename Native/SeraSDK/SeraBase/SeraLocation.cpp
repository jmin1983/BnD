//
// SeraLocation.cpp
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraBase.h"
#include "SeraLocation.h"

#include <B1Base/B1Archive.h>
#include <B1Base/B1Archive.hpp>

#include <E1Base/E1Consts.h>

using namespace Sera;

SeraLocation::SeraLocation()
    : B1Object()
    , _locationID("LocationID", Ella::E1Consts::ID_INVALID)
    , _length("Length", 0)
    , _nextLocationIDs("NextLocationIDs", std::vector<int32>())
    , _points("Points", std::vector<SeraPoint>())
{
}

SeraLocation::SeraLocation(SeraLocation&& r) noexcept
    : B1Object()
    , _locationID("LocationID", r._locationID.second)
    , _length("Length", r._length.second)
    , _nextLocationIDs("NextLocationIDs", std::move(r._nextLocationIDs.second))
    , _points("Points", std::move(r._points.second))
{
}

SeraLocation::~SeraLocation()
{
}

void SeraLocation::archiveTo(B1Archive* archive) const
{
    writeDataToArchive(_locationID, archive);
    writeDataToArchive(_length, archive);
    writeDataToArchive(_nextLocationIDs, archive);
    writeObjectArrayToArchive(_points, archive);
}

void SeraLocation::unarchiveFrom(const B1Archive& archive)
{
    readDataFromArchive(archive, &_locationID);
    readDataFromArchive(archive, &_length);
    readDataFromArchive(archive, &_nextLocationIDs);
    readObjectArrayFromArchive(archive, &_points);
}
