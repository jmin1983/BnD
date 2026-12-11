//
// SeraLayout.h
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERABASE_LAYOUT_H
#define _SERABASE_LAYOUT_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1DataType.h>

#include <E1Base/E1RedisHashmapObject.h>
#include <E1Message/E1NotifiableObject.h>

#include <SeraBase/SeraLocation.h>
#include <SeraBase/SeraPort.h>
#include <SeraBase/SeraResource.h>

#include <vector>

namespace Sera {
    //  W3 site info item "Layout". the server is the source, a Worker keeps a copy.
    class SeraLayout : public Ella::E1NotifiableObject
                     , public Ella::E1RedisHashmapObject {
    public:
        SeraLayout();
        virtual ~SeraLayout();
    protected:
        DataInt32 _version;
        std::pair<const B1String, std::vector<SeraLocation> > _locations;
        std::pair<const B1String, std::vector<SeraResource> > _resources;
        std::pair<const B1String, std::vector<SeraPort> > _ports;
    protected:
        void archiveTo(B1Archive* archive) const final;
        void unarchiveFrom(const B1Archive& archive) final;
        B1String redisKey() const final;
        std::shared_ptr<Ella::E1MessageObject> createMessageObject() const final;
    public:
        int32 version() const { return _version.second; }
        const std::vector<SeraLocation>& locations() const { return _locations.second; }
        const std::vector<SeraResource>& resources() const { return _resources.second; }
        const std::vector<SeraPort>& ports() const { return _ports.second; }

        void setVersion(int32 value) { _version.second = value; }
        void addLocation(SeraLocation&& value) { _locations.second.push_back(std::move(value)); }
        void addResource(SeraResource&& value) { _resources.second.push_back(std::move(value)); }
        void addPort(SeraPort&& value) { _ports.second.push_back(std::move(value)); }
    public:
        bool validate(B1String* reason) const;  //  ID duplication, Location connection, Locations of resources and ports.
        const SeraLocation* findLocation(int32 locationID) const;
        const SeraResource* findResource(int32 resourceID) const;
        const SeraPort* findPort(int32 portID) const;
        const SeraPort* findPortByName(const B1String& portName) const;
        int32 resourceCapacity(int32 resourceID) const;    //  -1 if the resource is unknown.
        std::vector<int32> resourceIDsAt(int32 locationID) const;
        int32 exitLocationID(const SeraResource& resource) const;  //  the Location of the resource whose next Locations are all outside it. -1 if none.
        bool waitingBehindParkingExit(int32 locationID) const;      //  in a Parking resource but not at its exit.
        //  a Parking resource is not passed through unless from or to is in it.
        bool shortestPath(int32 locationIDFrom, int32 locationIDTo, std::vector<int32>* path, int32* length) const;  //  path: from ... to. length: mm after from.
    public:
        static const B1String& itemName();
    };
}   //  !Sera

#endif  // !_SERABASE_LAYOUT_H
