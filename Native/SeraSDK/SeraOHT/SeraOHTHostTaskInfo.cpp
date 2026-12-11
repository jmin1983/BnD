//
// SeraOHTHostTaskInfo.cpp
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraOHT.h"
#include "SeraOHTHostTaskInfo.h"

#include <B1Base/B1Archive.h>

#include <E1Base/E1Consts.h>

using namespace Ella;
using namespace Sera;

SeraOHTHostTaskInfo::SeraOHTHostTaskInfo(int64 taskID)
    : B1Object()
    , E1RedisHashmapObject()
    , _taskID("TaskID", taskID)
    , _hostCommandID("HostCommandID", "")
    , _priority("Priority", 0)
    , _carrierID("CarrierID", "")
    , _sourcePortID("SourcePortID", E1Consts::ID_INVALID)
    , _destPortID("DestPortID", E1Consts::ID_INVALID)
    , _commandID("CommandID", "")
    , _siteWorkerID("SiteWorkerID", E1Consts::ID_INVALID)
    , _transferState("TransferState", E1Consts::ID_INVALID)
    , _resultCode("ResultCode", 0)
    , _receivedTime("ReceivedTime", 0)
    , _receivedMicrosecond("ReceivedMicrosecond", 0)
{
}

SeraOHTHostTaskInfo::~SeraOHTHostTaskInfo()
{
}

void SeraOHTHostTaskInfo::archiveTo(B1Archive* archive) const
{
    writeDataToArchive(_taskID, archive);
    writeDataToArchive(_hostCommandID, archive);
    writeDataToArchive(_priority, archive);
    writeDataToArchive(_carrierID, archive);
    writeDataToArchive(_sourcePortID, archive);
    writeDataToArchive(_destPortID, archive);
    writeDataToArchive(_commandID, archive);
    writeDataToArchive(_siteWorkerID, archive);
    writeDataToArchive(_transferState, archive);
    writeDataToArchive(_resultCode, archive);
    writeDataToArchive(_receivedTime, archive);
    writeDataToArchive(_receivedMicrosecond, archive);
}

void SeraOHTHostTaskInfo::unarchiveFrom(const B1Archive& archive)
{
    readDataFromArchive(archive, &_taskID);
    readDataFromArchive(archive, &_hostCommandID);
    readDataFromArchive(archive, &_priority);
    readDataFromArchive(archive, &_carrierID);
    readDataFromArchive(archive, &_sourcePortID);
    readDataFromArchive(archive, &_destPortID);
    readDataFromArchive(archive, &_commandID);
    readDataFromArchive(archive, &_siteWorkerID);
    readDataFromArchive(archive, &_transferState);
    readDataFromArchive(archive, &_resultCode);
    readDataFromArchive(archive, &_receivedTime);
    readDataFromArchive(archive, &_receivedMicrosecond);
}

B1String SeraOHTHostTaskInfo::redisKey() const
{
    return redisKey(taskID());
}

B1String SeraOHTHostTaskInfo::redisKey(int64 taskID)
{
    return B1String::formatAs("HostTaskInfo:%lld", taskID);
}
