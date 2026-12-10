//
// SeraResourceEntry.cpp
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraBase.h"
#include "SeraResourceEntry.h"

#include <B1Base/B1Archive.h>

using namespace Sera;

SeraResourceEntry::SeraResourceEntry()
    : B1Object()
    , _requestLocationID("RequestLocationID", -1)
    , _stopLimitLocationID("StopLimitLocationID", -1)
{
}

SeraResourceEntry::SeraResourceEntry(SeraResourceEntry&& r) noexcept
    : B1Object()
    , _requestLocationID("RequestLocationID", r._requestLocationID.second)
    , _stopLimitLocationID("StopLimitLocationID", r._stopLimitLocationID.second)
{
}

SeraResourceEntry::~SeraResourceEntry()
{
}

void SeraResourceEntry::archiveTo(B1Archive* archive) const
{
    writeDataToArchive(_requestLocationID, archive);
    writeDataToArchive(_stopLimitLocationID, archive);
}

void SeraResourceEntry::unarchiveFrom(const B1Archive& archive)
{
    readDataFromArchive(archive, &_requestLocationID);
    readDataFromArchive(archive, &_stopLimitLocationID);
}
