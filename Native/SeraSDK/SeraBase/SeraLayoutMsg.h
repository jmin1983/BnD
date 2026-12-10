//
// SeraLayoutMsg.h
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERABASE_LAYOUT_MSG_H
#define _SERABASE_LAYOUT_MSG_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <E1Message/E1MessageObject.h>

namespace Sera {
    class SeraLayout;
    class SeraLayoutMsg : public Ella::E1MessageObject {
    public:
        SeraLayoutMsg();
        SeraLayoutMsg(const SeraLayout* objectToArchive);
        virtual ~SeraLayoutMsg();
    protected:
        std::shared_ptr<B1Object> createObject() const final;
    public:
        const SeraLayout* toObject() const;
    public:
        static const B1String& messageString()
        {
            static B1String s_messageString("SeraLayoutMsg");
            return s_messageString;
        }
    };
}   //  !Sera

#endif  // !_SERABASE_LAYOUT_MSG_H
