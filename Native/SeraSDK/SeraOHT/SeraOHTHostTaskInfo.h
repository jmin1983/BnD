//
// SeraOHTHostTaskInfo.h
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERAOHT_OHT_HOST_TASK_INFO_H
#define _SERAOHT_OHT_HOST_TASK_INFO_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1DataType.h>

#include <E1Base/E1Consts.h>
#include <E1Base/E1RedisHashmapObject.h>

namespace Sera {
    //  the task log of FGS in the server AS: a transfer from the Host.
    class SeraOHTHostTaskInfo : public Ella::E1RedisHashmapObject {
    public:
        SeraOHTHostTaskInfo(int64 taskID = Ella::E1Consts::ID_INVALID);
        virtual ~SeraOHTHostTaskInfo();
    protected:
        DataInt64 _taskID;
        DataString _hostCommandID;
        DataInt32 _priority;
        DataString _carrierID;
        DataInt32 _sourcePortID;
        DataInt32 _destPortID;
        DataString _commandID;
        DataInt32 _siteWorkerID;        //  assigned OHT. E1Consts::ID_INVALID if none.
        DataInt32 _transferState;       //  B1AMHSSEM::TRANSFER_COMMAND_STATE.
        DataInt32 _resultCode;
        DataInt64 _receivedTime;
        DataInt32 _receivedMicrosecond;
    protected:
        void archiveTo(B1Archive* archive) const final;
        void unarchiveFrom(const B1Archive& archive) final;
        B1String redisKey() const final;
    public:
        int64 taskID() const { return _taskID.second; }
        const B1String& hostCommandID() const { return _hostCommandID.second; }
        int32 priority() const { return _priority.second; }
        const B1String& carrierID() const { return _carrierID.second; }
        int32 sourcePortID() const { return _sourcePortID.second; }
        int32 destPortID() const { return _destPortID.second; }
        const B1String& commandID() const { return _commandID.second; }
        int32 siteWorkerID() const { return _siteWorkerID.second; }
        int32 transferState() const { return _transferState.second; }
        int32 resultCode() const { return _resultCode.second; }
        int64 receivedTime() const { return _receivedTime.second; }
        int32 receivedMicrosecond() const { return _receivedMicrosecond.second; }

        void setHostCommandID(B1String&& value) { _hostCommandID.second = std::move(value); }
        void setPriority(int32 value) { _priority.second = value; }
        void setCarrierID(B1String&& value) { _carrierID.second = std::move(value); }
        void setSourcePortID(int32 value) { _sourcePortID.second = value; }
        void setDestPortID(int32 value) { _destPortID.second = value; }
        void setCommandID(B1String&& value) { _commandID.second = std::move(value); }
        void setSiteWorkerID(int32 value) { _siteWorkerID.second = value; }
        void setTransferState(int32 value) { _transferState.second = value; }
        void setResultCode(int32 value) { _resultCode.second = value; }
        void setReceivedTime(int64 value) { _receivedTime.second = value; }
        void setReceivedMicrosecond(int32 value) { _receivedMicrosecond.second = value; }

        static B1String redisKey(int64 taskID);
    };
}   //  !Sera

#endif  // !_SERAOHT_OHT_HOST_TASK_INFO_H
