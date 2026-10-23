#pragma once

#include "Atlas/Core/Application.h"

#include <iostream>
#include <fstream>
#include <memory>

extern Atlas::Application* Atlas::CreateApplication(ApplicationCommandLineArgs args);

int main(int argc, char** argv)
{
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
