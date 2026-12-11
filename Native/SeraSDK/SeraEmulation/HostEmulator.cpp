//
// HostEmulator.cpp
//
// Library: SeraEmulation
// Package: SeraSDK
// Module:  SeraEmulation
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "SeraEmulation.h"
#include "HostEmulator.h"

#include <B1GEM/B1GEMAlarmRepository.h>
#include <B1GEM/B1GEMDataManager.h>
#include <B1GEM/B1GEMDataRepository.h>
#include <B1GEM/B1GEMEventRepository.h>
#include <B1GEM/B1GEMVariableRepository.h>
#include <B1SECS2/B1SECS2Data.h>
#include <B1SEM/B1AMHSClient.h>
#include <B1SEM/B1AMHSClientSession.h>

#include <E1Base/E1Consts.h>

#include <GEMDataOHTStandard/OHTAMHSDataDictionaryStandard.h>

using namespace Sera;

namespace {
    enum CONSTS {
        CONSTS_TRANSFER_REPORT_ID = 1,
    };
    const OHT_STANDARD::VID TRANSFER_REPORT_VIDS[] = {
        OHT_STANDARD::VID_COMMAND_ID, OHT_STANDARD::VID_VEHICLE_ID, OHT_STANDARD::VID_CARRIER_LOC, OHT_STANDARD::VID_RESULT_CODE,
    };
    const OHT_STANDARD::CEID TRANSFER_REPORT_CEIDS[] = {
        OHT_STANDARD::CEID_TRANSFER_COMPLETED, OHT_STANDARD::CEID_TRANSFER_INITIATED, OHT_STANDARD::CEID_TRANSFERRING,
        OHT_STANDARD::CEID_CARRIER_INSTALLED, OHT_STANDARD::CEID_CARRIER_REMOVED,
        OHT_STANDARD::CEID_VEHICLE_ARRIVED, OHT_STANDARD::CEID_VEHICLE_ACQUIRE_STARTED, OHT_STANDARD::CEID_VEHICLE_ACQUIRE_COMPLETED,
        OHT_STANDARD::CEID_VEHICLE_ASSIGNED, OHT_STANDARD::CEID_VEHICLE_DEPARTED, OHT_STANDARD::CEID_VEHICLE_DEPOSIT_STARTED,
        OHT_STANDARD::CEID_VEHICLE_DEPOSIT_COMPLETED, OHT_STANDARD::CEID_VEHICLE_UNASSIGNED,
    };

    class HostDataRepository : public B1GEMDataRepository {
    protected:
        std::shared_ptr<B1GEMAlarmRepository> createAlarmRepository(const B1SECS2DataManager* secs2DataManager) final
        {
            auto repository = std::make_shared<B1GEMAlarmRepository>();
            repository->initialize(std::map<B1SECS2DataALID, std::pair<B1GEMAlarm, B1GEMAlarm> >());
            return repository;
        }
        std::shared_ptr<B1GEMEventRepository> createEventRepository(const B1SECS2DataManager* secs2DataManager) final
        {
            auto repository = std::make_shared<B1GEMEventRepository>();
            repository->initialize(std::set<B1GEMEvent>());
            return repository;
        }
        std::shared_ptr<B1GEMVariableRepository> createVariableRepository(const B1SECS2DataManager* secs2DataManager) final
        {
            auto repository = std::make_shared<B1GEMVariableRepository>();
            repository->initialize(std::map<const B1SECS2DataECID, SPGEMEquipmentConstant>(), std::map<const B1SECS2DataSVID, SPB1GEMStatusVariable>(),
                                   std::map<const B1SECS2DataVID, SPGEMVariable>());
            return repository;
        }
    };

    class HostSession : public B1AMHSClientSession {
    public:
        HostSession(B1ClientSocket* clientSocket, B1BaseClientSessionListener* listener, HostEmulator* owner)
            : B1AMHSClientSession(clientSocket, listener), _owner(owner) {}
    private:
        HostEmulator* _owner;
    private:
        int64 number(const B1SECS2Data* data) const
        {
            int64 value = Ella::E1Consts::ID_INVALID;
            B1GEMDataManager::toNumber(data, &value);
            return value;
        }
        B1SECS2DataDATAID dataID() const { return B1SECS2DataDATAID(gemDataManager()->newDataNumber(B1SECS2DataBase::INDEX_DATAID, 1)); }
        B1SECS2DataRCMD rcmd(const B1String& text) const { return B1SECS2DataRCMD(gemDataManager()->newDataText(B1SECS2DataBase::INDEX_RCMD, text)); }
        void defineTransferReport()
        {
            const B1SECS2DataRPTID rptID(gemDataManager()->newDataNumber(B1SECS2DataBase::INDEX_RPTID, CONSTS_TRANSFER_REPORT_ID));
            std::list<B1SECS2DataVID> vIDs;
            for (auto vID : TRANSFER_REPORT_VIDS) {
                vIDs.push_back(B1SECS2DataVID(gemDataManager()->newDataNumber(B1SECS2DataBase::INDEX_VID, vID)));
            }
            std::map<B1SECS2DataRPTID, std::list<B1SECS2DataVID> > reportData;
            reportData.insert(std::make_pair(rptID, vIDs));
            sendMessageS2F33(dataID(), reportData);
        }
        void linkTransferReport()
        {
            const B1SECS2DataRPTID rptID(gemDataManager()->newDataNumber(B1SECS2DataBase::INDEX_RPTID, CONSTS_TRANSFER_REPORT_ID));
            std::map<B1SECS2DataCEID, std::list<B1SECS2DataRPTID> > linkEventData;
            for (auto ceID : TRANSFER_REPORT_CEIDS) {
                linkEventData.insert(std::make_pair(B1SECS2DataCEID(gemDataManager()->newDataNumber(B1SECS2DataBase::INDEX_CEID, ceID)),
                                                    std::list<B1SECS2DataRPTID>(1, rptID)));
            }
            sendMessageS2F35(dataID(), linkEventData);
        }
    protected:
        std::shared_ptr<B1GEMDataRepository> createDataRepository() final { return std::make_shared<HostDataRepository>(); }
        void onAMHSSelectCompleted() final
        {
            B1LOG("host: selected, send S1F13");
            sendMessageS1F13();
        }
        void onRecvMessageS1F14(const std::vector<uint8>& systemBytes, const B1SECS2DataCOMMACK& commAck, const B1SECS2DataMDLN& mdln, const B1SECS2DataSOFTREV& softRev) final
        {
            B1LOG("host: S1F14 commack[%lld], send S1F17", number(commAck.get()));
            sendMessageS1F17();
        }
        void onRecvMessageS1F18(const std::vector<uint8>& systemBytes, const B1SECS2DataONLACK& onlAck) final
        {
            B1LOG("host: S1F18 onlack[%lld], define the transfer report", number(onlAck.get()));
            defineTransferReport();
        }
        void onRecvMessageS2F34(const std::vector<uint8>& systemBytes, const B1SECS2DataDRACK& drAck) final
        {
            B1LOG("host: S2F34 drack[%lld], link the transfer report", number(drAck.get()));
            linkTransferReport();
        }
        void onRecvMessageS2F36(const std::vector<uint8>& systemBytes, const B1SECS2DataLRACK& lrAck) final
        {
            B1LOG("host: S2F36 lrack[%lld], send RESUME", number(lrAck.get()));
            sendMessageS2F41(rcmd("RESUME"), std::map<B1SECS2DataCPNAME, B1SECS2DataCPVAL>());
        }
        void onRecvMessageS2F42(const std::vector<uint8>& systemBytes, const B1SECS2DataHCACK& hcAck, const std::map<B1SECS2DataCPNAME, B1SECS2DataCPACK>& cps) final
        {
            const int64 value = number(hcAck.get());
            B1LOG("host: S2F42 hcack[%lld]", value);
            if (B1GEMDataHCACK::VALUE_ACKNOWLEDGED_COMMAND_HAS_BEEN_PERFORMED == value || B1GEMDataHCACK::VALUE_REJECTED_ALREADY_IN_DESIRED_CONDITION == value) {
                _owner->setReady();
            }
        }
        void onRecvMessageS2F50(const std::vector<uint8>& systemBytes, const B1SECS2DataHCACK& hcAck, const std::map<B1SECS2DataCPNAME, B1SECS2DataCEPACK>& cps) final
        {
            B1LOG("host: S2F50 hcack[%lld]", number(hcAck.get()));
        }
        void onRecvMessageS6F11(bool wait, const std::vector<uint8>& systemBytes,
                                const B1SECS2DataDATAID dataID, const B1SECS2DataCEID& ceID, const std::map<B1SECS2DataRPTID, std::vector<B1SECS2DataV> >& reportData) final
        {
            B1AMHSClientSession::onRecvMessageS6F11(wait, systemBytes, dataID, ceID, reportData);
            const int64 ceIDValue = number(ceID.get());
            B1String values;
            std::vector<B1String> texts;
            for (const auto& report : reportData) {
                for (const auto& v : report.second) {
                    B1String text;
                    B1GEMDataManager::toText(v.get(), &text);
                    values.appendf("[%s]", text.cString());
                    texts.push_back(std::move(text));
                }
            }
            B1LOG("host: S6F11 ceid[%lld] %s", ceIDValue, values.cString());
            if (OHT_STANDARD::CEID_TRANSFER_COMPLETED == ceIDValue && texts.size() == sizeof(TRANSFER_REPORT_VIDS) / sizeof(TRANSFER_REPORT_VIDS[0])) {
                _owner->setTransferResult(texts[0], atoi(texts[3].cString()));
            }
            else if (OHT_STANDARD::CEID_TRANSFERRING == ceIDValue && texts.empty() != true) {
                _owner->setCarrierAcquired(texts[0]);
            }
        }
    };

    class HostClient : public B1AMHSClient {
    public:
        HostClient(HostEmulator* owner) : B1AMHSClient(), _owner(owner) {}
    private:
        HostEmulator* _owner;
    protected:
        B1BaseClientSession* createSession(B1ClientSocket* clientSocket, void* param) final { return new HostSession(clientSocket, this, _owner); }
    };
}

HostEmulator::HostEmulator()
    : _client()
    , _lock()
    , _ready(false)
    , _transferResults()
    , _acquiredCommandIDs()
{
}

HostEmulator::~HostEmulator()
{
}

bool HostEmulator::start(const B1String& address, uint16 port)
{
    _client = std::make_shared<HostClient>(this);
    if (_client->initialize() != true) {
        return false;
    }
    return _client->connect(address, port, 0);
}

void HostEmulator::stop()
{
    if (_client) {
        _client->finalize();
        _client.reset();
    }
}

bool HostEmulator::isReady() const
{
    B1AutoLock al(_lock);
    return _ready;
}

bool HostEmulator::transfer(const B1String& commandID, const B1String& carrierID, const B1String& sourcePort, const B1String& destPort, int32 priority)
{
    auto ascii = [](const B1String& value) { return std::make_shared<B1SECS2DataASCII>(value.copy()); };
    auto name = [](const char* value) { return std::make_shared<B1GEMDataCPNAME>(B1String(value)); };
    auto list = [](uint32 count) { return std::make_shared<B1SECS2DataLIST>(count); };
    B1SECS2DataCEPVAL commandInfo(list(2));
    commandInfo._list = { list(2), ascii("COMMANDID"), ascii(commandID), list(2), ascii("PRIORITY"), std::make_shared<B1SECS2DataUINT16>(static_cast<uint16>(priority)) };
    B1SECS2DataCEPVAL transferInfo(list(3));
    transferInfo._list = { list(2), ascii("CARRIERID"), ascii(carrierID), list(2), ascii("SOURCEPORT"), ascii(sourcePort), list(2), ascii("DESTPORT"), ascii(destPort) };
    std::map<B1SECS2DataCPNAME, B1SECS2DataCEPVAL> cps;
    cps.insert(std::make_pair(B1SECS2DataCPNAME(name("COMMANDINFO")), commandInfo));
    cps.insert(std::make_pair(B1SECS2DataCPNAME(name("TRANSFERINFO")), transferInfo));
    return _client->sendMessageS2F49(0, B1SECS2DataDATAID(std::make_shared<B1GEMDataDATAID>(1u)), B1SECS2DataOBJSPEC(std::make_shared<B1GEMDataOBJSPEC>(B1String())),
                                     B1SECS2DataRCMD(std::make_shared<B1GEMDataRCMD>(B1String("TRANSFER"))), cps);
}

bool HostEmulator::transferResult(const B1String& commandID, int32* resultCode) const
{
    B1AutoLock al(_lock);
    auto itr = _transferResults.find(commandID);
    if (itr == _transferResults.end()) {
        return false;
    }
    *resultCode = itr->second;
    return true;
}

bool HostEmulator::isCarrierAcquired(const B1String& commandID) const
{
    B1AutoLock al(_lock);
    return _acquiredCommandIDs.find(commandID) != _acquiredCommandIDs.end();
}

void HostEmulator::setCarrierAcquired(const B1String& commandID)
{
    B1AutoLock al(_lock);
    _acquiredCommandIDs.insert(commandID.copy());
}

void HostEmulator::setReady()
{
    B1AutoLock al(_lock);
    _ready = true;
}

void HostEmulator::setTransferResult(const B1String& commandID, int32 resultCode)
{
    B1AutoLock al(_lock);
    _transferResults[commandID.copy()] = resultCode;
}
