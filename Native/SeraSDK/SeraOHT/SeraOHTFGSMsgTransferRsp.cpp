//
// SeraOHTFGSMsgTransferRsp.cpp
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraOHT.h"
#include "SeraOHTFGSMsgTransferRsp.h"

#include <B1Base/B1Archive.h>

using namespace Sera;

SeraOHTFGSMsgTransferRsp::SeraOHTFGSMsgTransferRsp()
    : E1BaseMessageRsp(messageString().copy())
    , _commandID("CommandID", "")
{
}

SeraOHTFGSMsgTransferRsp::~SeraOHTFGSMsgTransferRsp()
{
}

void SeraOHTFGSMsgTransferRsp::archiveMessage(B1Archive* messageData) const
{
    writeDataToArchive(_commandID, messageData);
}

void SeraOHTFGSMsgTransferRsp::unarchiveMessage(const B1Archive& messageData)
{
    readDataFromArchive(messageData, &_commandID);
}

B1String SeraOHTFGSMsgTransferRsp::toString() const
{
    B1String str = E1BaseMessageRsp::toString();
    str.appendf(", command_id[%s]", commandID().cString());
    return str;
}
