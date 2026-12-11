//
// main.cpp
//
// Library: HostEmulator
// Package: HostEmulator
// Module:  HostEmulator
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include "pch.h"

#include <B1Base/B1Thread.h>
#include <B1Base/B1TickUtil.h>

#include <SeraBase/SeraConsts.h>
#include <SeraEmulation/HostEmulator.h>

#include <atomic>
#include <signal.h>
#include <stdio.h>

#if defined(_WIN32) && defined(_DEBUG)
#define _CRTDBG_MAP_ALLOC
#endif

using namespace Sera;

namespace {
    enum CONSTS {
        CONSTS_READY_TIMEOUT = 10000,
        CONSTS_TRANSFER_PRIORITY = 5,
        CONSTS_RESULT_CODE_SUCCESS = 0,
        CONSTS_CHECK_INTERVAL = 500,
    };
    struct Carrier {
        B1String _carrierID;
        B1String _ports[2];
        int32 _portIndex;       //  the port the carrier is at.
        bool _lost;             //  left on a vehicle by a failed transfer: no more transfer.
        B1String _commandID;    //  the transfer not completed yet.
        uint64 _sentTick;
    };
    std::atomic<bool> g_stop(false);

    void signalHandler(int signo)
    {
        g_stop = true;
    }

    bool waitReady(HostEmulator* host)
    {
        while (g_stop != true) {
            if (host->start("127.0.0.1", SeraConsts::PORT_HOST)) {
                const uint64 begin = B1TickUtil::currentTick();
                while (g_stop != true && B1TickUtil::diffTick(begin, B1TickUtil::currentTick()) < CONSTS_READY_TIMEOUT) {
                    if (host->isReady()) {
                        return true;
                    }
                    B1Thread::sleep(CONSTS_CHECK_INTERVAL);
                }
            }
            host->stop();
            B1Thread::sleep(CONSTS_CHECK_INTERVAL);
        }
        return false;
    }
}

//  a virtual Host for the emulator: every carrier goes back and forth between its two ports, crossing the merge. the next transfer of a carrier starts from the port it is at.
int32 main(int32 argc, char* argv[])
{
#if defined(_WIN32) && defined(_DEBUG)
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    HostEmulator host;
    if (waitReady(&host) != true) {
        return 0;
    }
    printf("host ready\n");
    fflush(stdout);
    Carrier carriers[] = {
        { "CARRIER01", { "P01", "P02" }, 0, false, "", 0 },
        { "CARRIER03", { "P03", "P04" }, 0, false, "", 0 },
    };
    int32 commandNumber = 0;
    while (g_stop != true) {
        for (auto& carrier : carriers) {
            if (carrier._lost) {
                continue;
            }
            const B1String& sourcePort = carrier._ports[carrier._portIndex];
            const B1String& destPort = carrier._ports[1 - carrier._portIndex];
            if (carrier._commandID.isEmpty()) {
                carrier._commandID = B1String::formatAs("HCMD%05d", ++commandNumber);
                carrier._sentTick = B1TickUtil::currentTick();
                const bool sent = host.transfer(carrier._commandID, carrier._carrierID, sourcePort, destPort, CONSTS_TRANSFER_PRIORITY);
                printf("transfer %s %s %s->%s sent[%d]\n", carrier._commandID.cString(), carrier._carrierID.cString(), sourcePort.cString(), destPort.cString(), sent ? 1 : 0);
                continue;
            }
            int32 resultCode = 0;
            if (host.transferResult(carrier._commandID, &resultCode) != true) {
                continue;
            }
            printf("transfer %s completed: result_code[%d], %.1fs\n", carrier._commandID.cString(), resultCode,
                   B1TickUtil::diffTick(carrier._sentTick, B1TickUtil::currentTick()) / 1000.0);
            if (CONSTS_RESULT_CODE_SUCCESS == resultCode) {
                carrier._portIndex = 1 - carrier._portIndex;
            }
            else if (host.isCarrierAcquired(carrier._commandID)) {
                carrier._lost = true;
                printf("carrier %s is left on a vehicle: no more transfer\n", carrier._carrierID.cString());
            }
            carrier._commandID.clear();
        }
        fflush(stdout);
        B1Thread::sleep(CONSTS_CHECK_INTERVAL);
    }
    host.stop();
    return 0;
}
