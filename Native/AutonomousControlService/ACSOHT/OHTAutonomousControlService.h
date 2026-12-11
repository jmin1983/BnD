//
// OHTAutonomousControlService.h
//
// Library: ACSOHT
// Package: AutonomousControlService
// Module:  ACSOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _ACSOHT_OHT_AUTONOMOUS_CONTROL_SERVICE_H
#define _ACSOHT_OHT_AUTONOMOUS_CONTROL_SERVICE_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1Lock.h>
#include <B1PIO/B1E84SignalSequence.h>

#include <BaseAutonomousControlService.h>

#include <SeraOHT/SeraOHTMessageAnalyzerListener.h>
#include <SeraOHT/SeraOHTState.h>

#include <atomic>
#include <map>
#include <memory>
#include <vector>

namespace Sera {
    class ACSWorkingInterfaceOHT;
    class SeraLayout;
    class SeraOHTFGSMsgTransferReq;
    class SeraOHTMessageAnalyzer;
    //  ACS of OHT (basic operation): drives Location by Location to a destination with permits of the active leader (W1).
    //  a permit is requested before entering a Location of a resource not held, and returned after leaving all Locations of the resource.
    //  transfer: source port -> acquire (E84 unload sequence) -> dest port -> deposit (E84 load sequence), each step published as a transfer event.
    //  without a transfer, goes to the nearest Parking resource (the next one if it is full).
    //  the OHT state is written to the local AS and published when it changes.
    class OHTAutonomousControlService : public BaseAutonomousControlService
                                      , protected SeraOHTMessageAnalyzerListener {
    public:
        OHTAutonomousControlService(std::shared_ptr<Ella::E1ProductIdentifier> productIdentifier, int32 version, B1String&& buildDate, B1String&& systemName,
                                    int32 adminPort, std::shared_ptr<ACSWorkingInterfaceOHT> workingInterface);
        virtual ~OHTAutonomousControlService();
    private:
        enum CONSTS {
            CONSTS_E84_TIMEOUT = 2 * 1000,
            CONSTS_E84_TRANSFER_TIMEOUT = 60 * 1000,    //  TP3, TP4
            CONSTS_E84_IN_PROGRESS = -1,
            CONSTS_PARKING_FULL_INTERVAL = 10 * 1000,
        };
    public:
        enum ALARM {
            ALARM_TRANSFER_FAILED = 1,  //  reason: TRANSFER_RESULT of the transfer event.
        };
    private:
        std::shared_ptr<ACSWorkingInterfaceOHT> _workingInterface;
        std::shared_ptr<SeraOHTMessageAnalyzer> _productAnalyzer;
        mutable B1Lock _driveLock;
        int32 _destinationLocationID;
        int32 _parkingResourceID;               //  the Parking resource the destination is in. -1 if not going to park.
        std::map<int32, uint64> _fullParkingTicks;   //  map<resource_id, tick until which the Parking resource is skipped>
        bool _transferFailed;                   //  out of service until the alarm is cleared.
        bool _taskRecoveryChecked;              //  no transfer is accepted before Task Recovery is checked.
        B1String _transferCommandID;
        B1String _transferCarrierID;
        int32 _transferSourcePortID;
        int32 _transferDestPortID;
        int32 _transferStep;    //  the last published step. 0 if no transfer.
        B1String _finishedCommandID;            //  the last completed transfer: the same request is answered with its completed event again.
        B1String _finishedCarrierID;
        int32 _finishedResult;
        bool _carrierOnBoard;
        bool _e84Started;
        B1E84SignalSequence _e84Sequence;
        SeraOHTState _publishedState;
        std::atomic<bool> _republishRequested;
    private:
        void drive();
        void park(int32 locationID, const SeraLayout& layout);
        void processTransfer();
        void startE84();
        int32 runE84(bool isLoadingSequence);   //  CONSTS_E84_IN_PROGRESS, or TRANSFER_RESULT when finished.
        bool setE84Signal(B1E84SignalSequence::SIGNAL signal, bool on);  //  to the port and the local copy of the signals.
        void turnOffE84Signals();
        void finishTransfer(int32 result, int32 locationID);
        void publishTransferEvent(int32 step, int32 result, int32 portID, int32 locationID);
        void republishTransferCompleted(int32 locationID);
        void writeTaskRecovery(int32 step, int32 result);
        void recoverTask();
        void publishOHTState();
    private:
        bool onMessageSeraOHTFGSMsgTransferReq(const SeraOHTFGSMsgTransferReq& data, int32 siteWorkerID, uint32 requestNumber) final;
    protected:
        bool implCurrentResourceIDs(std::vector<int32>* resourceIDs) const final;
        void implOnPermitResult(const std::vector<int32>& resourceIDs, int32 result) final;
        bool implOnAlarmClearReq(int32 code, int64 serialNumber) final;
        void implRepublish() final;
        void implOnRecvMessagePublish(const B1String& channel, const B1String& message) override;
        bool implStart() override;
        bool implWorking() override;
        void implStop() override;
    public:
        bool moveTo(int32 destinationLocationID);
        int32 destinationLocationID() const;
        int32 transfer(const SeraOHTFGSMsgTransferReq& req);    //  return the result of SeraOHTFGSMsgTransferRsp.
        int32 transferStep() const;
        bool isCarrierOnBoard() const;
    };
}   //  !Sera

#endif  // !_ACSOHT_OHT_AUTONOMOUS_CONTROL_SERVICE_H
