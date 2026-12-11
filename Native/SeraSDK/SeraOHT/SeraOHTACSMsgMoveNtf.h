//
// SeraOHTACSMsgMoveNtf.h
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERAOHT_OHT_ACS_MSG_MOVE_NTF_H
#define _SERAOHT_OHT_ACS_MSG_MOVE_NTF_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Message/E1BaseMessage.h>

namespace Sera {
    //  ACS EMUL -> EquipmentEmulator: move to one of the next Locations of the current one.
    class SeraOHTACSMsgMoveNtf : public Ella::E1BaseMessageNtf {
    public:
        SeraOHTACSMsgMoveNtf();
        virtual ~SeraOHTACSMsgMoveNtf();
    protected:
        DataInt32 _nextLocationID;
    protected:
        void archiveMessage(B1Archive* messageData) const final;
        void unarchiveMessage(const B1Archive& messageData) final;
    public:
        B1String toString() const final;
    public:
        int32 nextLocationID() const { return _nextLocationID.second; }

        void setNextLocationID(int32 value) { _nextLocationID.second = value; }
    public:
        static const B1String& messageString()
        {
            static B1String s_messageString("SeraOHTACSMsgMoveNtf");
            return s_messageString;
        }
    };
}   //  !Sera

#endif  // !_SERAOHT_OHT_ACS_MSG_MOVE_NTF_H
