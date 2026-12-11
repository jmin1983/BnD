//
// SeraOHTACSMsgMoveNtf.cpp
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraOHT.h"
#include "SeraOHTACSMsgMoveNtf.h"

#include <B1Base/B1Archive.h>

#include <E1Base/E1Consts.h>

using namespace Sera;

SeraOHTACSMsgMoveNtf::SeraOHTACSMsgMoveNtf()
    : E1BaseMessageNtf(messageString().copy())
    , _nextLocationID("NextLocationID", Ella::E1Consts::ID_INVALID)
{
}

SeraOHTACSMsgMoveNtf::~SeraOHTACSMsgMoveNtf()
{
}

void SeraOHTACSMsgMoveNtf::archiveMessage(B1Archive* messageData) const
{
    writeDataToArchive(_nextLocationID, messageData);
}

void SeraOHTACSMsgMoveNtf::unarchiveMessage(const B1Archive& messageData)
{
    readDataFromArchive(messageData, &_nextLocationID);
}

B1String SeraOHTACSMsgMoveNtf::toString() const
{
    B1String str = E1BaseMessageNtf::toString();
    str.appendf(", next_location_id[%d]", nextLocationID());
    return str;
}
