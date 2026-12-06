#pragma once

#include "Atlas/src/Core/Base.h"
#include "Atlas/src/Core/Application.h"

#ifdef ATLAS_PLATFORM_WINDOWS

extern Atlas::Application* Atlas::CreateApplication(ApplicationCommandLineArgs args);

int main(int argc, char** argv)
{
    Atlas::Log::Init();

	try
    {
        std::unique_ptr<Atlas::Application> app(Atlas::CreateApplication({ argc, argv }));

        app->Run();
    }
    catch (const std::exception& e)
    {
        ATLAS_CORE_CRITICAL("Unhandled fatal exception: {}", e.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

#endif //ATLAS_PLATFORM_WINDOWS