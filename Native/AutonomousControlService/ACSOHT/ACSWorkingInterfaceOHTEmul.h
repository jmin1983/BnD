//
// ACSWorkingInterfaceOHTEmul.h
//
// Library: ACSOHT
// Package: AutonomousControlService
// Module:  ACSOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _ACSOHT_ACS_WORKING_INTERFACE_OHT_EMUL_H
#define _ACSOHT_ACS_WORKING_INTERFACE_OHT_EMUL_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <ACSWorkingInterfaceOHT.h>

#include <B1Base/B1Lock.h>

#include <E1Network/E1BaseClientSessionMessageListener.h>

#include <SeraOHT/SeraOHTMessageAnalyzerListener.h>

namespace Sera {
    class EquipmentEmulatorClient;
    class SeraOHTMessageAnalyzer;
    //  TCP to EquipmentEmulator. the state is the latest one sent by EquipmentEmulator.
    //  active E84 signals are written only by this side, so they are kept here.
    class ACSWorkingInterfaceOHTEmul : public ACSWorkingInterfaceOHT
                                     , protected Ella::E1BaseClientSessionMessageListener
                                     , protected SeraOHTMessageAnalyzerListener {
    public:
        ACSWorkingInterfaceOHTEmul(B1String&& emulatorAddress, int32 siteWorkerID, B1String&& workerID, int32 buildNum);
        virtual ~ACSWorkingInterfaceOHTEmul();
    private:
        enum CONSTS {
            CONSTS_HANDLE_ID = 1,
            CONSTS_MAX_ALIVE_COUNT = 3,
            CONSTS_ALIVE_INTERVAL = 1000,
            CONSTS_MOVE_WAITING_TIME = 300,
        };
        const B1String _emulatorAddress;
        const int32 _siteWorkerID;
        const B1String _workerID;
        const int32 _buildNum;
        std::shared_ptr<EquipmentEmulatorClient> _client;
        std::shared_ptr<SeraOHTMessageAnalyzer> _analyzer;
        mutable B1Lock _lock;
        bool _stateReceived;
        int32 _locationID;
        int32 _nextLocationID;
        bool _frontSensor;
        bool _portFound;
        int32 _e84Signals;
        int32 _activeE84Signals;
        uint64 _moveSentTick;
    private:
        static bool isActiveSignal(int32 signal);
        bool isMovingNoLock() const;
    protected:
        void onClientSessionDisconnected(int32 handleID) final;
        void onRecvClientDataTextMessage(int32 handleID, int32 siteWorkerID, B1String&& message) final;
        bool onMessageSeraOHTEmulMsgVehicleStateNtf(const SeraOHTEmulMsgVehicleStateNtf& data, int32 siteWorkerID, uint32 requestNumber) final;
    public:
        bool initialize() final;
        void finalize() final;
        bool state(State* state) const final;
        bool moveTo(int32 nextLocationID) final;
        bool e84Signals(std::vector<bool>* signals) const final;
        bool setE84Signal(BnD::B1E84SignalSequence::SIGNAL signal, bool on) final;
    };
}   //  !Sera

#endif  // !_ACSOHT_ACS_WORKING_INTERFACE_OHT_EMUL_H
