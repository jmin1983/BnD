//
// FGSAMHSServerOHT.h
//
// Library: FGSOHT
// Package: FleetGatewayService
// Module:  FGSOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _FGSOHT_FGS_AMHS_SERVER_OHT_H
#define _FGSOHT_FGS_AMHS_SERVER_OHT_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <FGSAMHSServer.h>

#include <vector>

namespace Sera {
    class OHTFleetGatewayService;
    //  E153 of OHT with the OHT standard data: vehicles are the registered OHTs.
    class FGSAMHSServerOHT : public FGSAMHSServer {
    public:
        FGSAMHSServerOHT(OHTFleetGatewayService* owner, std::vector<int32>&& vehicleIDs);
        virtual ~FGSAMHSServerOHT();
    private:
        OHTFleetGatewayService* _owner;
        const std::vector<int32> _vehicleIDs;
    private:
        void sendVehicleEvent(int32 ceID, int32 vehicleID);
    protected:
        std::shared_ptr<B1AMHSVehicleStateRepository> implInitializeVehicleStateRepository() final;
        B1GEMDataHCACK::VALUE implOnTransferCommand(const B1AMHSTransferCommand& command) final;
        std::shared_ptr<B1GEMDataRepository> createDataRepository() final;
    protected:
        void onActionCarrierTransferring(int64 id, B1AMHSSEM::CARRIER_STATE prevState, B1AMHSSEM::CARRIER_STATE newState) final;
        void onActionCarrierStored(int64 id, B1AMHSSEM::CARRIER_STATE prevState, B1AMHSSEM::CARRIER_STATE newState) final;
        void onActionTransferInitiated(int64 id, B1AMHSSEM::TRANSFER_COMMAND_STATE prevState, B1AMHSSEM::TRANSFER_COMMAND_STATE newState) final;
        void onActionTransferring(int64 id, B1AMHSSEM::TRANSFER_COMMAND_STATE prevState, B1AMHSSEM::TRANSFER_COMMAND_STATE newState) final;
        void onActionTransferCompleted(int64 id, B1AMHSSEM::TRANSFER_COMMAND_STATE prevState, B1AMHSSEM::TRANSFER_COMMAND_STATE newState) final;
        void onActionTSSCPaused(B1AMHSSEM::SYSTEM_STATE prevState, B1AMHSSEM::SYSTEM_STATE newState) final;
        void onActionTSSCAutoInitiated(B1AMHSSEM::SYSTEM_STATE prevState, B1AMHSSEM::SYSTEM_STATE newState) final;
        void onActionTSSCAutoCompleted(B1AMHSSEM::SYSTEM_STATE prevState, B1AMHSSEM::SYSTEM_STATE newState) final;
        void onActionTSSCPauseInitiated(B1AMHSSEM::SYSTEM_STATE prevState, B1AMHSSEM::SYSTEM_STATE newState) final;
        void onActionTSSCPauseCompleted(B1AMHSSEM::SYSTEM_STATE prevState, B1AMHSSEM::SYSTEM_STATE newState) final;
        void onActionVehicleArrived(int32 id, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState) final;
        void onActionVehicleDeparted(int32 id, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState) final;
        void onActionVehicleAcquireStarted(int32 id, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState) final;
        void onActionVehicleAcquireCompleted(int32 id, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState) final;
        void onActionVehicleDepositStarted(int32 id, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState) final;
        void onActionVehicleDepositCompleted(int32 id, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState) final;
        void onActionVehicleUnassigned(int32 id, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState) final;
        void onActionVehicleAssigned(int32 id, B1AMHSSEM::VEHICLE_ACT_STATE prevState, B1AMHSSEM::VEHICLE_ACT_STATE newState) final;
    public:
        B1SECS2DataCEID toCEID(B1GEMConsts::CONTROL_STATE controlState) const final;
    public:
        void sendTransferCompleted(int64 taskID);   //  for a transfer ended before active.
    };
}   //  !Sera

#endif  // !_FGSOHT_FGS_AMHS_SERVER_OHT_H
