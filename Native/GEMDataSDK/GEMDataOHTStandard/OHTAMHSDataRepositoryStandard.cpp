//
// OHTAMHSDataRepositoryStandard.cpp
//
// Library: GEMDataOHTStandard
// Package: GEMDataSDK
// Module:  GEMDataOHTStandard
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "GEMDataOHTStandard.h"
#include "OHTAMHSDataRepositoryStandard.h"

#include <B1GEM/B1GEMAlarmRepository.h>
#include <B1GEM/B1GEMDataManager.h>
#include <B1GEM/B1GEMDataValueCondition.h>
#include <B1GEM/B1GEMEvent.h>
#include <B1GEM/B1GEMEventRepository.h>
#include <B1GEM/B1GEMVariable.h>
#include <B1GEM/B1GEMVariableRepository.h>

#include <functional>

using namespace Sera;

namespace {
    typedef std::function<void(const OHTAMHSTransferInfo&, B1String*)> TextGetter;
    class TransferText : public B1GEMVariableASCII {
    public:
        TransferText(B1String&& label, const OHTAMHSDataRepositoryStandard* owner, TextGetter&& getter)
            : B1GEMVariableASCII(std::move(label)), _owner(owner), _getter(std::move(getter)) {}
    private:
        const OHTAMHSDataRepositoryStandard* _owner;
        const TextGetter _getter;
    protected:
        bool isValidGEMCondition(const B1GEMDataValueCondition& gemCondition) const final { return gemCondition.hasValidTaskID(); }
        bool setValue(const B1GEMDataValueCondition& gemCondition, B1String* value) const final
        {
            OHTAMHSTransferInfo info;
            if (_owner->findTransferInfo(gemCondition.taskID(), &info) != true) {
                return false;
            }
            _getter(info, value);
            return true;
        }
    };
    class TransferResultCode : public B1GEMVariableUINT16 {
    public:
        TransferResultCode(const OHTAMHSDataRepositoryStandard* owner) : B1GEMVariableUINT16("ResultCode"), _owner(owner) {}
    private:
        const OHTAMHSDataRepositoryStandard* _owner;
    protected:
        bool isValidGEMCondition(const B1GEMDataValueCondition& gemCondition) const final { return gemCondition.hasValidTaskID(); }
        bool setValue(const B1GEMDataValueCondition& gemCondition, uint16* value) const final
        {
            OHTAMHSTransferInfo info;
            if (_owner->findTransferInfo(gemCondition.taskID(), &info) != true) {
                return false;
            }
            *value = static_cast<uint16>(info._resultCode);
            return true;
        }
    };
}

auto OHTAMHSDataRepositoryStandard::createAlarmRepository(const B1SECS2DataManager* secs2DataManager) -> std::shared_ptr<B1GEMAlarmRepository>
{
    auto repository = std::make_shared<B1GEMAlarmRepository>();
    if (repository->initialize(std::map<B1SECS2DataALID, std::pair<B1GEMAlarm, B1GEMAlarm> >()) != true) {
        repository.reset();
    }
    return repository;
}

auto OHTAMHSDataRepositoryStandard::createEventRepository(const B1SECS2DataManager* secs2DataManager) -> std::shared_ptr<B1GEMEventRepository>
{
    auto dataManager = dynamic_cast<const B1GEMDataManager*>(secs2DataManager);
    if (nullptr == dataManager) {
        assert(false);
        return nullptr;
    }
    std::set<B1GEMEvent> events;
    addEvent(OHT_STANDARD::CEID_EQUIPMENT_OFFLINE, "EquipmentOffline", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_CONTROL_STATE_LOCAL, "ControlStateLocal", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_CONTROL_STATE_REMOTE, "ControlStateRemote", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_TSC_AUTO_COMPLETED, "TSCAutoCompleted", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_TSC_AUTO_INITIATED, "TSCAutoInitiated", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_TSC_PAUSE_COMPLETED, "TSCPauseCompleted", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_TSC_PAUSED, "TSCPaused", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_TSC_PAUSE_INITIATED, "TSCPauseInitiated", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_TRANSFER_COMPLETED, "TransferCompleted", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_TRANSFER_INITIATED, "TransferInitiated", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_TRANSFERRING, "Transferring", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_CARRIER_INSTALLED, "CarrierInstalled", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_CARRIER_REMOVED, "CarrierRemoved", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_VEHICLE_ARRIVED, "VehicleArrived", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_VEHICLE_ACQUIRE_STARTED, "VehicleAcquireStarted", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_VEHICLE_ACQUIRE_COMPLETED, "VehicleAcquireCompleted", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_VEHICLE_ASSIGNED, "VehicleAssigned", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_VEHICLE_DEPARTED, "VehicleDeparted", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_VEHICLE_DEPOSIT_STARTED, "VehicleDepositStarted", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_VEHICLE_DEPOSIT_COMPLETED, "VehicleDepositCompleted", dataManager, &events);
    addEvent(OHT_STANDARD::CEID_VEHICLE_UNASSIGNED, "VehicleUnassigned", dataManager, &events);

    auto repository = std::make_shared<B1GEMEventRepository>();
    if (repository->initialize(events) != true) {
        repository.reset();
    }
    return repository;
}

auto OHTAMHSDataRepositoryStandard::createVariableRepository(const B1SECS2DataManager* secs2DataManager) -> std::shared_ptr<B1GEMVariableRepository>
{
    auto dataManager = dynamic_cast<const B1GEMDataManager*>(secs2DataManager);
    if (nullptr == dataManager) {
        assert(false);
        return nullptr;
    }
    std::map<const B1SECS2DataVID, SPGEMVariable> vs;
    addV(OHT_STANDARD::VID_CARRIER_ID, std::make_shared<TransferText>("CarrierID", this, [](const OHTAMHSTransferInfo& i, B1String* v) { *v = i._carrierID.copy(); }), dataManager, &vs);
    addV(OHT_STANDARD::VID_CARRIER_LOC, std::make_shared<TransferText>("CarrierLoc", this, [](const OHTAMHSTransferInfo& i, B1String* v) { *v = i._carrierLoc.copy(); }), dataManager, &vs);
    addV(OHT_STANDARD::VID_COMMAND_ID, std::make_shared<TransferText>("CommandID", this, [](const OHTAMHSTransferInfo& i, B1String* v) { *v = i._commandID.copy(); }), dataManager, &vs);
    addV(OHT_STANDARD::VID_DEST_PORT, std::make_shared<TransferText>("DestPort", this, [](const OHTAMHSTransferInfo& i, B1String* v) { *v = i._destPort.copy(); }), dataManager, &vs);
    addV(OHT_STANDARD::VID_RESULT_CODE, std::make_shared<TransferResultCode>(this), dataManager, &vs);
    addV(OHT_STANDARD::VID_SOURCE_PORT, std::make_shared<TransferText>("SourcePort", this, [](const OHTAMHSTransferInfo& i, B1String* v) { *v = i._sourcePort.copy(); }), dataManager, &vs);
    addV(OHT_STANDARD::VID_VEHICLE_ID, std::make_shared<TransferText>("VehicleID", this, [](const OHTAMHSTransferInfo& i, B1String* v) { *v = i._vehicleID.copy(); }), dataManager, &vs);

    auto repository = std::make_shared<B1GEMVariableRepository>();
    if (repository->initialize(std::map<const B1SECS2DataECID, SPGEMEquipmentConstant>(), std::map<const B1SECS2DataSVID, SPB1GEMStatusVariable>(), vs) != true) {
        repository.reset();
    }
    return repository;
}

void OHTAMHSDataRepositoryStandard::addEvent(OHT_STANDARD::CEID ceID, B1String&& name, const B1GEMDataManager* dataManager, std::set<B1GEMEvent>* events) const
{
    const B1SECS2DataCEID secs2DataCEID(dataManager->newDataNumber(B1SECS2DataBase::INDEX_CEID, ceID));
    const B1SECS2DataCENAME secs2DataCENAME(dataManager->newDataText(B1SECS2DataBase::INDEX_CENAME, name));
    assert(events->find(B1GEMEvent(secs2DataCEID, secs2DataCENAME)) == events->end());
    events->insert(B1GEMEvent(secs2DataCEID, secs2DataCENAME));
}

void OHTAMHSDataRepositoryStandard::addV(OHT_STANDARD::VID vID, std::shared_ptr<B1GEMVariableSetter> v,
                                         const B1GEMDataManager* dataManager, std::map<const B1SECS2DataVID, SPGEMVariable>* vs) const
{
    const B1SECS2DataVID secs2DataVID(dataManager->newDataNumber(B1SECS2DataBase::INDEX_VID, vID));
    assert(vs->find(secs2DataVID) == vs->end());
    v->setData(secs2DataVID);
    vs->insert(std::make_pair(secs2DataVID, v));
}
