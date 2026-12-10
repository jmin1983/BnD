//
// OHTAMHSDataRepositoryStandard.h
//
// Library: GEMDataOHTStandard
// Package: GEMDataSDK
// Module:  GEMDataOHTStandard
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _GEMDATAOHTSTANDARD_OHT_AMHS_DATA_REPOSITORY_STANDARD_H
#define _GEMDATAOHTSTANDARD_OHT_AMHS_DATA_REPOSITORY_STANDARD_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1GEM/B1GEMDataRepository.h>
#include <B1GEM/B1GEMVariable.h>

#include <GEMDataOHTStandard/OHTAMHSDataDictionaryStandard.h>

namespace BnD {
    class B1GEMDataManager;
}

namespace Sera {
    struct OHTAMHSTransferInfo {
        B1String _commandID;
        B1String _carrierID;
        B1String _carrierLoc;
        B1String _sourcePort;
        B1String _destPort;
        B1String _vehicleID;
        int32 _resultCode = 0;
    };

    //  events and variables of the OHT standard. the product gives the values of a transfer.
    class OHTAMHSDataRepositoryStandard : public B1GEMDataRepository {
    protected:
        std::shared_ptr<B1GEMAlarmRepository> createAlarmRepository(const B1SECS2DataManager* secs2DataManager) final;
        std::shared_ptr<B1GEMEventRepository> createEventRepository(const B1SECS2DataManager* secs2DataManager) final;
        std::shared_ptr<B1GEMVariableRepository> createVariableRepository(const B1SECS2DataManager* secs2DataManager) final;
    private:
        void addEvent(OHT_STANDARD::CEID ceID, B1String&& name, const B1GEMDataManager* dataManager, std::set<B1GEMEvent>* events) const;
        void addV(OHT_STANDARD::VID vID, std::shared_ptr<B1GEMVariableSetter> v,
                  const B1GEMDataManager* dataManager, std::map<const B1SECS2DataVID, SPGEMVariable>* vs) const;
    public:
        virtual bool findTransferInfo(int64 taskID, OHTAMHSTransferInfo* info) const = 0;   //  false if no such transfer.
    };
}   //  !Sera

#endif  // !_GEMDATAOHTSTANDARD_OHT_AMHS_DATA_REPOSITORY_STANDARD_H
