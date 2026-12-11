//
// SeraOHTEmulMsgVehicleStateNtf.h
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERAOHT_OHT_EMUL_MSG_VEHICLE_STATE_NTF_H
#define _SERAOHT_OHT_EMUL_MSG_VEHICLE_STATE_NTF_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Message/E1BaseMessage.h>

namespace Sera {
    //  EquipmentEmulator -> ACS EMUL, periodically. E84Signals: bit (1 << B1E84SignalSequence::SIGNAL) of the port at the Location.
    class SeraOHTEmulMsgVehicleStateNtf : public Ella::E1BaseMessageNtf {
    public:
        SeraOHTEmulMsgVehicleStateNtf();
        virtual ~SeraOHTEmulMsgVehicleStateNtf();
    protected:
        DataInt32 _locationID;
        DataInt32 _nextLocationID;
        DataBool _frontSensor;
        DataBool _portFound;
        DataInt32 _e84Signals;
    protected:
        void archiveMessage(B1Archive* messageData) const final;
        void unarchiveMessage(const B1Archive& messageData) final;
    public:
        B1String toString() const final;
    public:
        int32 locationID() const { return _locationID.second; }
        int32 nextLocationID() const { return _nextLocationID.second; }
        bool frontSensor() const { return _frontSensor.second; }
        bool portFound() const { return _portFound.second; }
        int32 e84Signals() const { return _e84Signals.second; }

        void setLocationID(int32 value) { _locationID.second = value; }
        void setNextLocationID(int32 value) { _nextLocationID.second = value; }
        void setFrontSensor(bool value) { _frontSensor.second = value; }
        void setPortFound(bool value) { _portFound.second = value; }
        void setE84Signals(int32 value) { _e84Signals.second = value; }
    public:
        static const B1String& messageString()
        {
            static B1String s_messageString("SeraOHTEmulMsgVehicleStateNtf");
            return s_messageString;
        }
    };
}   //  !Sera

#endif  // !_SERAOHT_OHT_EMUL_MSG_VEHICLE_STATE_NTF_H
