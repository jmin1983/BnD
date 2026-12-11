//
// SeraOHTMessageAnalyzerListener.h
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERAOHT_OHT_MESSAGE_ANALYZER_LISTENER_H
#define _SERAOHT_OHT_MESSAGE_ANALYZER_LISTENER_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

namespace Sera {
    class SeraOHTMessageAnalyzerListener {
    public:
        //  return true if message processing is complete.
        //  siteWorkerID: SiteWorkerID of the Worker on the other end of the E-base connection. requestNumber: 0 if not a Req.
#define DEFINE_MESSAGE_LISTENER_FUNC(c) virtual bool onMessage##c(const class c& data, int32 siteWorkerID, uint32 requestNumber)
#define DEFINE_MESSAGE_ANALYZER_LISTENER_FUNC(post_fix) \
    DEFINE_MESSAGE_LISTENER_FUNC(SeraOHTFGSMsgTransferReq) post_fix\
    DEFINE_MESSAGE_LISTENER_FUNC(SeraOHTFGSMsgTransferRsp) post_fix\
    DEFINE_MESSAGE_LISTENER_FUNC(SeraOHTACSMsgTransferEventNtf) post_fix\
    DEFINE_MESSAGE_LISTENER_FUNC(SeraOHTACSMsgMoveNtf) post_fix\
    DEFINE_MESSAGE_LISTENER_FUNC(SeraOHTACSMsgE84SignalNtf) post_fix\
    DEFINE_MESSAGE_LISTENER_FUNC(SeraOHTEmulMsgVehicleStateNtf) post_fix\
    DEFINE_MESSAGE_LISTENER_FUNC(SeraOHTStateMsg) post_fix\

    DEFINE_MESSAGE_ANALYZER_LISTENER_FUNC({ return true; });
#undef DEFINE_MESSAGE_ANALYZER_LISTENER_FUNC
    };
}   //  !Sera

#endif  // !_SERAOHT_OHT_MESSAGE_ANALYZER_LISTENER_H
