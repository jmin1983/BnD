//
// SeraOHTACSMsgTransferEventNtf.h
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERAOHT_OHT_ACS_MSG_TRANSFER_EVENT_NTF_H
#define _SERAOHT_OHT_ACS_MSG_TRANSFER_EVENT_NTF_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Message/E1BaseMessage.h>

namespace Sera {
    //  ACS -> W4 -> FGS, essential, in order with alarms and events. SiteWorkerID is filled by FGS.
    class SeraOHTACSMsgTransferEventNtf : public Ella::E1BaseMessageNtf {
    public:
        SeraOHTACSMsgTransferEventNtf();
        virtual ~SeraOHTACSMsgTransferEventNtf();
    public:
        enum STEP {
            STEP_NONE = 0,  //  no transfer.
            STEP_DEPARTED = 1,
            STEP_SOURCE_ARRIVED = 2,
            STEP_ACQUIRE_STARTED = 3,
            STEP_ACQUIRE_COMPLETED = 4,
            STEP_DEST_ARRIVED = 5,
            STEP_DEPOSIT_STARTED = 6,
            STEP_DEPOSIT_COMPLETED = 7,
            STEP_TRANSFER_COMPLETED = 8,
        };
        enum TRANSFER_RESULT {  //  Result of STEP_TRANSFER_COMPLETED.
            TRANSFER_RESULT_SUCCESS = 0,
            TRANSFER_RESULT_NO_PATH = 100,
            TRANSFER_RESULT_E84_TIMEOUT = 101,
            TRANSFER_RESULT_E84_SIGNAL_INVALID = 102,
            TRANSFER_RESULT_E84_NO_PORT = 103,
            TRANSFER_RESULT_INTERRUPTED = 104,  //  ACS restarted during the transfer.
        };
    protected:
        DataInt32 _siteWorkerID;
        DataInt64 _serialNumber;
        DataString _commandID;
        DataInt32 _step;
        DataInt32 _result;
        DataString _carrierID;
        DataInt32 _portID;
        DataInt32 _locationID;
        DataInt64 _time;
        DataInt32 _microsecond;
    protected:
        void archiveMessage(B1Archive* messageData) const final;
        void unarchiveMessage(const B1Archive& messageData) final;
    public:
        B1String toString() const final;
    public:
        int32 siteWorkerID() const { return _siteWorkerID.second; }
        int64 serialNumber() const { return _serialNumber.second; }
        const B1String& commandID() const { return _commandID.second; }
        int32 step() const { return _step.second; }
        int32 result() const { return _result.second; }
        const B1String& carrierID() const { return _carrierID.second; }
        int32 portID() const { return _portID.second; }
        int32 locationID() const { return _locationID.second; }
        int64 time() const { return _time.second; }
        int32 microsecond() const { return _microsecond.second; }

        void setSiteWorkerID(int32 value) { _siteWorkerID.second = value; }
        void setSerialNumber(int64 value) { _serialNumber.second = value; }
        void setCommandID(B1String&& value) { _commandID.second = std::move(value); }
        void setStep(int32 value) { _step.second = value; }
        void setResult(int32 value) { _result.second = value; }
        void setCarrierID(B1String&& value) { _carrierID.second = std::move(value); }
        void setPortID(int32 value) { _portID.second = value; }
        void setLocationID(int32 value) { _locationID.second = value; }
        void setTime(int64 value) { _time.second = value; }
        void setMicrosecond(int32 value) { _microsecond.second = value; }
    public:
        static const B1String& messageString()
        {
            static B1String s_messageString("SeraOHTACSMsgTransferEventNtf");
            return s_messageString;
        }
    };
}   //  !Sera

#endif  // !_SERAOHT_OHT_ACS_MSG_TRANSFER_EVENT_NTF_H
