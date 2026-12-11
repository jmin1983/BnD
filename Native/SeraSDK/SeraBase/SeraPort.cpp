//
// SeraPort.cpp
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraBase.h"
#include "SeraPort.h"

#include <B1Base/B1Archive.h>

#include <E1Base/E1Consts.h>

using namespace Sera;

SeraPort::SeraPort()
    : B1Object()
    , _portID("PortID", Ella::E1Consts::ID_INVALID)
    , _portName("PortName", "")
    , _locationID("LocationID", Ella::E1Consts::ID_INVALID)
{
}

SeraPort::SeraPort(SeraPort&& r) noexcept
    : B1Object()
    , _portID("PortID", r._portID.second)
    , _portName("PortName", std::move(r._portName.second))
    , _locationID("LocationID", r._locationID.second)
{
}

SeraPort::~SeraPort()
{
}

void SeraPort::archiveTo(B1Archive* archive) const
{
    writeDataToArchive(_portID, archive);
    writeDataToArchive(_portName, archive);
    writeDataToArchive(_locationID, archive);
}

void SeraPort::unarchiveFrom(const B1Archive& archive)
{
    readDataFromArchive(archive, &_portID);
    readDataFromArchive(archive, &_portName);
    readDataFromArchive(archive, &_locationID);
}
