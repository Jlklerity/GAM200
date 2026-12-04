#include "Engine.hpp"
#include "Logging/Logger.hpp"

#include "GameScene.hpp"
#include "Audio/AudioSystem.hpp"

//added by ethan
#include "AudioTestScene.hpp"
#include <iostream>

#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>
#endif

namespace
{
    // Debug builds on Windows list every block still allocated when the program ends, on the console and
    // in the debugger's output window. On Linux, configure with -DENABLE_ASAN=ON for the same check.
    void ReportLeaksAtExit()
    {
#if defined(_MSC_VER) && defined(_DEBUG)
        _CrtSetDbgFlag(_CrtSetDbgFlag(_CRTDBG_REPORT_FLAG) | _CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
        _CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG);
        _CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);
#endif
    }
}

int main(int /*argc*/, char* /*argv*/[])
{
    ReportLeaksAtExit();
    Logger::LoggerInit("app.log");
    LOG_INFO(LogCategory::General, "This prints to both the file and the console");

    AudioSystem::Init();
    if (AudioSystem::getInstance() == nullptr)
    {
        LOG_ERROR(LogCategory::Audio, "Failed to initialize Audio System.");
    }
    else
    {
        LOG_INFO(LogCategory::Audio, "Audio System Initialized.");
    }

    Application app{"GAM200", 1280, 720};
    GameScene   scene;

    // added by ethan, can remove later
    AudioTestScene audio_test;

    int x{};
    std::cout << "Gamescene = 0, Audioscene = 1\n";
    std::cin >> x;

    if (x == 0)
    {
        if (app.Initialize(scene))
        {
            LOG_INFO(LogCategory::General, "Application Initialized.");
            app.Run();
        }
        else
        {
            LOG_CRITICAL(LogCategory::General, "Application failed to initialize scene.");
        }
    }
    else if(x == 1)
    {
        if (app.Initialize(audio_test))
        {
            LOG_INFO(LogCategory::Audio, "Application Initialized.");
            app.Run();
        }
        else
        {
            LOG_CRITICAL(LogCategory::Audio, "Application failed to initialize audioScene.");
        }
    }

    app.CleanUp();

    Logger::LoggerShutdown();
	AudioSystem::Shutdown();
    return 0;
    
}