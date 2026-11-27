#pragma once

#include "Atlas/Core/Base.h"
#include "Atlas/Core/Application.h"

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
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

#endif //ATLAS_PLATFORM_WINDOWS