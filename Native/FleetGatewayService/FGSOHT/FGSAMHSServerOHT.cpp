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

FGSAMHSServerOHT::FGSAMHSServerOHT(OHTFleetGatewayService* owner, std::vector<int32>&& vehicleIDs)
    : FGSAMHSServer(owner)
    , _owner(owner)
    , _vehicleIDs(std::move(vehicleIDs))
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
        states[vehicleID] = std::make_pair(B1AMHSSEM::VEHICLE_ACT_STATE::INSTALLED_NOT_ASSIGNED, B1AMHSSEM::VEHICLE_AVAIL_STATE::IN_SERVICE);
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

void FGSAMHSServerOHT::onActionCarrierTransferring(int64 id, B1AMHSSEM::CARRIER_STATE prevState, B1AMHSSEM::CARRIER_STATE newState)
{
    sendEventByCEID(OHT_STANDARD::CEID_CARRIER_INSTALLED, id);
}

void FGSAMHSServerOHT::onActionCarrierStored(int64 id, B1AMHSSEM::CARRIER_STATE prevState, B1AMHSSEM::CARRIER_STATE newState)
{
    sendEventByCEID(OHT_STANDARD::CEID_CARRIER_REMOVED, id);
}

void FGSAMHSServerOHT::onActionTransferInitiated(int64 id, B1AMHSSEM::TRANSFER_COMMAND_STATE prevState, B1AMHSSEM::TRANSFER_COMMAND_STATE newState)
{
    sendEventByCEID(OHT_STANDARD::CEID_TRANSFER_INITIATED, id);
}

void FGSAMHSServerOHT::onActionTransferring(int64 id, B1AMHSSEM::TRANSFER_COMMAND_STATE prevState, B1AMHSSEM::TRANSFER_COMMAND_STATE newState)
{
    sendEventByCEID(OHT_STANDARD::CEID_TRANSFERRING, id);
}

void FGSAMHSServerOHT::onActionTransferCompleted(int64 id, B1AMHSSEM::TRANSFER_COMMAND_STATE prevState, B1AMHSSEM::TRANSFER_COMMAND_STATE newState)
{
    sendEventByCEID(OHT_STANDARD::CEID_TRANSFER_COMPLETED, id);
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

void FGSAMHSServerOHT::onActionVehicleArrived(int32 id, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    sendVehicleEvent(OHT_STANDARD::CEID_VEHICLE_ARRIVED, id);
}

void FGSAMHSServerOHT::onActionVehicleDeparted(int32 id, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    sendVehicleEvent(OHT_STANDARD::CEID_VEHICLE_DEPARTED, id);
}

void FGSAMHSServerOHT::onActionVehicleAcquireStarted(int32 id, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    sendVehicleEvent(OHT_STANDARD::CEID_VEHICLE_ACQUIRE_STARTED, id);
}

void FGSAMHSServerOHT::onActionVehicleAcquireCompleted(int32 id, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    sendVehicleEvent(OHT_STANDARD::CEID_VEHICLE_ACQUIRE_COMPLETED, id);
}

void FGSAMHSServerOHT::onActionVehicleDepositStarted(int32 id, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    sendVehicleEvent(OHT_STANDARD::CEID_VEHICLE_DEPOSIT_STARTED, id);
}

void FGSAMHSServerOHT::onActionVehicleDepositCompleted(int32 id, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    sendVehicleEvent(OHT_STANDARD::CEID_VEHICLE_DEPOSIT_COMPLETED, id);
}

void FGSAMHSServerOHT::onActionVehicleUnassigned(int32 id, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    sendVehicleEvent(OHT_STANDARD::CEID_VEHICLE_UNASSIGNED, id);
}

void FGSAMHSServerOHT::onActionVehicleAssigned(int32 id, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState)
{
    sendVehicleEvent(OHT_STANDARD::CEID_VEHICLE_ASSIGNED, id);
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
