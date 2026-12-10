//
// OHTOnboardGatewayService.h
//
// Library: OGSOHT
// Package: OnboardGatewayService
// Module:  OGSOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _OGSOHT_OHT_ONBOARD_GATEWAY_SERVICE_H
#define _OGSOHT_OHT_ONBOARD_GATEWAY_SERVICE_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1Lock.h>

#include <BaseOnboardGatewayService.h>

#include <SeraOHT/SeraOHTMessageAnalyzerListener.h>

#include <map>
#include <memory>

namespace Sera {
    class SeraOHTMessageAnalyzer;
    //  OGS of the OHT product (basic operation): the transfer command from FGS goes to ACS, the response of ACS back to FGS.
    class OHTOnboardGatewayService : public BaseOnboardGatewayService
                                   , protected SeraOHTMessageAnalyzerListener {
    public:
        OHTOnboardGatewayService(std::shared_ptr<Ella::E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName,
                                 B1String&& serverAddress, int32 adminPort);
        virtual ~OHTOnboardGatewayService();
    private:
        std::shared_ptr<SeraOHTMessageAnalyzer> _analyzer;
        B1Lock _transferLock;
        std::map<B1String, uint32> _transferRequests;   //  map<command_id, request_number of FGS>
    private:
        bool onMessageSeraOHTFGSMsgTransferReq(const SeraOHTFGSMsgTransferReq& data, int32 siteWorkerID, uint32 requestNumber) final;
        bool onMessageSeraOHTFGSMsgTransferRsp(const SeraOHTFGSMsgTransferRsp& data, int32 siteWorkerID, uint32 requestNumber) final;
    protected:
        void implOnRecvServerMessage(const B1String& message, uint32 requestNumber) override;
        void implOnRecvLocalMessage(const B1String& message) override;
        bool implStart() override;
        void implStop() override;
    };
}   //  !Sera

#endif  // !_OGSOHT_OHT_ONBOARD_GATEWAY_SERVICE_H
