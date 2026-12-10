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
        CONSTS_TRANSFER_TIMEOUT = 120000,
        CONSTS_CHECK_INTERVAL = 500,
    };
    struct Transfer {
        B1String _carrierID;
        B1String _sourcePort;
        B1String _destPort;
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

//  a virtual Host for the emulator: two transfers at once, crossing the merge, then the reverse ones, again and again.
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
    const Transfer rounds[2][2] = {
        { { "CARRIER01", "P01", "P02" }, { "CARRIER03", "P03", "P04" } },
        { { "CARRIER01", "P02", "P01" }, { "CARRIER03", "P04", "P03" } },
    };
    int32 commandNumber = 0;
    for (int32 round = 0; g_stop != true; ++round) {
        std::vector<B1String> commandIDs;
        for (const auto& transfer : rounds[round % 2]) {
            B1String commandID = B1String::formatAs("HCMD%05d", ++commandNumber);
            const bool sent = host.transfer(commandID, transfer._carrierID, transfer._sourcePort, transfer._destPort, 5);
            printf("transfer %s %s %s->%s sent[%d]\n", commandID.cString(), transfer._carrierID.cString(), transfer._sourcePort.cString(), transfer._destPort.cString(), sent ? 1 : 0);
            commandIDs.push_back(std::move(commandID));
        }
        fflush(stdout);
        const uint64 begin = B1TickUtil::currentTick();
        while (g_stop != true && commandIDs.empty() != true && B1TickUtil::diffTick(begin, B1TickUtil::currentTick()) < CONSTS_TRANSFER_TIMEOUT) {
            for (auto itr = commandIDs.begin(); itr != commandIDs.end();) {
                int32 resultCode = 0;
                if (host.transferResult(*itr, &resultCode)) {
                    printf("transfer %s completed: result_code[%d], %.1fs\n", itr->cString(), resultCode, B1TickUtil::diffTick(begin, B1TickUtil::currentTick()) / 1000.0);
                    fflush(stdout);
                    itr = commandIDs.erase(itr);
                }
                else {
                    ++itr;
                }
            }
            B1Thread::sleep(CONSTS_CHECK_INTERVAL);
        }
        for (const auto& commandID : commandIDs) {
            printf("transfer %s not completed\n", commandID.cString());
        }
    }
    host.stop();
    return 0;
}
