//
// main.cpp
//
// Library: OnboardArbitrationService
// Package: OnboardArbitrationService
// Module:  OnboardArbitrationService
//
// Written by jmin1983@gmail.com
// Feel free to use, for any purpose.
//

#include <OASIntegrated.h>
#include <OnboardArbitrationService.h>

#include <E1Base/E1ConfFileReader.h>

#include <signal.h>
#include <stdio.h>

#if defined(_WIN32) && defined(_DEBUG)
#define _CRTDBG_MAP_ALLOC
#endif

using namespace Ella;
using namespace Sera;

void signalHandler(int signo)
{
    printf("signal detected[%d]\n", signo);
    if (auto service = OnboardArbitrationService::get()) {
        service->stop();
    }
}

//  argument: config directory (config.json and worker_id). <executable directory>/config if none.
int32 main(int32 argc, char* argv[])
{
#if defined(_WIN32) && defined(_DEBUG)
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif

    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
#if !defined(_WIN32)
    signal(SIGCHLD, SIG_IGN);
#endif

    E1ConfFileReader config;
    if (argc > 1) {
        config.setConfigDirectory(argv[1]);
    }
    if (config.loadDefault() != true) {
        printf("unable to load config[%s]\n", config.configFilePath().cString());
        return -1;
    }
    OnboardArbitrationService service(config);
    if (service.start(config, config.toString()) != true) {
        signal(SIGINT, SIG_IGN);
        signal(SIGTERM, SIG_IGN);
        return -1;
    }
    service.wait();
    signal(SIGINT, SIG_IGN);
    signal(SIGTERM, SIG_IGN);
    return 0;
}
