//
// OHTFleetGatewayService.h
//
// Library: FGSOHT
// Package: FleetGatewayService
// Module:  FGSOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _FGSOHT_OHT_FLEET_GATEWAY_SERVICE_H
#define _FGSOHT_OHT_FLEET_GATEWAY_SERVICE_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1Lock.h>
#include <B1GEM/B1GEMDataDictionary.h>

#include <AMHSFleetGatewayService.h>

#include <SeraOHT/SeraOHTMessageAnalyzerListener.h>

#include <map>
#include <memory>
#include <vector>

namespace BnD {
    struct B1AMHSTransferCommand;
}

namespace Sera {
    class FGSAMHSServerOHT;
    class SeraOHTFGSMsgTransferReq;
    class SeraOHTHostTaskInfo;
    class SeraOHTMessageAnalyzer;
    struct OHTAMHSTransferInfo;
    //  FGS of the OHT product (basic operation): the Host (E153) gives transfers, FGS dispatches them to OHTs by W4 and reports to the Host.
    class OHTFleetGatewayService : public AMHSFleetGatewayService
                                 , protected SeraOHTMessageAnalyzerListener {
    public:
        OHTFleetGatewayService(std::shared_ptr<Ella::E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName,
                               int32 adminPort, int32 hostPort);
        virtual ~OHTFleetGatewayService();
    private:
        enum CONSTS {
            CONSTS_TRANSFER_REQUEST_TIMEOUT = 3000,
            CONSTS_DISPATCH_INTERVAL = 1000,
            CONSTS_REJECTED_VEHICLE_INTERVAL = 5000,
        };
        std::shared_ptr<SeraOHTMessageAnalyzer> _analyzer;
        std::vector<int32> _ohtSiteWorkerIDs;
        uint64 _nextDispatchTick;
        mutable B1Lock _transferLock;
        std::map<int64, std::shared_ptr<SeraOHTHostTaskInfo> > _hostTasks;  //  map<task_id, task>
        std::map<int64, int32> _taskSteps;                                  //  map<task_id, last SeraOHTACSMsgTransferEventNtf::STEP>
        std::map<std::pair<int32, uint32>, int64> _transferRequests;        //  map<pair<site_worker_id, request_number>, task_id>
        std::map<int32, uint64> _rejectedTicks;                             //  map<site_worker_id, tick until which the OHT is skipped>
    private:
        bool onMessageSeraOHTFGSMsgTransferRsp(const SeraOHTFGSMsgTransferRsp& data, int32 siteWorkerID, uint32 requestNumber) final;
        bool onMessageSeraOHTACSMsgTransferEventNtf(const SeraOHTACSMsgTransferEventNtf& data, int32 siteWorkerID, uint32 requestNumber) final;
    private:
        bool readOHTSiteWorkerIDs();
        FGSAMHSServerOHT* ohtAMHSServer() const;
        void dispatch();
        bool requestTransfer(int32 siteWorkerID, const SeraOHTFGSMsgTransferReq& req, int64 taskID);  //  false if not sent. the task is assigned to the OHT if sent.
        void processTransferEvent(const SeraOHTACSMsgTransferEventNtf& data, int32 siteWorkerID);
        int64 findTaskIDByCommandID(const B1String& commandID) const;
        B1String portName(int32 portID) const;
    protected:
        std::shared_ptr<FGSAMHSServer> implCreateAMHSServer() override;
        void implOnRecvWorkerMessage(int32 siteWorkerID, const B1String& message, uint32 requestNumber) override;
        void implOnWorkerRequestResult(int32 siteWorkerID, uint32 requestNumber, int32 result, B1String&& response) override;
        bool implStart() override;
        bool implWorking() override;
        void implStop() override;
    public:
        B1GEMDataHCACK::VALUE addHostTask(const B1AMHSTransferCommand& command);
        int64 findTaskIDOfVehicle(int32 siteWorkerID) const;                        //  -1 if none.
        bool findTransferInfo(int64 taskID, OHTAMHSTransferInfo* info) const;
    };
}   //  !Sera

#endif  // !_FGSOHT_OHT_FLEET_GATEWAY_SERVICE_H
