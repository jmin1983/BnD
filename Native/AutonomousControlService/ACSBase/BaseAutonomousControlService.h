//
// BaseAutonomousControlService.h
//
// Library: ACSBase
// Package: AutonomousControlService
// Module:  ACSBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _ACSBASE_BASE_AUTONOMOUS_CONTROL_SERVICE_H
#define _ACSBASE_BASE_AUTONOMOUS_CONTROL_SERVICE_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1Lock.h>

#include <E1Network/E1BaseClientSessionMessageListener.h>
#include <E1Service/E1BaseService.h>
#include <E1ServiceArbitration/E1ServiceArbitrationMessageAnalyzerListener.h>

#include <map>
#include <memory>
#include <vector>

namespace Ella {
    class E1OASClient;
    class E1ServiceArbitrationMessageAnalyzer;
}

namespace Sera {
    class SeraLayout;
    //  ACS common to equipment: follows the active leader of the local AS and holds permits of resources by W1.
    class BaseAutonomousControlService : public Ella::E1BaseService
                                       , protected Ella::E1BaseClientSessionMessageListener
                                       , protected Ella::E1ServiceArbitrationMessageAnalyzerListener {
    public:
        BaseAutonomousControlService(std::shared_ptr<Ella::E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName,
                                     int32 adminPort);
        virtual ~BaseAutonomousControlService();
    private:
        enum CONSTS {
            CONSTS_LEADER_HANDLE_ID = 1,
            CONSTS_SITE_INFO_CHECK_INTERVAL = 1000,
            CONSTS_PERMIT_RETRY_INTERVAL = 500,
            CONSTS_REQUEST_TIMEOUT = 3000,
        };
        const int32 _adminPort;
        std::shared_ptr<Ella::E1ServiceArbitrationMessageAnalyzer> _analyzer;
        std::shared_ptr<Ella::E1OASClient> _oasClient;
        mutable B1Lock _leaderLock;
        std::shared_ptr<const SeraLayout> _layout;
        B1String _leaderAddress;
        int32 _epoch;
        std::map<int32, int32> _heldPermits;    //  map<resource_id, permit_number>
        uint32 _permitRequestNumber;            //  0 if no permit request is waiting.
        std::vector<int32> _permitResourceIDs;  //  of the waiting permit request.
        uint64 _nextPermitRequestTick;
        uint64 _nextSiteInfoCheckTick;
    private:
        void checkSiteInfo();
        void requestHeldPermits();
    private:
        void onClientSessionHelloResult(int32 handleID, int32 result, const B1String& reason) final;
        void onRecvClientDataTextMessage(int32 handleID, int32 siteWorkerID, B1String&& message) final;
        void onRecvClientDataTextMessageReq(int32 handleID, int32 siteWorkerID, uint32 requestNumber, B1String&& message) final;
        void onClientSessionRequestResult(int32 handleID, uint32 requestNumber, int32 result, B1String&& response) final;
        bool onMessageE1OASMsgRollCallReq(const Ella::E1OASMsgRollCallReq& data, int32 siteWorkerID, uint32 requestNumber) final;
        bool onMessageE1OASMsgLeaderActiveNtf(const Ella::E1OASMsgLeaderActiveNtf& data, int32 siteWorkerID, uint32 requestNumber) final;
        bool onMessageE1ACSMsgPermitRsp(const Ella::E1ACSMsgPermitRsp& data, int32 siteWorkerID, uint32 requestNumber) final;
        bool onMessageE1ACSMsgPermitReturnRsp(const Ella::E1ACSMsgPermitReturnRsp& data, int32 siteWorkerID, uint32 requestNumber) final;
        bool onMessageE1ACSMsgHeldPermitsRsp(const Ella::E1ACSMsgHeldPermitsRsp& data, int32 siteWorkerID, uint32 requestNumber) final;
    protected:
        virtual bool implCurrentResourceIDs(std::vector<int32>* resourceIDs) const = 0;  //  false if not known yet.
        virtual void implOnPermitResult(const std::vector<int32>& resourceIDs, int32 result) {}  //  result of E1ACSMsgPermitRsp.
    protected:
        B1RedisDirectClient* initializeRedisClient(B1RedisDirectClientMessageListener* messageListener) override;
        bool implStart() override;
        bool implWorking() override;
        void implStop() override;
    protected:
        std::shared_ptr<const SeraLayout> layout() const;
        int32 epoch() const;
        bool requestPermits(std::vector<int32>&& resourceIDs);          //  false if a request is waiting or not sent.
        void returnPermitsExcept(const std::vector<int32>& keptResourceIDs);
    public:
        std::map<int32, int32> heldPermits() const;
    };
}   //  !Sera

#endif  // !_ACSBASE_BASE_AUTONOMOUS_CONTROL_SERVICE_H
