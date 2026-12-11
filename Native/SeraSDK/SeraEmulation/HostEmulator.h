//
// HostEmulator.h
//
// Library: SeraEmulation
// Package: SeraSDK
// Module:  SeraEmulation
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#ifndef _SERAEMULATION_HOST_EMULATOR_H
#define _SERAEMULATION_HOST_EMULATOR_H

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

#include <B1Base/B1Lock.h>

#include <map>
#include <memory>
#include <set>

namespace BnD {
    class B1AMHSClient;
}

namespace Sera {
    //  a virtual Host (E5/E37/E153) of the OHT standard data: communicates, goes online remote, resumes, defines a transfer report and sends transfers.
    class HostEmulator {
    public:
        HostEmulator();
        virtual ~HostEmulator();
    private:
        std::shared_ptr<B1AMHSClient> _client;
        mutable B1Lock _lock;
        bool _ready;
        std::map<B1String, int32> _transferResults;    //  map<command_id, result_code>
        std::set<B1String> _acquiredCommandIDs;         //  transfers whose carrier was acquired by a vehicle.
    public:
        bool start(const B1String& address, uint16 port);
        void stop();
        bool isReady() const;
        bool transfer(const B1String& commandID, const B1String& carrierID, const B1String& sourcePort, const B1String& destPort, int32 priority);
        bool transferResult(const B1String& commandID, int32* resultCode) const;    //  false if not completed.
        bool isCarrierAcquired(const B1String& commandID) const;
    public:
        void setReady();
        void setTransferResult(const B1String& commandID, int32 resultCode);
        void setCarrierAcquired(const B1String& commandID);
    };
}   //  !Sera

#endif  // !_SERAEMULATION_HOST_EMULATOR_H
