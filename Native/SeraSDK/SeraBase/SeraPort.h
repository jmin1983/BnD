//
// SeraPort.h
//
// Library: SeraBase
// Package: SeraSDK
// Module:  SeraBase
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERABASE_PORT_H
#define _SERABASE_PORT_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1DataType.h>
#include <B1Base/B1Object.h>

namespace Sera {
    //  PortName: the name used by the Host (ASCII).
    class SeraPort : public B1Object {
    public:
        SeraPort();
        SeraPort(SeraPort&& r) noexcept;
        virtual ~SeraPort();
    protected:
        DataInt32 _portID;
        DataString _portName;
        DataInt32 _locationID;
    protected:
        void archiveTo(B1Archive* archive) const final;
        void unarchiveFrom(const B1Archive& archive) final;
    public:
        int32 portID() const { return _portID.second; }
        const B1String& portName() const { return _portName.second; }
        int32 locationID() const { return _locationID.second; }

        void setPortID(int32 value) { _portID.second = value; }
        void setPortName(B1String&& value) { _portName.second = std::move(value); }
        void setLocationID(int32 value) { _locationID.second = value; }
    };
}   //  !Sera

#endif  // !_SERABASE_PORT_H
