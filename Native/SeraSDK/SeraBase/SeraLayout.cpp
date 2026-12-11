//
// SeraLayout.cpp
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraBase.h"
#include "SeraLayout.h"
#include "SeraLayoutMsg.h"

#include <B1Base/B1Archive.h>
#include <B1Base/B1Archive.hpp>
#include <B1Path/B1PathGraph.h>

#include <E1Base/E1Consts.h>

#include <algorithm>
#include <list>
#include <set>

using namespace Ella;
using namespace Sera;

SeraLayout::SeraLayout()
    : B1Object()
    , E1NotifiableObject()
    , E1RedisHashmapObject()
    , _version("Version", 0)
    , _locations("Locations", std::vector<SeraLocation>())
    , _resources("Resources", std::vector<SeraResource>())
    , _ports("Ports", std::vector<SeraPort>())
{
}

SeraLayout::~SeraLayout()
{
}

void SeraLayout::archiveTo(B1Archive* archive) const
{
    writeDataToArchive(_version, archive);
    writeObjectArrayToArchive(_locations, archive);
    writeObjectArrayToArchive(_resources, archive);
    writeObjectArrayToArchive(_ports, archive);
}

void SeraLayout::unarchiveFrom(const B1Archive& archive)
{
    readDataFromArchive(archive, &_version);
    readObjectArrayFromArchive(archive, &_locations);
    readObjectArrayFromArchive(archive, &_resources);
    readObjectArrayFromArchive(archive, &_ports);
}

B1String SeraLayout::redisKey() const
{
    return "System:SiteInfo:" + itemName();
}

auto SeraLayout::createMessageObject() const -> std::shared_ptr<E1MessageObject>
{
    return std::make_shared<SeraLayoutMsg>(this);
}

bool SeraLayout::validate(B1String* reason) const
{
    std::set<int32> locationIDs;
    for (const auto& location : locations()) {
        if (locationIDs.insert(location.locationID()).second != true) {
            reason->format("duplicated location_id[%d]", location.locationID());
            return false;
        }
    }
    for (const auto& location : locations()) {
        for (int32 nextLocationID : location.nextLocationIDs()) {
            if (locationIDs.find(nextLocationID) == locationIDs.end()) {
                reason->format("unknown next_location_id[%d] of location_id[%d]", nextLocationID, location.locationID());
                return false;
            }
        }
    }
    std::set<int32> resourceIDs;
    for (const auto& resource : resources()) {
        if (resourceIDs.insert(resource.resourceID()).second != true) {
            reason->format("duplicated resource_id[%d]", resource.resourceID());
            return false;
        }
        for (int32 locationID : resource.locationIDs()) {
            if (locationIDs.find(locationID) == locationIDs.end()) {
                reason->format("unknown location_id[%d] of resource_id[%d]", locationID, resource.resourceID());
                return false;
            }
        }
        for (const auto& entry : resource.entries()) {
            if (locationIDs.find(entry.requestLocationID()) == locationIDs.end() || locationIDs.find(entry.stopLimitLocationID()) == locationIDs.end()) {
                reason->format("unknown entry location of resource_id[%d]", resource.resourceID());
                return false;
            }
        }
    }
    std::set<int32> portIDs;
    for (const auto& port : ports()) {
        if (portIDs.insert(port.portID()).second != true) {
            reason->format("duplicated port_id[%d]", port.portID());
            return false;
        }
        if (locationIDs.find(port.locationID()) == locationIDs.end()) {
            reason->format("unknown location_id[%d] of port_id[%d]", port.locationID(), port.portID());
            return false;
        }
    }
    return true;
}

const SeraLocation* SeraLayout::findLocation(int32 locationID) const
{
    for (const auto& location : locations()) {
        if (location.locationID() == locationID) {
            return &location;
        }
    }
    return nullptr;
}

const SeraResource* SeraLayout::findResource(int32 resourceID) const
{
    for (const auto& resource : resources()) {
        if (resource.resourceID() == resourceID) {
            return &resource;
        }
    }
    return nullptr;
}

const SeraPort* SeraLayout::findPort(int32 portID) const
{
    for (const auto& port : ports()) {
        if (port.portID() == portID) {
            return &port;
        }
    }
    return nullptr;
}

const SeraPort* SeraLayout::findPortByName(const B1String& portName) const
{
    for (const auto& port : ports()) {
        if (port.portName() == portName) {
            return &port;
        }
    }
    return nullptr;
}

int32 SeraLayout::resourceCapacity(int32 resourceID) const
{
    const SeraResource* resource = findResource(resourceID);
    return resource ? resource->capacity() : static_cast<int32>(E1Consts::RESOURCE_CAPACITY_UNKNOWN);
}

std::vector<int32> SeraLayout::resourceIDsAt(int32 locationID) const
{
    std::vector<int32> result;
    for (const auto& resource : resources()) {
        const auto& locationIDs = resource.locationIDs();
        if (std::find(locationIDs.begin(), locationIDs.end(), locationID) != locationIDs.end()) {
            result.push_back(resource.resourceID());
        }
    }
    return result;
}

int32 SeraLayout::exitLocationID(const SeraResource& resource) const
{
    const auto& locationIDs = resource.locationIDs();
    for (int32 parkingLocationID : locationIDs) {
        const SeraLocation* location = findLocation(parkingLocationID);
        if (nullptr == location) {
            continue;
        }
        bool exit = true;
        for (int32 nextLocationID : location->nextLocationIDs()) {
            exit &= std::find(locationIDs.begin(), locationIDs.end(), nextLocationID) == locationIDs.end();
        }
        if (exit) {
            return parkingLocationID;
        }
    }
    return locationIDs.empty() ? static_cast<int32>(E1Consts::ID_INVALID) : locationIDs.back();
}

bool SeraLayout::waitingBehindParkingExit(int32 locationID) const
{
    for (int32 resourceID : resourceIDsAt(locationID)) {
        const SeraResource* resource = findResource(resourceID);
        if (resource && resource->isParking()) {
            return exitLocationID(*resource) != locationID;
        }
    }
    return false;
}

bool SeraLayout::shortestPath(int32 locationIDFrom, int32 locationIDTo, std::vector<int32>* path, int32* length) const
{
    if (nullptr == findLocation(locationIDFrom) || nullptr == findLocation(locationIDTo)) {
        return false;
    }
    if (locationIDFrom == locationIDTo) {
        path->assign(1, locationIDFrom);
        *length = 0;
        return true;
    }
    std::set<int32> closedLocationIDs;
    for (const auto& resource : resources()) {
        const auto& ids = resource.locationIDs();
        if (resource.isParking() && std::find(ids.begin(), ids.end(), locationIDFrom) == ids.end() && std::find(ids.begin(), ids.end(), locationIDTo) == ids.end()) {
            closedLocationIDs.insert(ids.begin(), ids.end());
        }
    }
    B1PathGraph graph;
    for (const auto& location : locations()) {
        graph.addItem(location.locationID());
    }
    for (const auto& location : locations()) {
        for (int32 nextLocationID : location.nextLocationIDs()) {
            if (closedLocationIDs.find(nextLocationID) != closedLocationIDs.end()) {
                continue;
            }
            const SeraLocation* next = findLocation(nextLocationID);
            graph.setEdge(location.locationID(), nextLocationID, next ? static_cast<uint32>(next->length()) : 0);
        }
    }
    std::list<int32> result;
    if (graph.getShortestPath(locationIDFrom, locationIDTo, &result) != true || result.empty()) {
        return false;
    }
    path->assign(result.begin(), result.end());
    *length = 0;
    for (size_t i = 1; i < path->size(); ++i) {
        *length += findLocation(path->at(i))->length();
    }
    return true;
}

const B1String& SeraLayout::itemName()
{
    static const B1String s_name("Layout");
    return s_name;
}
