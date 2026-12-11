//
// SeraOHTEmulMsgVehicleStateNtf.cpp
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraOHT.h"
#include "SeraOHTEmulMsgVehicleStateNtf.h"

#include <B1Base/B1Archive.h>

#include <E1Base/E1Consts.h>

using namespace Sera;

SeraOHTEmulMsgVehicleStateNtf::SeraOHTEmulMsgVehicleStateNtf()
    : E1BaseMessageNtf(messageString().copy())
    , _locationID("LocationID", Ella::E1Consts::ID_INVALID)
    , _nextLocationID("NextLocationID", Ella::E1Consts::ID_INVALID)
    , _frontSensor("FrontSensor", false)
    , _portFound("PortFound", false)
    , _e84Signals("E84Signals", 0)
{
}

SeraOHTEmulMsgVehicleStateNtf::~SeraOHTEmulMsgVehicleStateNtf()
{
}

void SeraOHTEmulMsgVehicleStateNtf::archiveMessage(B1Archive* messageData) const
{
    writeDataToArchive(_locationID, messageData);
    writeDataToArchive(_nextLocationID, messageData);
    writeDataToArchive(_frontSensor, messageData);
    writeDataToArchive(_portFound, messageData);
    writeDataToArchive(_e84Signals, messageData);
}

void SeraOHTEmulMsgVehicleStateNtf::unarchiveMessage(const B1Archive& messageData)
{
    readDataFromArchive(messageData, &_locationID);
    readDataFromArchive(messageData, &_nextLocationID);
    readDataFromArchive(messageData, &_frontSensor);
    readDataFromArchive(messageData, &_portFound);
    readDataFromArchive(messageData, &_e84Signals);
}

B1String SeraOHTEmulMsgVehicleStateNtf::toString() const
{
    B1String str = E1BaseMessageNtf::toString();
    str.appendf(", location_id[%d], next_location_id[%d], front_sensor[%d], port_found[%d], e84_signals[%d]", locationID(), nextLocationID(), frontSensor() ? 1 : 0, portFound() ? 1 : 0, e84Signals());
    return str;
}
