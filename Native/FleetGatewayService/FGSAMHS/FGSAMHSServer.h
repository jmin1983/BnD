//
// FGSAMHSServer.h
//
// Library: FGSAMHS
// Package: FleetGatewayService
// Module:  FGSAMHS
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _FGSAMHS_FGS_AMHS_SERVER_H
#define _FGSAMHS_FGS_AMHS_SERVER_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1SEM/B1AMHSServer.h>

#include <E1Base/E1Consts.h>

#include <atomic>
#include <map>
#include <memory>

namespace BnD {
    class B1AMHSCarrierTransferState;
}

namespace Sera {
    class AMHSFleetGatewayService;
    //  the Host side of FGS: SECS/GEM items common to Sera. what each E153 state change reports is up to the derived class.
    class FGSAMHSServer : public B1AMHSServer {
    public:
        FGSAMHSServer(AMHSFleetGatewayService* owner, std::map<int64, std::shared_ptr<B1AMHSCarrierTransferState> >&& restoredTransfers);
        virtual ~FGSAMHSServer();
    private:
        AMHSFleetGatewayService* _owner;
        mutable std::atomic<int32> _dataID;
        std::map<int64, std::shared_ptr<B1AMHSCarrierTransferState> > _restoredTransfers;    //  map<task_id, state>. moved to the repository at initialization.
    protected:
        std::shared_ptr<B1AMHSCarrierTransferStateRepository> implInitializeCarrierTransferStateRepository() final;
    protected:
        void sendEventByCEID(int32 ceID, int64 taskID = Ella::E1Consts::ID_INVALID);
    public:
        B1SECS2DataDATAID nextDataID() const final;
        B1SECS2DataDRACK toDRACK(B1GEMReportRepository::RESULT result) const final;
        B1SECS2DataEAC toEAC(B1GEMEventRepository::RESULT result) const final;
        B1SECS2DataLRACK toLRACK(B1GEMEventRepository::RESULT result) const final;
        B1SECS2DataTIME currentTime() const final;
        B1SECS2DataMDLN modelType() const final;
        B1SECS2DataSOFTREV softwareRev() const final;
        bool implSyncSystemTime(const B1SECS2DataTIME& time) const final;
    public:
        bool addTransfer(int64 taskID);         //  queued, the carrier waiting at the source.
        void removeTransfer(int64 taskID);
    };
}   //  !Sera

#endif  // !_FGSAMHS_FGS_AMHS_SERVER_H
