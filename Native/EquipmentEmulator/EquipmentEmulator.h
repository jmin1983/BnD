//
// EquipmentEmulator.h
//
// Library: EquipmentEmulator
// Package: EquipmentEmulator
// Module:  EquipmentEmulator
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _EQUIPMENT_EMULATOR_H
#define _EQUIPMENT_EMULATOR_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Network/E1BaseServerSessionMessageListener.h>

#include <SeraOHT/SeraOHTMessageAnalyzerListener.h>

#include <atomic>
#include <map>
#include <memory>
#include <set>
#include <thread>
#include <vector>

namespace Sera {
    class EmulatorOperator;
    class EquipmentEmulatorServer;
    class OHTEmulator;
    class PortEmulator;
    class SeraLayout;
    class SeraOHTMessageAnalyzer;
    //  same as Singal EquipmentEmulator: runs everything of the emulator on one PC.
    //  every Worker has its own AS(redis) and config directory. Worker to Worker connections all use 127.0.0.1 (no Worker runs the same server port twice).
    //  the rail world(OHTEmulator) and the ports(PortEmulator) run here, and ACS EMUL connects by TCP.
    class EquipmentEmulator : protected Ella::E1BaseServerSessionMessageListener
                            , protected SeraOHTMessageAnalyzerListener {
    public:
        EquipmentEmulator();
        virtual ~EquipmentEmulator();
    private:
        enum CONSTS {
            CONSTS_SERVER_SITE_WORKER_ID = 1,
            CONSTS_ADMIN_PORT_BEGIN = 6400,     //  AdminPort = CONSTS_ADMIN_PORT_BEGIN + SiteWorkerID.
            CONSTS_OHT_SPEED = 1000,            //  mm/s
            CONSTS_E84_TIMEOUT = 10000,
            CONSTS_STATE_INTERVAL = 50,
            CONSTS_MONITOR_INTERVAL = 1000,
            CONSTS_PRINT_INTERVAL = 5,          //  counts of monitor interval.
            CONSTS_MAX_ALIVE_COUNT = 3,
            CONSTS_ALIVE_INTERVAL = 1000,
        };
        struct EmulatorWorker {
            int32 _siteWorkerID;
            B1String _workerID;
            int32 _type;
            int32 _controllerType;
            int32 _startLocationID;
            std::vector<const B1String*> _serviceFileNames;
        };
        struct ServiceProcess {
            B1String _fileName;
            B1String _configDirectory;
            int _pid;
        };
        std::shared_ptr<SeraLayout> _layout;
        std::vector<EmulatorWorker> _workers;   //  the server first.
        std::vector<int> _redisPids;
        std::vector<ServiceProcess> _processes;
        std::shared_ptr<OHTEmulator> _ohtEmulator;
        std::shared_ptr<PortEmulator> _portEmulator;
        std::shared_ptr<SeraOHTMessageAnalyzer> _analyzer;
        std::shared_ptr<EquipmentEmulatorServer> _server;
        std::shared_ptr<EmulatorOperator> _operator;
        std::atomic<bool> _running;
        std::thread _stateThread;
    private:
        static std::shared_ptr<SeraLayout> createLayout();
        static std::vector<EmulatorWorker> createWorkers();
        static B1String redisFileName();
        static int32 adminPort(int32 siteWorkerID);
        static B1String workerDirectory(int32 siteWorkerID);
        static B1String configDirectory(int32 siteWorkerID);
        bool prepareWorker(const EmulatorWorker& worker);
        bool runRedis(int32 siteWorkerID);
        bool writeAdministrationData(const EmulatorWorker& worker);
        bool startWorld();
        void stopWorld();
        void sendVehicleStates();
        int runService(const ServiceProcess& process);
        bool runAllServices();
        void monitorServices();
        void printState() const;
        void killAll();
    protected:
        void onRecvServerDataTextMessage(int32 siteWorkerID, B1String&& message) final;
        bool onMessageSeraOHTACSMsgMoveNtf(const SeraOHTACSMsgMoveNtf& data, int32 siteWorkerID, uint32 requestNumber) final;
        bool onMessageSeraOHTACSMsgE84SignalNtf(const SeraOHTACSMsgE84SignalNtf& data, int32 siteWorkerID, uint32 requestNumber) final;
    public:
        void onVehicleConnected(int32 siteWorkerID);
        void run();
    };
}   //  !Sera

#endif  // !_EQUIPMENT_EMULATOR_H
