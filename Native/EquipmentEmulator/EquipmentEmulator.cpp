//
// EquipmentEmulator.cpp
//
// Library: EquipmentEmulator
// Package: EquipmentEmulator
// Module:  EquipmentEmulator
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "pch.h"
#include "EmulatorOperator.h"
#include "EquipmentEmulator.h"
#include "EquipmentEmulatorServer.h"

#include <B1Base/B1SystemUtil.h>
#include <B1Base/B1Thread.h>
#include <B1Redic/B1RedisDirectClient.h>

#include <E1Base/E1ConfFileReader.h>
#include <E1Base/E1Consts.h>
#include <E1Base/E1ProductIdentifier.h>
#include <E1Service/E1RegisteredWorker.h>
#include <E1Service/E1RegistrationList.h>

#include <SeraBase/SeraConsts.h>
#include <SeraBase/SeraLayout.h>
#include <SeraBase/SeraLocation.h>
#include <SeraBase/SeraPoint.h>
#include <SeraBase/SeraPort.h>
#include <SeraBase/SeraProductIdentifier.h>
#include <SeraBase/SeraResource.h>
#include <SeraBase/SeraResourceEntry.h>
#include <SeraBase/SeraServiceFileName.h>
#include <SeraEmulation/OHTEmulator.h>
#include <SeraEmulation/PortEmulator.h>
#include <SeraOHT/SeraOHTACSMsgE84SignalNtf.h>
#include <SeraOHT/SeraOHTACSMsgMoveNtf.h>
#include <SeraOHT/SeraOHTEmulMsgVehicleStateNtf.h>
#include <SeraOHT/SeraOHTMessageAnalyzer.h>

#include <signal.h>
#include <stdio.h>

using namespace Ella;
using namespace Sera;

static std::atomic<bool> g_stop(false);

static void signalHandler(int signo)
{
    g_stop = true;
}

EquipmentEmulator::EquipmentEmulator()
    : E1BaseServerSessionMessageListener()
    , SeraOHTMessageAnalyzerListener()
    , _layout()
    , _workers()
    , _redisPids()
    , _processes()
    , _ohtEmulator()
    , _portEmulator()
    , _analyzer()
    , _server()
    , _running(false)
    , _stateThread()
{
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
#if !defined(_WIN32)
    signal(SIGCHLD, SIG_IGN);
#endif
}

EquipmentEmulator::~EquipmentEmulator()
{
}

std::shared_ptr<SeraLayout> EquipmentEmulator::createLayout()
{
    //  loop L1 ~ L6, parking spur L6 -> L11 -> L12 -> L13 -> L3 (merge at L3), ports P01 ~ P04 on both sides of the merge.
    auto layout = std::make_shared<SeraLayout>();
    layout->setVersion(1);
    auto addLocation = [&layout](int32 locationID, int32 length, std::vector<int32>&& nextLocationIDs, int32 x, int32 y) {
        SeraLocation location;
        location.setLocationID(locationID);
        location.setLength(length);
        location.setNextLocationIDs(std::move(nextLocationIDs));
        SeraPoint point;
        point.setX(x);
        point.setY(y);
        location.addPoint(std::move(point));
        layout->addLocation(std::move(location));
    };
    addLocation(1, 2000, { 2 }, 0, 0);
    addLocation(2, 2000, { 3 }, 2000, 0);
    addLocation(3, 2000, { 4 }, 4000, 0);
    addLocation(4, 2000, { 5 }, 6000, 0);
    addLocation(5, 2000, { 6 }, 6000, 2000);
    addLocation(6, 2000, { 1, 11 }, 0, 2000);
    addLocation(11, 1000, { 12 }, 1000, -1000);
    addLocation(12, 1000, { 13 }, 2000, -1000);
    addLocation(13, 1000, { 3 }, 3000, -1000);
    {
        SeraResource parking;
        parking.setResourceID(100);
        parking.setCapacity(3);
        parking.setParking(true);
        parking.setLocationIDs({ 11, 12, 13 });
        layout->addResource(std::move(parking));
    }
    {
        SeraResource merge;
        merge.setResourceID(200);
        merge.setCapacity(1);
        merge.setLocationIDs({ 3 });
        for (int32 requestLocationID : { 2, 13 }) {
            SeraResourceEntry entry;
            entry.setRequestLocationID(requestLocationID);
            entry.setStopLimitLocationID(requestLocationID);
            merge.addEntry(std::move(entry));
        }
        layout->addResource(std::move(merge));
    }
    const std::pair<const char*, int32> ports[] = { { "P01", 4 }, { "P02", 1 }, { "P03", 5 }, { "P04", 2 } };
    int32 portID = 1;
    for (const auto& p : ports) {
        SeraPort port;
        port.setPortID(portID++);
        port.setPortName(p.first);
        port.setLocationID(p.second);
        layout->addPort(std::move(port));
    }
    return layout;
}

auto EquipmentEmulator::createWorkers() -> std::vector<EmulatorWorker>
{
    std::vector<EmulatorWorker> workers;
    auto add = [&workers](int32 siteWorkerID, int32 type, int32 controllerType, int32 startLocationID, std::vector<const B1String*>&& serviceFileNames) {
        EmulatorWorker worker;
        worker._siteWorkerID = siteWorkerID;
        worker._workerID = B1String::formatAs("%032d", siteWorkerID);
        worker._type = type;
        worker._controllerType = controllerType;
        worker._startLocationID = startLocationID;
        worker._serviceFileNames = std::move(serviceFileNames);
        workers.push_back(std::move(worker));
    };
    using namespace SeraServiceFileName;
    add(CONSTS_SERVER_SITE_WORKER_ID, E1ProductIdentifier::TYPE_UNKNOWN, E1ProductIdentifier::CONTROLLER_TYPE_UNKNOWN, E1Consts::ID_INVALID,
        { &_serviceFileNameFAS, &_serviceFileNameFGS });
    add(10, SeraProductIdentifier::SERA_TYPE_FIXED_WORKER, E1ProductIdentifier::CONTROLLER_TYPE_UNKNOWN, E1Consts::ID_INVALID,
        { &_serviceFileNameOAS, &_serviceFileNameOGS });
    const std::pair<int32, int32> ohts[] = { { 21, 13 }, { 22, 12 }, { 23, 11 } };
    for (const auto& oht : ohts) {
        add(oht.first, SeraProductIdentifier::SERA_TYPE_OHT, SeraProductIdentifier::SERA_CONTROLLER_TYPE_EMUL, oht.second,
            { &_serviceFileNameOAS, &_serviceFileNameOGS, &_serviceFileNameACS });
    }
    return workers;
}

B1String EquipmentEmulator::redisFileName()
{
#if defined(_WIN32)
    return "redis-server-for-emul.exe";
#else
    return "redis-server-for-emul";
#endif
}

int32 EquipmentEmulator::adminPort(int32 siteWorkerID)
{
    return CONSTS_ADMIN_PORT_BEGIN + siteWorkerID;
}

B1String EquipmentEmulator::workerDirectory(int32 siteWorkerID)
{
    return B1String::formatAs("%s/EmulatorWorkers/%d", B1SystemUtil::getCurrentDirectory().cString(), siteWorkerID);
}

B1String EquipmentEmulator::configDirectory(int32 siteWorkerID)
{
    return workerDirectory(siteWorkerID) + "/config";
}

bool EquipmentEmulator::prepareWorker(const EmulatorWorker& worker)
{
    B1SystemUtil::createDirectory(B1SystemUtil::getCurrentDirectory() + "/EmulatorWorkers");
    B1SystemUtil::createDirectory(workerDirectory(worker._siteWorkerID));
    E1ConfFileReader config;
    config.setConfigDirectory(configDirectory(worker._siteWorkerID));
    config.setLogPath(workerDirectory(worker._siteWorkerID) + "/appLog");
    config.setServerAddress("127.0.0.1");
    config.setAdminPort(adminPort(worker._siteWorkerID));
    if (config.saveDefault() != true) {
        B1LOG("save config failed: path[%s]", config.configFilePath().cString());
        return false;
    }
    FILE* fp = fopen(config.workerIDFilePath().cString(), "wb");
    if (nullptr == fp) {
        B1LOG("write worker_id failed: path[%s]", config.workerIDFilePath().cString());
        return false;
    }
    fwrite(worker._workerID.cString(), 1, worker._workerID.length(), fp);
    fclose(fp);
    return true;
}

bool EquipmentEmulator::runRedis(int32 siteWorkerID)
{
    std::vector<B1String> args(4);
    args[0] = "--port";
    args[1].format("%d", adminPort(siteWorkerID));
    args[2] = "--save";
    args[3] = "";
    int pid = 0;
    if (B1SystemUtil::createProcessArgs(B1SystemUtil::getCurrentDirectory() + "/REDIS/" + redisFileName(), args, &pid) != 0) {
        return false;
    }
    _redisPids.push_back(pid);
    return true;
}

bool EquipmentEmulator::writeAdministrationData(const EmulatorWorker& worker)
{
    B1RedisDirectClient client(nullptr);
    bool connected = false;
    for (int32 i = 0; i < 20 && g_stop != true; ++i) {
        if (client.initialize("127.0.0.1", static_cast<uint16>(adminPort(worker._siteWorkerID)), 0, false)) {
            connected = true;
            break;
        }
        B1Thread::sleep(500);
    }
    if (connected != true) {
        B1LOG("unable to connect to redis: port[%d]", adminPort(worker._siteWorkerID));
        return false;
    }
    std::map<B1String, B1String> productInfo;
    productInfo["Site"] = B1String::formatAs("%d", SeraProductIdentifier::SERA_SITE_EMUL);
    productInfo["Type"] = B1String::formatAs("%d", worker._type);
    productInfo["ControllerType"] = B1String::formatAs("%d", worker._controllerType);
    productInfo["SiteWorkerID"] = B1String::formatAs("%d", worker._siteWorkerID);
    productInfo["TimeZone"] = "Asia/Seoul";
    bool result = client.hmset(E1ProductIdentifier::productInfoKey(), productInfo, true);
    if (result && CONSTS_SERVER_SITE_WORKER_ID == worker._siteWorkerID) {
        E1RegistrationList registrationList;
        registrationList.setVersion(1);
        registrationList.setSite(SeraProductIdentifier::SERA_SITE_EMUL);
        registrationList.setTimeZone("Asia/Seoul");
        for (const auto& w : _workers) {
            if (CONSTS_SERVER_SITE_WORKER_ID == w._siteWorkerID) {
                continue;
            }
            E1RegisteredWorker registeredWorker;
            registeredWorker.setSiteWorkerID(w._siteWorkerID);
            registeredWorker.setWorkerID(w._workerID.copy());
            registeredWorker.setIP("127.0.0.1");
            registeredWorker.setType(w._type);
            registeredWorker.setControllerType(w._controllerType);
            registeredWorker.setWithdrawn(false);
            registrationList.addWorker(std::move(registeredWorker));
        }
        result = registrationList.writeToRedisNow(&client) && _layout->writeToRedisNow(&client);
    }
    client.finalize();
    return result;
}

bool EquipmentEmulator::startWorld()
{
    _ohtEmulator = std::make_shared<OHTEmulator>();
    if (_ohtEmulator->start(_layout, CONSTS_OHT_SPEED) != true) {
        return false;
    }
    _portEmulator = std::make_shared<PortEmulator>();
    if (_portEmulator->start(_layout, CONSTS_E84_TIMEOUT) != true) {
        return false;
    }
    _portEmulator->setCarrierPresent(1, true);
    _portEmulator->setCarrierPresent(3, true);
    _analyzer = std::make_shared<SeraOHTMessageAnalyzer>(static_cast<SeraOHTMessageAnalyzerListener*>(this));
    if (_analyzer->initialize() != true) {
        return false;
    }
    _server = std::make_shared<EquipmentEmulatorServer>(CONSTS_MAX_ALIVE_COUNT, CONSTS_ALIVE_INTERVAL, this, static_cast<E1BaseServerSessionMessageListener*>(this));
    if (_server->initialize(SeraConsts::PORT_EQUIPMENT_EMULATOR) != true) {
        B1LOG("initialize server failed: port[%d]", SeraConsts::PORT_EQUIPMENT_EMULATOR);
        return false;
    }
    _running = true;
    _stateThread = std::thread([this] {
        while (_running) {
            sendVehicleStates();
            B1Thread::sleep(CONSTS_STATE_INTERVAL);
        }
    });
    return true;
}

void EquipmentEmulator::stopWorld()
{
    _running = false;
    if (_stateThread.joinable()) {
        _stateThread.join();
    }
    if (_server) {
        _server->finalize();
        _server.reset();
    }
    if (_analyzer) {
        _analyzer->finalize();
        _analyzer.reset();
    }
    if (_portEmulator) {
        _portEmulator->stop();
        _portEmulator.reset();
    }
    if (_ohtEmulator) {
        _ohtEmulator->stop();
        _ohtEmulator.reset();
    }
}

void EquipmentEmulator::sendVehicleStates()
{
    for (const auto& vehiclePair : _ohtEmulator->vehicles()) {
        const int32 siteWorkerID = vehiclePair.first;
        const auto& vehicle = vehiclePair.second;
        if (_server->containsSiteWorkerID(siteWorkerID) != true) {
            continue;
        }
        SeraOHTEmulMsgVehicleStateNtf message;
        message.setLocationID(vehicle._locationID);
        message.setNextLocationID(vehicle._nextLocationID);
        message.setFrontSensor(vehicle._frontSensor);
        std::vector<bool> signals;
        if (E1Consts::isValidID(vehicle._nextLocationID) != true && _portEmulator->e84Signals(vehicle._locationID, &signals)) {
            int32 bits = 0;
            for (size_t i = 0; i < signals.size(); ++i) {
                if (signals[i]) {
                    bits |= (1 << i);
                }
            }
            message.setPortFound(true);
            message.setE84Signals(bits);
        }
        _server->sendMessage(siteWorkerID, message);
    }
}

int EquipmentEmulator::runService(const ServiceProcess& process)
{
    const B1String path = B1SystemUtil::getCurrentDirectory() + "/" + process._fileName;
    int pid = 0;
    const uint32 result = process._configDirectory.isEmpty() ? B1SystemUtil::createProcess(path, &pid) : B1SystemUtil::createProcessArg(path, process._configDirectory, &pid);
    if (result != 0) {
        B1LOG("unable to run: path[%s], config[%s]", path.cString(), process._configDirectory.cString());
        return 0;
    }
    B1LOG("started: path[%s], config[%s], pid[%d]", path.cString(), process._configDirectory.cString(), pid);
    return pid;
}

bool EquipmentEmulator::runAllServices()
{
    for (const auto& worker : _workers) {
        for (const B1String* fileName : worker._serviceFileNames) {
            ServiceProcess process;
            process._fileName = fileName->copy();
            process._configDirectory = configDirectory(worker._siteWorkerID);
            process._pid = 0;
            _processes.push_back(std::move(process));
        }
    }
    ServiceProcess host;
    host._fileName = SeraServiceFileName::_serviceFileNameHostEmulator.copy();
    host._pid = 0;
    _processes.push_back(std::move(host));
    for (auto& process : _processes) {
        process._pid = runService(process);
        if (0 == process._pid) {
            return false;
        }
    }
    return true;
}

void EquipmentEmulator::monitorServices()
{
    for (auto& process : _processes) {
        if (g_stop) {
            return;
        }
        if (B1SystemUtil::isProcessRunning(process._pid) != true) {
            B1LOG("not running -> restart: file[%s], config[%s]", process._fileName.cString(), process._configDirectory.cString());
            const int pid = runService(process);
            if (pid > 0) {
                process._pid = pid;
            }
        }
    }
}

void EquipmentEmulator::printState() const
{
    B1String line("vehicles:");
    for (const auto& vehiclePair : _ohtEmulator->vehicles()) {
        line.appendf(" OHT%d[L%d", vehiclePair.first, vehiclePair.second._locationID);
        if (E1Consts::isValidID(vehiclePair.second._nextLocationID)) {
            line.appendf("->L%d", vehiclePair.second._nextLocationID);
        }
        line.append("]");
    }
    line.append(" | carriers:");
    for (const auto& port : _layout->ports()) {
        if (_portEmulator->isCarrierPresent(port.portID())) {
            line.appendf(" %s", port.portName().cString());
        }
    }
    printf("%s\n", line.cString());
    fflush(stdout);
}

void EquipmentEmulator::killAll()
{
    using namespace SeraServiceFileName;
    const B1String redis = redisFileName();
    for (const B1String* fileName : { &_serviceFileNameHostEmulator, &_serviceFileNameACS, &_serviceFileNameOGS, &_serviceFileNameOAS,
                                      &_serviceFileNameFGS, &_serviceFileNameFAS, &redis }) {
        for (int32 i = 0; i < 100 && B1SystemUtil::isProcessRunning(*fileName); ++i) {
            B1SystemUtil::terminateProcess(*fileName);
        }
    }
}

void EquipmentEmulator::onRecvServerDataTextMessage(int32 siteWorkerID, B1String&& message)
{
    _analyzer->analyzeMessage(message, siteWorkerID);
}

bool EquipmentEmulator::onMessageSeraOHTACSMsgMoveNtf(const SeraOHTACSMsgMoveNtf& data, int32 siteWorkerID, uint32 requestNumber)
{
    _ohtEmulator->moveTo(siteWorkerID, data.nextLocationID());
    return true;
}

bool EquipmentEmulator::onMessageSeraOHTACSMsgE84SignalNtf(const SeraOHTACSMsgE84SignalNtf& data, int32 siteWorkerID, uint32 requestNumber)
{
    if (data.signal() < 0 || data.signal() >= B1E84SignalSequence::SIGNAL_COUNTS) {
        return true;
    }
    OHTEmulator::VehicleState vehicle;
    if (_ohtEmulator->vehicleState(siteWorkerID, &vehicle) && E1Consts::isValidID(vehicle._nextLocationID) != true) {
        _portEmulator->setE84Signal(vehicle._locationID, static_cast<B1E84SignalSequence::SIGNAL>(data.signal()), data.on());
    }
    return true;
}

void EquipmentEmulator::onVehicleConnected(int32 siteWorkerID)
{
    for (const auto& worker : _workers) {
        if (worker._siteWorkerID == siteWorkerID && E1Consts::isValidID(worker._startLocationID)) {
            if (_ohtEmulator->addVehicle(siteWorkerID, worker._startLocationID)) {
                B1LOG("vehicle added: site_worker_id[%d], location_id[%d]", siteWorkerID, worker._startLocationID);
            }
            return;
        }
    }
    B1LOG("unknown vehicle: site_worker_id[%d]", siteWorkerID);
}

void EquipmentEmulator::run()
{
    printf("checking previous process still alive...\n");
    killAll();
    _layout = createLayout();
    _workers = createWorkers();
    if (B1SystemUtil::isFileExist(B1SystemUtil::getCurrentDirectory() + "/REDIS/" + redisFileName()) != true) {
        printf("redis not found: %s/REDIS/%s\n", B1SystemUtil::getCurrentDirectory().cString(), redisFileName().cString());
        return;
    }
    bool ready = true;
    for (const auto& worker : _workers) {
        if (prepareWorker(worker) != true || runRedis(worker._siteWorkerID) != true) {
            printf("unable to prepare worker[%d]\n", worker._siteWorkerID);
            ready = false;
            break;
        }
    }
    for (const auto& worker : _workers) {
        if (ready != true) {
            break;
        }
        if (writeAdministrationData(worker) != true) {
            printf("unable to write administration data: worker[%d]\n", worker._siteWorkerID);
            ready = false;
        }
    }
    if (ready && startWorld() != true) {
        printf("unable to start the rail world\n");
        ready = false;
    }
    if (ready && runAllServices() != true) {
        printf("unable to run services\n");
        ready = false;
    }
    if (ready) {
        printf("running. Ctrl+C to stop.\n");
        fflush(stdout);
        int32 count = 0;
        _operator = std::make_shared<EmulatorOperator>(adminPort(CONSTS_SERVER_SITE_WORKER_ID), CONSTS_ADMIN_PORT_BEGIN);
        while (g_stop != true) {
            B1Thread::sleep(CONSTS_MONITOR_INTERVAL);
            monitorServices();
            _operator->process();
            if (0 == ++count % CONSTS_PRINT_INTERVAL) {
                printState();
            }
        }
    }
    printf("stopping...\n");
    if (_operator) {
        _operator->stop();
        _operator.reset();
    }
    for (auto itr = _processes.rbegin(); itr != _processes.rend(); ++itr) {
        if (itr->_pid > 0) {
            B1SystemUtil::terminateProcess(itr->_pid);
        }
    }
    _processes.clear();
    stopWorld();
    for (int pid : _redisPids) {
        B1SystemUtil::terminateProcess(pid);
    }
    _redisPids.clear();
    killAll();
}
