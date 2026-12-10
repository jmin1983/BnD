//
// SeraOHTFGSMsgTransferReq.h
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERAOHT_OHT_FGS_MSG_TRANSFER_REQ_H
#define _SERAOHT_OHT_FGS_MSG_TRANSFER_REQ_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Message/E1BaseMessage.h>

namespace Sera {
    //  FGS -> W4 -> OGS -> ACS. not essential: fails at once if disconnected.
    class SeraOHTFGSMsgTransferReq : public Ella::E1BaseMessageReq {
    public:
        SeraOHTFGSMsgTransferReq();
        virtual ~SeraOHTFGSMsgTransferReq();
    protected:
        DataString _commandID;  //  32 hex digits.
        DataString _carrierID;  //  ASCII.
        DataInt32 _sourcePortID;
        DataInt32 _destPortID;
    protected:
        void archiveMessage(B1Archive* messageData) const final;
        void unarchiveMessage(const B1Archive& messageData) final;
    public:
        B1String toString() const final;
    public:
        const B1String& commandID() const { return _commandID.second; }
        const B1String& carrierID() const { return _carrierID.second; }
        int32 sourcePortID() const { return _sourcePortID.second; }
        int32 destPortID() const { return _destPortID.second; }

        void setCommandID(B1String&& value) { _commandID.second = std::move(value); }
        void setCarrierID(B1String&& value) { _carrierID.second = std::move(value); }
        void setSourcePortID(int32 value) { _sourcePortID.second = value; }
        void setDestPortID(int32 value) { _destPortID.second = value; }
    public:
        static const B1String& messageString()
        {
            static B1String s_messageString("SeraOHTFGSMsgTransferReq");
            return s_messageString;
        }
    };
}   //  !Sera

#endif  // !_SERAOHT_OHT_FGS_MSG_TRANSFER_REQ_H
