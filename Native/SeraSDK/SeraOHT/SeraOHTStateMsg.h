//
// SeraOHTStateMsg.h
//
// Library: SeraOHT
// Package: SeraSDK
// Module:  SeraOHT
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERAOHT_OHT_STATE_MSG_H
#define _SERAOHT_OHT_STATE_MSG_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Message/E1MessageObject.h>

namespace Sera {
    class SeraOHTState;
    class SeraOHTStateMsg : public Ella::E1MessageObject {
    public:
        SeraOHTStateMsg();
        SeraOHTStateMsg(const SeraOHTState* objectToArchive);
        virtual ~SeraOHTStateMsg();
    protected:
        std::shared_ptr<B1Object> createObject() const final;
    public:
        const SeraOHTState* toObject() const;
    public:
        static const B1String& messageString()
        {
            static B1String s_messageString("SeraOHTStateMsg");
            return s_messageString;
        }
    };
}   //  !Sera

#endif  // !_SERAOHT_OHT_STATE_MSG_H
