//
// SeraOHTState.cpp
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
#include "SeraOHTState.h"
#include "SeraOHTStateMsg.h"

#include <B1Base/B1Archive.h>

#include <E1Base/E1Consts.h>

using namespace Ella;
using namespace Sera;

SeraOHTState::SeraOHTState()
    : B1Object()
    , E1NotifiableObject()
    , E1RedisHashmapObject()
    , _state("State", ZONE_STATE_UNKNOWN)
    , _locationID("LocationID", E1Consts::ID_INVALID)
    , _commandID("CommandID", "")
    , _transferStep("TransferStep", SeraOHTACSMsgTransferEventNtf::STEP_NONE)
    , _carrierID("CarrierID", "")
{
}

SeraOHTState::~SeraOHTState()
{
}

void SeraOHTState::archiveTo(B1Archive* archive) const
{
    writeDataToArchive(_state, archive);
    writeDataToArchive(_locationID, archive);
    writeDataToArchive(_commandID, archive);
    writeDataToArchive(_transferStep, archive);
    writeDataToArchive(_carrierID, archive);
}

void SeraOHTState::unarchiveFrom(const B1Archive& archive)
{
    readDataFromArchive(archive, &_state);
    readDataFromArchive(archive, &_locationID);
    readDataFromArchive(archive, &_commandID);
    readDataFromArchive(archive, &_transferStep);
    readDataFromArchive(archive, &_carrierID);
}

B1String SeraOHTState::redisKey() const
{
    return "OHTState";
}

auto SeraOHTState::createMessageObject() const -> std::shared_ptr<E1MessageObject>
{
    return std::make_shared<SeraOHTStateMsg>(this);
}

bool SeraOHTState::operator==(const SeraOHTState& r) const
{
    return state() == r.state() &&
           locationID() == r.locationID() &&
           commandID() == r.commandID() &&
           transferStep() == r.transferStep() &&
           carrierID() == r.carrierID();
}
