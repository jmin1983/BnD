//
// SeraOHTFGSMsgTransferReq.cpp
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraOHT.h"
#include "SeraOHTFGSMsgTransferReq.h"

#include <B1Base/B1Archive.h>

#include <E1Base/E1Consts.h>

using namespace Sera;

SeraOHTFGSMsgTransferReq::SeraOHTFGSMsgTransferReq()
    : E1BaseMessageReq(messageString().copy())
    , _commandID("CommandID", "")
    , _carrierID("CarrierID", "")
    , _sourcePortID("SourcePortID", Ella::E1Consts::ID_INVALID)
    , _destPortID("DestPortID", Ella::E1Consts::ID_INVALID)
{
}

SeraOHTFGSMsgTransferReq::~SeraOHTFGSMsgTransferReq()
{
}

void SeraOHTFGSMsgTransferReq::archiveMessage(B1Archive* messageData) const
{
    writeDataToArchive(_commandID, messageData);
    writeDataToArchive(_carrierID, messageData);
    writeDataToArchive(_sourcePortID, messageData);
    writeDataToArchive(_destPortID, messageData);
}

void SeraOHTFGSMsgTransferReq::unarchiveMessage(const B1Archive& messageData)
{
    readDataFromArchive(messageData, &_commandID);
    readDataFromArchive(messageData, &_carrierID);
    readDataFromArchive(messageData, &_sourcePortID);
    readDataFromArchive(messageData, &_destPortID);
}

B1String SeraOHTFGSMsgTransferReq::toString() const
{
    B1String str = E1BaseMessageReq::toString();
    str.appendf(", command_id[%s]", commandID().cString());
    str.appendf(", carrier_id[%s]", carrierID().cString());
    str.appendf(", source_port_id[%d]", sourcePortID());
    str.appendf(", dest_port_id[%d]", destPortID());
    return str;
}
