//
// SeraOHTACSMsgE84SignalNtf.cpp
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraOHT.h"
#include "SeraOHTACSMsgE84SignalNtf.h"

#include <B1Base/B1Archive.h>

#include <E1Base/E1Consts.h>

using namespace Sera;

SeraOHTACSMsgE84SignalNtf::SeraOHTACSMsgE84SignalNtf()
    : E1BaseMessageNtf(messageString().copy())
    , _signal("Signal", Ella::E1Consts::ID_INVALID)
    , _on("On", false)
{
}

SeraOHTACSMsgE84SignalNtf::~SeraOHTACSMsgE84SignalNtf()
{
}

void SeraOHTACSMsgE84SignalNtf::archiveMessage(B1Archive* messageData) const
{
    writeDataToArchive(_signal, messageData);
    writeDataToArchive(_on, messageData);
}

void SeraOHTACSMsgE84SignalNtf::unarchiveMessage(const B1Archive& messageData)
{
    readDataFromArchive(messageData, &_signal);
    readDataFromArchive(messageData, &_on);
}

B1String SeraOHTACSMsgE84SignalNtf::toString() const
{
    B1String str = E1BaseMessageNtf::toString();
    str.appendf(", signal[%d], on[%d]", signal(), on() ? 1 : 0);
    return str;
}
