//
// SeraPoint.cpp
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraBase.h"
#include "SeraPoint.h"

#include <B1Base/B1Archive.h>

using namespace Sera;

SeraPoint::SeraPoint()
    : B1Object()
    , _x("X", 0)
    , _y("Y", 0)
{
}

SeraPoint::SeraPoint(SeraPoint&& r) noexcept
    : B1Object()
    , _x("X", r._x.second)
    , _y("Y", r._y.second)
{
}

SeraPoint::~SeraPoint()
{
}

void SeraPoint::archiveTo(B1Archive* archive) const
{
    writeDataToArchive(_x, archive);
    writeDataToArchive(_y, archive);
}

void SeraPoint::unarchiveFrom(const B1Archive& archive)
{
    readDataFromArchive(archive, &_x);
    readDataFromArchive(archive, &_y);
}
