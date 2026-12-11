//
// SeraOHTTaskRecovery.h
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERAOHT_OHT_TASK_RECOVERY_H
#define _SERAOHT_OHT_TASK_RECOVERY_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1DataType.h>

#include <E1Base/E1RedisHashmapObject.h>

namespace Sera {
    //  Task Recovery in the AS of the OHT: the transfer ACS is doing or did last. one per OHT.
    class SeraOHTTaskRecovery : public Ella::E1RedisHashmapObject {
    public:
        SeraOHTTaskRecovery();
        virtual ~SeraOHTTaskRecovery();
    protected:
        DataString _commandID;
        DataString _carrierID;
        DataInt32 _sourcePortID;
        DataInt32 _destPortID;
        DataInt32 _step;                //  SeraOHTACSMsgTransferEventNtf::STEP.
        DataBool _carrierOnBoard;
        DataInt32 _result;              //  SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT of the completed transfer.
    protected:
        void archiveTo(B1Archive* archive) const final;
        void unarchiveFrom(const B1Archive& archive) final;
        B1String redisKey() const final;
    public:
        const B1String& commandID() const { return _commandID.second; }
        const B1String& carrierID() const { return _carrierID.second; }
        int32 sourcePortID() const { return _sourcePortID.second; }
        int32 destPortID() const { return _destPortID.second; }
        int32 step() const { return _step.second; }
        bool isCarrierOnBoard() const { return _carrierOnBoard.second; }
        int32 result() const { return _result.second; }

        void setCommandID(B1String&& value) { _commandID.second = std::move(value); }
        void setCarrierID(B1String&& value) { _carrierID.second = std::move(value); }
        void setSourcePortID(int32 value) { _sourcePortID.second = value; }
        void setDestPortID(int32 value) { _destPortID.second = value; }
        void setStep(int32 value) { _step.second = value; }
        void setCarrierOnBoard(bool value) { _carrierOnBoard.second = value; }
        void setResult(int32 value) { _result.second = value; }

        static B1String redisKeyName();
    };
}   //  !Sera

#endif  // !_SERAOHT_OHT_TASK_RECOVERY_H
