//
// SeraOHTACSMsgTransferEventNtf.cpp
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraOHT.h"
#include "SeraOHTACSMsgTransferEventNtf.h"

#include <B1Base/B1Archive.h>

#include <E1Base/E1Consts.h>

using namespace Ella;
using namespace Sera;

SeraOHTACSMsgTransferEventNtf::SeraOHTACSMsgTransferEventNtf()
    : E1BaseMessageNtf(messageString().copy())
    , _siteWorkerID("SiteWorkerID", E1Consts::ID_INVALID)
    , _serialNumber("SerialNumber", E1Consts::ID_INVALID)
    , _commandID("CommandID", "")
    , _step("Step", STEP_NONE)
    , _result("Result", TRANSFER_RESULT_SUCCESS)
    , _carrierID("CarrierID", "")
    , _portID("PortID", E1Consts::ID_INVALID)
    , _locationID("LocationID", E1Consts::ID_INVALID)
    , _time("Time", 0)
    , _microsecond("Microsecond", 0)
{
}

SeraOHTACSMsgTransferEventNtf::~SeraOHTACSMsgTransferEventNtf()
{
}

void SeraOHTACSMsgTransferEventNtf::archiveMessage(B1Archive* messageData) const
{
    writeDataToArchive(_siteWorkerID, messageData);
    writeDataToArchive(_serialNumber, messageData);
    writeDataToArchive(_commandID, messageData);
    writeDataToArchive(_step, messageData);
    writeDataToArchive(_result, messageData);
    writeDataToArchive(_carrierID, messageData);
    writeDataToArchive(_portID, messageData);
    writeDataToArchive(_locationID, messageData);
    writeDataToArchive(_time, messageData);
    writeDataToArchive(_microsecond, messageData);
}

void SeraOHTACSMsgTransferEventNtf::unarchiveMessage(const B1Archive& messageData)
{
    readDataFromArchive(messageData, &_siteWorkerID);
    readDataFromArchive(messageData, &_serialNumber);
    readDataFromArchive(messageData, &_commandID);
    readDataFromArchive(messageData, &_step);
    readDataFromArchive(messageData, &_result);
    readDataFromArchive(messageData, &_carrierID);
    readDataFromArchive(messageData, &_portID);
    readDataFromArchive(messageData, &_locationID);
    readDataFromArchive(messageData, &_time);
    readDataFromArchive(messageData, &_microsecond);
}

B1String SeraOHTACSMsgTransferEventNtf::toString() const
{
    B1String str = E1BaseMessageNtf::toString();
    str.appendf(", site_worker_id[%d]", siteWorkerID());
    str.appendf(", serial_number[%lld]", static_cast<long long>(serialNumber()));
    str.appendf(", command_id[%s]", commandID().cString());
    str.appendf(", step[%d]", step());
    str.appendf(", result[%d]", result());
    str.appendf(", carrier_id[%s]", carrierID().cString());
    str.appendf(", port_id[%d]", portID());
    str.appendf(", location_id[%d]", locationID());
    str.appendf(", time[%lld]", static_cast<long long>(time()));
    str.appendf(", microsecond[%d]", microsecond());
    return str;
}
