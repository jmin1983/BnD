//
// SeraResource.h
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERABASE_RESOURCE_H
#define _SERABASE_RESOURCE_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1DataType.h>
#include <B1Base/B1Object.h>

#include <SeraBase/SeraResourceEntry.h>

#include <vector>

namespace Sera {
    //  Capacity: 0 no limit, 1 critical section, N area. Parking: waiting place of a Worker without a task.
    class SeraResource : public B1Object {
    public:
        SeraResource();
        SeraResource(SeraResource&& r) noexcept;
        virtual ~SeraResource();
    protected:
        DataInt32 _resourceID;
        DataInt32 _capacity;
        DataBool _parking;
        std::pair<const B1String, std::vector<int32> > _locationIDs;
        std::pair<const B1String, std::vector<SeraResourceEntry> > _entries;
    protected:
        void archiveTo(B1Archive* archive) const final;
        void unarchiveFrom(const B1Archive& archive) final;
    public:
        int32 resourceID() const { return _resourceID.second; }
        int32 capacity() const { return _capacity.second; }
        bool isParking() const { return _parking.second; }
        const std::vector<int32>& locationIDs() const { return _locationIDs.second; }
        const std::vector<SeraResourceEntry>& entries() const { return _entries.second; }

        void setResourceID(int32 value) { _resourceID.second = value; }
        void setCapacity(int32 value) { _capacity.second = value; }
        void setParking(bool value) { _parking.second = value; }
        void setLocationIDs(std::vector<int32>&& value) { _locationIDs.second = std::move(value); }
        void addEntry(SeraResourceEntry&& value) { _entries.second.push_back(std::move(value)); }
    };
}   //  !Sera

#endif  // !_SERABASE_RESOURCE_H
