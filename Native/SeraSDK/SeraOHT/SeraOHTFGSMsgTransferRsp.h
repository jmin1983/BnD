//
// SeraOHTFGSMsgTransferRsp.h
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERAOHT_OHT_FGS_MSG_TRANSFER_RSP_H
#define _SERAOHT_OHT_FGS_MSG_TRANSFER_RSP_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Message/E1BaseMessage.h>

namespace Sera {
    //  the same CommandID gets the previous result.
    class SeraOHTFGSMsgTransferRsp : public Ella::E1BaseMessageRsp {
    public:
        SeraOHTFGSMsgTransferRsp();
        virtual ~SeraOHTFGSMsgTransferRsp();
    public:
        enum TRANSFER_RESULT {
            RESULT_NOT_IN_SERVICE = RESULT_RESERVED_BEGIN + 0,
            RESULT_BUSY = RESULT_RESERVED_BEGIN + 1,
            RESULT_UNKNOWN_PORT = RESULT_RESERVED_BEGIN + 2,
            RESULT_CARRIER_ON_BOARD = RESULT_RESERVED_BEGIN + 3,
        };
    protected:
        DataString _commandID;
    protected:
        void archiveMessage(B1Archive* messageData) const final;
        void unarchiveMessage(const B1Archive& messageData) final;
    public:
        B1String toString() const final;
    public:
        const B1String& commandID() const { return _commandID.second; }

        void setCommandID(B1String&& value) { _commandID.second = std::move(value); }
    public:
        static const B1String& messageString()
        {
            static B1String s_messageString("SeraOHTFGSMsgTransferRsp");
            return s_messageString;
        }
    };
}   //  !Sera

#endif  // !_SERAOHT_OHT_FGS_MSG_TRANSFER_RSP_H
