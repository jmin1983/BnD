//
// SeraOHTMessageAnalyzer.h
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERAOHT_OHT_MESSAGE_ANALYZER_H
#define _SERAOHT_OHT_MESSAGE_ANALYZER_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Message/E1MessageAnalyzer.h>

namespace Sera {
    class SeraOHTMessageAnalyzerListener;
    //  When adding a new message: SeraOHTMessageAnalyzerListener, enum MSG, implInitialize(), implAnalyzeMessage().
    class SeraOHTMessageAnalyzer : public Ella::E1MessageAnalyzer {
    public:
        SeraOHTMessageAnalyzer(SeraOHTMessageAnalyzerListener* listener);
        virtual ~SeraOHTMessageAnalyzer();
    protected:
#define MAKE_MSG_ENUM(c) MSG_##c
        enum MSG {
            MSG_UNKNOWN = -1,
            MAKE_MSG_ENUM(SeraOHTFGSMsgTransferReq),
            MAKE_MSG_ENUM(SeraOHTFGSMsgTransferRsp),
            MAKE_MSG_ENUM(SeraOHTACSMsgTransferEventNtf),
            MAKE_MSG_ENUM(SeraOHTACSMsgMoveNtf),
            MAKE_MSG_ENUM(SeraOHTACSMsgE84SignalNtf),
            MAKE_MSG_ENUM(SeraOHTEmulMsgVehicleStateNtf),
            MAKE_MSG_ENUM(SeraOHTStateMsg),
            MSG_COUNTS,
        };
    protected:
        SeraOHTMessageAnalyzerListener* _listener;
    protected:
        int32 messageCount() const final;
        bool implInitialize() final;
        MESSAGE_RESULT implAnalyzeMessage(int32 message, const B1Archive& archive, int32 siteWorkerID, uint32 requestNumber) const final;
    };
}   //  !Sera

#endif  // !_SERAOHT_OHT_MESSAGE_ANALYZER_H
