//
// SeraResource.cpp
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraBase.h"
#include "SeraResource.h"

#include <B1Base/B1Archive.h>
#include <B1Base/B1Archive.hpp>

#include <E1Base/E1Consts.h>

using namespace Sera;

SeraResource::SeraResource()
    : B1Object()
    , _resourceID("ResourceID", Ella::E1Consts::ID_INVALID)
    , _capacity("Capacity", 0)
    , _parking("Parking", false)
    , _locationIDs("LocationIDs", std::vector<int32>())
    , _entries("Entries", std::vector<SeraResourceEntry>())
{
}

SeraResource::SeraResource(SeraResource&& r) noexcept
    : B1Object()
    , _resourceID("ResourceID", r._resourceID.second)
    , _capacity("Capacity", r._capacity.second)
    , _parking("Parking", r._parking.second)
    , _locationIDs("LocationIDs", std::move(r._locationIDs.second))
    , _entries("Entries", std::move(r._entries.second))
{
}

SeraResource::~SeraResource()
{
}

void SeraResource::archiveTo(B1Archive* archive) const
{
    writeDataToArchive(_resourceID, archive);
    writeDataToArchive(_capacity, archive);
    writeDataToArchive(_parking, archive);
    writeDataToArchive(_locationIDs, archive);
    writeObjectArrayToArchive(_entries, archive);
}

void SeraResource::unarchiveFrom(const B1Archive& archive)
{
    readDataFromArchive(archive, &_resourceID);
    readDataFromArchive(archive, &_capacity);
    readDataFromArchive(archive, &_parking);
    readDataFromArchive(archive, &_locationIDs);
    readObjectArrayFromArchive(archive, &_entries);
}
