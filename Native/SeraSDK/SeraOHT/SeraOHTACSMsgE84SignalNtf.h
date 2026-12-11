//
// SeraOHTACSMsgE84SignalNtf.h
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERAOHT_OHT_ACS_MSG_E84_SIGNAL_NTF_H
#define _SERAOHT_OHT_ACS_MSG_E84_SIGNAL_NTF_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Message/E1BaseMessage.h>

namespace Sera {
    //  ACS EMUL -> EquipmentEmulator: an E84 active signal to the port at the current Location.
    class SeraOHTACSMsgE84SignalNtf : public Ella::E1BaseMessageNtf {
    public:
        SeraOHTACSMsgE84SignalNtf();
        virtual ~SeraOHTACSMsgE84SignalNtf();
    protected:
        DataInt32 _signal;
        DataBool _on;
    protected:
        void archiveMessage(B1Archive* messageData) const final;
        void unarchiveMessage(const B1Archive& messageData) final;
    public:
        B1String toString() const final;
    public:
        int32 signal() const { return _signal.second; }
        bool on() const { return _on.second; }

        void setSignal(int32 value) { _signal.second = value; }
        void setOn(bool value) { _on.second = value; }
    public:
        static const B1String& messageString()
        {
            static B1String s_messageString("SeraOHTACSMsgE84SignalNtf");
            return s_messageString;
        }
    };
}   //  !Sera

#endif  // !_SERAOHT_OHT_ACS_MSG_E84_SIGNAL_NTF_H
