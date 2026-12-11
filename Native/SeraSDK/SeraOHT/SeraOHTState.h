//
// SeraOHTState.h
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERAOHT_OHT_STATE_H
#define _SERAOHT_OHT_STATE_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1DataType.h>

#include <E1Base/E1RedisHashmapObject.h>
#include <E1Message/E1NotifiableObject.h>

namespace Sera {
    //  state of the OHT: written by ACS to the local AS, reported to the server by W4.
    class SeraOHTState : public Ella::E1NotifiableObject
                       , public Ella::E1RedisHashmapObject {
    public:
        SeraOHTState();
        virtual ~SeraOHTState();
    public:
        enum ZONE_STATE {
            ZONE_STATE_UNKNOWN = -1,

            ZONE_STATE_IN_SERVICE = 0,
            ZONE_STATE_OUT_OF_SERVICE = 1,
            ZONE_STATE_OFFLINE = 2,
        };
    protected:
        DataInt32 _state;           //  ZONE_STATE.
        DataInt32 _locationID;
        DataString _commandID;
        DataInt32 _transferStep;    //  SeraOHTACSMsgTransferEventNtf::STEP. 0 if no transfer.
        DataString _carrierID;
    protected:
        void archiveTo(B1Archive* archive) const final;
        void unarchiveFrom(const B1Archive& archive) final;
        B1String redisKey() const final;
        std::shared_ptr<Ella::E1MessageObject> createMessageObject() const final;
    public:
        bool operator==(const SeraOHTState& r) const;
        bool operator!=(const SeraOHTState& r) const { return operator==(r) != true; }
    public:
        int32 state() const { return _state.second; }
        int32 locationID() const { return _locationID.second; }
        const B1String& commandID() const { return _commandID.second; }
        int32 transferStep() const { return _transferStep.second; }
        const B1String& carrierID() const { return _carrierID.second; }

        void setState(int32 value) { _state.second = value; }
        void setLocationID(int32 value) { _locationID.second = value; }
        void setCommandID(B1String&& value) { _commandID.second = std::move(value); }
        void setTransferStep(int32 value) { _transferStep.second = value; }
        void setCarrierID(B1String&& value) { _carrierID.second = std::move(value); }
    };
}   //  !Sera

#endif  // !_SERAOHT_OHT_STATE_H
