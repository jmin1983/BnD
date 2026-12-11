//
// FGSAMHSServer.cpp
//
// Library: FGSOHT
// Package: FleetGatewayService
// Module:  FGSOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "FGSOHT.h"
#include "FGSAMHSServerOHT.h"
#include "FGSAMHSDataRepositoryOHT.h"
#include "OHTFleetGatewayService.h"

#include <B1GEM/B1GEMDataManager.h>
#include <B1SEM/B1AMHSStates.h>
#include <B1SEM/B1AMHSVehicleStateRepository.h>

#include <GEMDataOHTStandard/OHTAMHSDataDictionaryStandard.h>

using namespace Sera;

FGSAMHSServerOHT::FGSAMHSServerOHT(OHTFleetGatewayService* owner, std::vector<int32>&& vehicleIDs,
                                   std::map<int64, std::shared_ptr<B1AMHSCarrierTransferState> >&& restoredTransfers, std::set<int32>&& assignedVehicleIDs)
    : FGSAMHSServer(owner, std::move(restoredTransfers))
    , _owner(owner)
    , _vehicleIDs(std::move(vehicleIDs))
    , _assignedVehicleIDs(std::move(assignedVehicleIDs))
{
}

FGSAMHSServerOHT::~FGSAMHSServerOHT()
{
}

void FGSAMHSServerOHT::sendVehicleEvent(int32 ceID, int32 vehicleID)
{
    sendEventByCEID(ceID, _owner->findTaskIDOfVehicle(vehicleID));
}

auto FGSAMHSServerOHT::implInitializeVehicleStateRepository() -> std::shared_ptr<B1AMHSVehicleStateRepository>
{
    std::map<int32, std::pair<B1AMHSSEM::VEHICLE_ACT_STATE, B1AMHSSEM::VEHICLE_AVAIL_STATE> > states;
    for (int32 vehicleID : _vehicleIDs) {
        const bool assigned = _assignedVehicleIDs.find(vehicleID) != _assignedVehicleIDs.end();
        states[vehicleID] = std::make_pair(assigned ? B1AMHSSEM::VEHICLE_ACT_STATE::INSTALLED_ASSIGNED_ENROUTE : B1AMHSSEM::VEHICLE_ACT_STATE::INSTALLED_NOT_ASSIGNED,
                                           B1AMHSSEM::VEHICLE_AVAIL_STATE::IN_SERVICE);
    }
    auto repository = std::make_shared<B1AMHSVehicleStateRepository>();
    repository->initialize(states, this);
    return repository;
}

B1GEMDataHCACK::VALUE FGSAMHSServerOHT::implOnTransferCommand(const B1AMHSTransferCommand& command)
{
    return _owner->addHostTask(command);
}

auto FGSAMHSServerOHT::createDataRepository() -> std::shared_ptr<B1GEMDataRepository>
{
    return std::make_shared<FGSAMHSDataRepositoryOHT>(_owner);
}

void FGSAMHSServerOHT::onActionCarrierTransferring(int64 taskID, B1AMHSSEM::CARRIER_STATE prevState, B1AMHSSEM::CARRIER_STATE newState)
{
    sendEventByCEID(OHT_STANDARD::CEID_CARRIER_INSTALLED, taskID);
}

void FGSAMHSServerOHT::onActionCarrierStored(int64 taskID, B1AMHSSEM::CARRIER_STATE prevState, B1AMHSSEM::CARRIER_STATE newState)
{
    sendEventByCEID(OHT_STANDARD::CEID_CARRIER_REMOVED, taskID);
}

void FGSAMHSServerOHT::onActionTransferInitiated(int64 taskID, B1AMHSSEM::TRANSFER_COMMAND_STATE prevState, B1AMHSSEM::TRANSFER_COMMAND_STATE newState)
{
    sendEventByCEID(OHT_STANDARD::CEID_TRANSFER_INITIATED, taskID);
}

void FGSAMHSServerOHT::onActionTransferring(int64 taskID, B1AMHSSEM::TRANSFER_COMMAND_STATE prevState, B1AMHSSEM::TRANSFER_COMMAND_STATE newState)
{
    sendEventByCEID(OHT_STANDARD::CEID_TRANSFERRING, taskID);
}

void FGSAMHSServerOHT::onActionTransferCompleted(int64 taskID, B1AMHSSEM::TRANSFER_COMMAND_STATE prevState, B1AMHSSEM::TRANSFER_COMMAND_STATE newState)
{
    sendEventByCEID(OHT_STANDARD::CEID_TRANSFER_COMPLETED, taskID);
}

void FGSAMHSServerOHT::onActionTSSCPaused(B1AMHSSEM::SYSTEM_STATE prevState, B1AMHSSEM::SYSTEM_STATE newState)
{
    sendEventByCEID(OHT_STANDARD::CEID_TSC_PAUSED);
}

void FGSAMHSServerOHT::onActionTSSCAutoInitiated(B1AMHSSEM::SYSTEM_STATE prevState, B1AMHSSEM::SYSTEM_STATE newState)
{
    sendEventByCEID(OHT_STANDARD::CEID_TSC_AUTO_INITIATED);
}

void FGSAMHSServerOHT::onActionTSSCAutoCompleted(B1AMHSSEM::SYSTEM_STATE prevState, B1AMHSSEM::SYSTEM_STATE newState)
{
    sendEventByCEID(OHT_STANDARD::CEID_TSC_AUTO_COMPLETED);
}

void FGSAMHSServerOHT::onActionTSSCPauseInitiated(B1AMHSSEM::SYSTEM_STATE prevState, B1AMHSSEM::SYSTEM_STATE newState)
{
    sendEventByCEID(OHT_STANDARD::CEID_TSC_PAUSE_INITIATED);
}

void FGSAMHSServerOHT::onActionTSSCPauseCompleted(B1AMHSSEM::SYSTEM_STATE prevState, B1AMHSSEM::SYSTEM_STATE newState)
{
    sendEventByCEID(OHT_STANDARD::CEID_TSC_PAUSE_COMPLETED);
}

void FGSAMHSServerOHT::onActionVehicleArrived(int32 siteWorkerID, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    sendVehicleEvent(OHT_STANDARD::CEID_VEHICLE_ARRIVED, siteWorkerID);
}

void FGSAMHSServerOHT::onActionVehicleDeparted(int32 siteWorkerID, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    sendVehicleEvent(OHT_STANDARD::CEID_VEHICLE_DEPARTED, siteWorkerID);
}

void FGSAMHSServerOHT::onActionVehicleAcquireStarted(int32 siteWorkerID, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    sendVehicleEvent(OHT_STANDARD::CEID_VEHICLE_ACQUIRE_STARTED, siteWorkerID);
}

void FGSAMHSServerOHT::onActionVehicleAcquireCompleted(int32 siteWorkerID, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    sendVehicleEvent(OHT_STANDARD::CEID_VEHICLE_ACQUIRE_COMPLETED, siteWorkerID);
}

void FGSAMHSServerOHT::onActionVehicleDepositStarted(int32 siteWorkerID, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    sendVehicleEvent(OHT_STANDARD::CEID_VEHICLE_DEPOSIT_STARTED, siteWorkerID);
}

void FGSAMHSServerOHT::onActionVehicleDepositCompleted(int32 siteWorkerID, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    sendVehicleEvent(OHT_STANDARD::CEID_VEHICLE_DEPOSIT_COMPLETED, siteWorkerID);
}

void FGSAMHSServerOHT::onActionVehicleUnassigned(int32 siteWorkerID, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    sendVehicleEvent(OHT_STANDARD::CEID_VEHICLE_UNASSIGNED, siteWorkerID);
}

void FGSAMHSServerOHT::onActionVehicleAssigned(int32 siteWorkerID, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    sendVehicleEvent(OHT_STANDARD::CEID_VEHICLE_ASSIGNED, siteWorkerID);
}

void FGSAMHSServerOHT::onActionCarrierETC(int64 taskID, B1AMHSSEM::CARRIER_STATE prevState, B1AMHSSEM::CARRIER_STATE newState)
{
    B1LOG("undefined carrier transition: task_id[%lld], state[%d]->[%d]", taskID, static_cast<int32>(prevState), static_cast<int32>(newState));
}

void FGSAMHSServerOHT::onActionTransferETC(int64 taskID, B1AMHSSEM::TRANSFER_COMMAND_STATE prevState, B1AMHSSEM::TRANSFER_COMMAND_STATE newState)
{
    B1LOG("undefined transfer transition: task_id[%lld], state[%d]->[%d]", taskID, static_cast<int32>(prevState), static_cast<int32>(newState));
}

void FGSAMHSServerOHT::onActionVehicleETC(int32 siteWorkerID, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    B1LOG("undefined vehicle transition: site_worker_id[%d], state[%d]->[%d]", siteWorkerID, static_cast<int32>(prevState), static_cast<int32>(newState));
}

B1SECS2DataCEID FGSAMHSServerOHT::toCEID(B1GEMConsts::CONTROL_STATE controlState) const
{
    int32 ceID = OHT_STANDARD::CEID_EQUIPMENT_OFFLINE;
    if (B1GEMConsts::CONTROL_STATE_ONLINE_LOCAL == controlState) {
        ceID = OHT_STANDARD::CEID_CONTROL_STATE_LOCAL;
    }
    else if (B1GEMConsts::CONTROL_STATE_ONLINE_REMOTE == controlState) {
        ceID = OHT_STANDARD::CEID_CONTROL_STATE_REMOTE;
    }
    return B1SECS2DataCEID(gemDataManager()->newDataNumber(B1SECS2DataBase::INDEX_CEID, ceID));
}

void FGSAMHSServerOHT::sendTransferCompleted(int64 taskID)
{
    sendEventByCEID(OHT_STANDARD::CEID_TRANSFER_COMPLETED, taskID);
}
