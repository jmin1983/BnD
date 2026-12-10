//
// OHTAMHSDataDictionaryStandard.h
//
// Library: GEMDataOHTStandard
// Package: GEMDataSDK
// Module:  GEMDataOHTStandard
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _GEMDATAOHTSTANDARD_OHT_AMHS_DATA_DICTIONARY_STANDARD_H
#define _GEMDATAOHTSTANDARD_OHT_AMHS_DATA_DICTIONARY_STANDARD_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

//  data formats are the E5 standard of B1GEMDataDictionary. a site with other formats overrides B1GEMDataManager.
namespace Sera {
    namespace OHT_STANDARD {
        enum VID {
            VID_CARRIER_ID = 54,        //  DVVAL, ASCII.
            VID_CARRIER_LOC = 56,       //  DVVAL, ASCII.
            VID_COMMAND_ID = 58,        //  DVVAL, ASCII.
            VID_DEST_PORT = 60,         //  DVVAL, ASCII.
            VID_RESULT_CODE = 64,       //  DVVAL, U2(0: success, other: reason).
            VID_SOURCE_PORT = 65,       //  DVVAL, ASCII.
            VID_VEHICLE_ID = 70,        //  DVVAL, ASCII.
        };
        enum CEID {
            CEID_EQUIPMENT_OFFLINE = 1,
            CEID_CONTROL_STATE_LOCAL = 2,
            CEID_CONTROL_STATE_REMOTE = 3,

            CEID_TSC_AUTO_COMPLETED = 53,
            CEID_TSC_AUTO_INITIATED = 54,
            CEID_TSC_PAUSE_COMPLETED = 55,
            CEID_TSC_PAUSED = 56,
            CEID_TSC_PAUSE_INITIATED = 57,

            CEID_TRANSFER_COMPLETED = 107,
            CEID_TRANSFER_INITIATED = 108,
            CEID_TRANSFERRING = 111,

            CEID_CARRIER_INSTALLED = 151,
            CEID_CARRIER_REMOVED = 152,

            CEID_VEHICLE_ARRIVED = 201,
            CEID_VEHICLE_ACQUIRE_STARTED = 202,
            CEID_VEHICLE_ACQUIRE_COMPLETED = 203,
            CEID_VEHICLE_ASSIGNED = 204,
            CEID_VEHICLE_DEPARTED = 205,
            CEID_VEHICLE_DEPOSIT_STARTED = 206,
            CEID_VEHICLE_DEPOSIT_COMPLETED = 207,
            CEID_VEHICLE_UNASSIGNED = 210,
        };
    }   //  !OHT_STANDARD
}   //  !Sera

#endif  // !_GEMDATAOHTSTANDARD_OHT_AMHS_DATA_DICTIONARY_STANDARD_H
