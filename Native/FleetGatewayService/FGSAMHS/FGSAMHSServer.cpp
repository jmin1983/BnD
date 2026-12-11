//
// FGSAMHSServer.cpp
//
// Library: FGSAMHS
// Package: FleetGatewayService
// Module:  FGSAMHS
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "FGSAMHS.h"
#include "FGSAMHSServer.h"
#include "AMHSFleetGatewayService.h"

#include <B1Base/B1Time.h>
#include <B1GEM/B1GEMDataManager.h>
#include <B1GEM/B1GEMDataValueCondition.h>
#include <B1SEM/B1AMHSCarrierTransferState.h>
#include <B1SEM/B1AMHSCarrierTransferStateRepository.h>
#include <B1SEM/B1AMHSStates.h>

#include <E1Base/E1Consts.h>

using namespace Sera;

FGSAMHSServer::FGSAMHSServer(AMHSFleetGatewayService* owner, std::map<int64, std::shared_ptr<B1AMHSCarrierTransferState> >&& restoredTransfers)
    : B1AMHSServer(0, B1GEMConsts::COMM_STATE_ENABLED, B1GEMConsts::CONTROL_STATE_OFFLINE_HOST)
    , _owner(owner)
    , _dataID(0)
    , _restoredTransfers(std::move(restoredTransfers))
{
}

FGSAMHSServer::~FGSAMHSServer()
{
}

void FGSAMHSServer::sendEventByCEID(int32 ceID, int64 taskID)
{
    const B1SECS2DataCEID secs2DataCEID(gemDataManager()->newDataNumber(B1SECS2DataBase::INDEX_CEID, ceID));
    if (Ella::E1Consts::isValidID(taskID) != true) {
        sendEvent(secs2DataCEID, B1GEMDataValueCondition());
    }
    else {
        sendEvent(secs2DataCEID, B1GEMDataValueConditionTaskID(taskID));
    }
}

auto FGSAMHSServer::implInitializeCarrierTransferStateRepository() -> std::shared_ptr<B1AMHSCarrierTransferStateRepository>
{
    auto repository = std::make_shared<B1AMHSCarrierTransferStateRepository>();
    repository->initialize(std::move(_restoredTransfers), this);
    return repository;
}

B1SECS2DataDATAID FGSAMHSServer::nextDataID() const
{
    return B1SECS2DataDATAID(gemDataManager()->newDataNumber(B1SECS2DataBase::INDEX_DATAID, ++_dataID));
}

B1SECS2DataDRACK FGSAMHSServer::toDRACK(B1GEMReportRepository::RESULT result) const
{
    return B1SECS2DataDRACK(gemDataManager()->newDataNumber(B1SECS2DataBase::INDEX_DRACK, static_cast<int64>(result)));
}

B1SECS2DataEAC FGSAMHSServer::toEAC(B1GEMEventRepository::RESULT result) const
{
    return B1SECS2DataEAC(gemDataManager()->newDataNumber(B1SECS2DataBase::INDEX_EAC, static_cast<int64>(result)));
}

B1SECS2DataLRACK FGSAMHSServer::toLRACK(B1GEMEventRepository::RESULT result) const
{
    return B1SECS2DataLRACK(gemDataManager()->newDataNumber(B1SECS2DataBase::INDEX_LRACK, static_cast<int64>(result)));
}

B1SECS2DataTIME FGSAMHSServer::currentTime() const
{
    const B1String now = B1Time::currentTimeInMilliseconds();   //  YYYYMMDDHHmmssSSS
    const B1String text(std::string(now.cString()).substr(0, 16));
    return B1SECS2DataTIME(gemDataManager()->newDataText(B1SECS2DataBase::INDEX_TIME, text));
}

B1SECS2DataMDLN FGSAMHSServer::modelType() const
{
    return B1SECS2DataMDLN(gemDataManager()->newDataText(B1SECS2DataBase::INDEX_MDLN, "SERA"));
}

B1SECS2DataSOFTREV FGSAMHSServer::softwareRev() const
{
    return B1SECS2DataSOFTREV(gemDataManager()->newDataText(B1SECS2DataBase::INDEX_SOFTREV, B1String::formatAs("%d", _owner->version())));
}

bool FGSAMHSServer::implSyncSystemTime(const B1SECS2DataTIME& time) const
{
    B1LOG("time sync from the Host ignored: [%s]", time->toString().cString());
    return true;
}

bool FGSAMHSServer::addTransfer(int64 taskID)
{
    auto data = std::make_shared<B1AMHSCarrierTransferState>(B1AMHSSEM::CARRIER_STATE::NONE, B1AMHSSEM::TRANSFER_COMMAND_STATE::NONE);
    if (_carrierTransferStateRepository->addData(taskID, data) != true) {
        return false;
    }
    _carrierTransferStateRepository->setCarrierStateWaitIn(taskID);
    _carrierTransferStateRepository->setTransferCommandStateQueued(taskID);
    return true;
}

void FGSAMHSServer::removeTransfer(int64 taskID)
{
    _carrierTransferStateRepository->removeData(taskID);
}

