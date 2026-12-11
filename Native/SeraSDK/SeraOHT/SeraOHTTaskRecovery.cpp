//
// SeraOHTTaskRecovery.cpp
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
#include "SeraOHTTaskRecovery.h"

#include <B1Base/B1Archive.h>

#include <E1Base/E1Consts.h>

using namespace Sera;

SeraOHTTaskRecovery::SeraOHTTaskRecovery()
    : B1Object()
    , E1RedisHashmapObject()
    , _commandID("CommandID", "")
    , _carrierID("CarrierID", "")
    , _sourcePortID("SourcePortID", Ella::E1Consts::ID_INVALID)
    , _destPortID("DestPortID", Ella::E1Consts::ID_INVALID)
    , _step("Step", SeraOHTACSMsgTransferEventNtf::STEP_NONE)
    , _carrierOnBoard("CarrierOnBoard", false)
    , _result("Result", SeraOHTACSMsgTransferEventNtf::TRANSFER_RESULT_SUCCESS)
{
}

SeraOHTTaskRecovery::~SeraOHTTaskRecovery()
{
}

void SeraOHTTaskRecovery::archiveTo(B1Archive* archive) const
{
    writeDataToArchive(_commandID, archive);
    writeDataToArchive(_carrierID, archive);
    writeDataToArchive(_sourcePortID, archive);
    writeDataToArchive(_destPortID, archive);
    writeDataToArchive(_step, archive);
    writeDataToArchive(_carrierOnBoard, archive);
    writeDataToArchive(_result, archive);
}

void SeraOHTTaskRecovery::unarchiveFrom(const B1Archive& archive)
{
    readDataFromArchive(archive, &_commandID);
    readDataFromArchive(archive, &_carrierID);
    readDataFromArchive(archive, &_sourcePortID);
    readDataFromArchive(archive, &_destPortID);
    readDataFromArchive(archive, &_step);
    readDataFromArchive(archive, &_carrierOnBoard);
    readDataFromArchive(archive, &_result);
}

B1String SeraOHTTaskRecovery::redisKey() const
{
    return redisKeyName();
}

B1String SeraOHTTaskRecovery::redisKeyName()
{
    return "TaskRecovery";
}
