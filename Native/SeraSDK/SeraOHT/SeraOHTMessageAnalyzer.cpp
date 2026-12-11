//
// SeraOHTMessageAnalyzer.cpp
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraOHT.h"
#include "SeraOHTMessageAnalyzer.h"
#include "SeraOHTMessageAnalyzerListener.h"
#include "SeraOHTACSMsgE84SignalNtf.h"
#include "SeraOHTACSMsgMoveNtf.h"
#include "SeraOHTACSMsgTransferEventNtf.h"
#include "SeraOHTEmulMsgVehicleStateNtf.h"
#include "SeraOHTFGSMsgTransferReq.h"
#include "SeraOHTFGSMsgTransferRsp.h"
#include "SeraOHTStateMsg.h"

#include <B1Base/B1Archive.h>

using namespace Ella;
using namespace Sera;

SeraOHTMessageAnalyzer::SeraOHTMessageAnalyzer(SeraOHTMessageAnalyzerListener* listener)
    : E1MessageAnalyzer()
    , _listener(listener)
{
}

SeraOHTMessageAnalyzer::~SeraOHTMessageAnalyzer()
{
}

int32 SeraOHTMessageAnalyzer::messageCount() const
{
    return MSG_COUNTS;
}

bool SeraOHTMessageAnalyzer::implInitialize()
{
    if (nullptr == _listener) {
        return false;
    }
#define INSERT_TABLE_VALUE(c) _messageTable.insert(std::make_pair(c::messageString().copy(), MAKE_MSG_ENUM(c)));
    INSERT_TABLE_VALUE(SeraOHTFGSMsgTransferReq);
    INSERT_TABLE_VALUE(SeraOHTFGSMsgTransferRsp);
    INSERT_TABLE_VALUE(SeraOHTACSMsgTransferEventNtf);
    INSERT_TABLE_VALUE(SeraOHTACSMsgMoveNtf);
    INSERT_TABLE_VALUE(SeraOHTACSMsgE84SignalNtf);
    INSERT_TABLE_VALUE(SeraOHTEmulMsgVehicleStateNtf);
    INSERT_TABLE_VALUE(SeraOHTStateMsg);
#undef INSERT_TABLE_VALUE
    return true;
}

auto SeraOHTMessageAnalyzer::implAnalyzeMessage(int32 message, const B1Archive& archive, int32 siteWorkerID, uint32 requestNumber) const -> MESSAGE_RESULT
{
#define NOTIFY_LISTENER(c)\
    case MAKE_MSG_ENUM(c): {\
        c m;\
        archive.toObject(&m);\
        return _listener->onMessage##c(m, siteWorkerID, requestNumber) ? MESSAGE_COMPLETE : MESSAGE_INCOMPLETE;\
    }
    switch (message) {
        NOTIFY_LISTENER(SeraOHTFGSMsgTransferReq);
        NOTIFY_LISTENER(SeraOHTFGSMsgTransferRsp);
        NOTIFY_LISTENER(SeraOHTACSMsgTransferEventNtf);
        NOTIFY_LISTENER(SeraOHTACSMsgMoveNtf);
        NOTIFY_LISTENER(SeraOHTACSMsgE84SignalNtf);
        NOTIFY_LISTENER(SeraOHTEmulMsgVehicleStateNtf);
        NOTIFY_LISTENER(SeraOHTStateMsg);
        default:
            break;
    }
#undef NOTIFY_LISTENER
    return MESSAGE_IGNORED;
}
