# Atlas

![Atlas](/Resources/Branding/AtlasLogoName.png?raw=true "Atlas")

## Preamble

The Vulkan Atlas Engine is an experimental project, momentarily focused on 2D rendering. Its purpose is to act as a sandbox for studying, implementing and demonstrating different kinds of rendering techniques and systems, not as a fully-featured infallible engine. <br/>
In the future, the plan is to integrate 3D rendering as well as the OpenGL rendering API (see the [OpenGL Atlas Engine](https://github.com/Bart-soldier/Atlas_OpenGL/)).

## Rendering API

At the moment, the only available rendering API for this engine is Vulkan.

## Getting Started

At the moment, the Atlas Engine has only been tested on a Windows x64 system with Visual Studio 2026. Atlas is officially untested on other development environments. Below are the steps to get the Atlas Engine running on your computer.

<ins>**1. Downloading the repository:**</ins>

Start by cloning the repository with `git clone https://github.com/Bart-soldier/Atlas`.

<ins>**2. Open within Visual Studio:**</ins>

Using Visual Studio, open the project as a folder from the [root](https://github.com/Bart-soldier/Atlas/tree/main/).

<ins>**3. Configure CMake cache:**</ins>

Within Visual Studio, configure the CMake cache to fetch dependencies and prepare the build.

<ins>**4. Build the project:**</ins>

Within Visual Studio, you can now build and execute the project.

## External dependencies
This project uses the following external dependencies:
- **glfw:** [https://github.com/glfw/glfw/archive/refs/tags/3.4.zip](https://github.com/glfw/glfw/archive/refs/tags/3.4.zip),
- **glm:** [https://github.com/g-truc/glm/archive/refs/tags/1.0.1.zip](https://github.com/g-truc/glm/archive/refs/tags/1.0.1.zip),
- **Vulkan:** [SDK](https://vulkan.lunarg.com/sdk/home),
- **spdlog:** [https://github.com/gabime/spdlog/archive/refs/tags/v1.15.0.zip](https://github.com/gabime/spdlog/archive/refs/tags/v1.15.0.zip),
- **imgui:** [https://github.com/ocornut/imgui.git](https://github.com/ocornut/imgui.git),
- **ImGuizmo:** [https://github.com/CedricGuillemet/ImGuizmo](https://github.com/CedricGuillemet/ImGuizmo),
- **entt:** [https://github.com/skypjack/entt.git](https://github.com/skypjack/entt.git),
- **stb:** [https://github.com/nothings/stb](https://github.com/nothings/stb),
- **yaml:** [https://github.com/jbeder/yaml-cpp](https://github.com/jbeder/yaml-cpp)

## Resources used
This project used the following resources:
- [The Cherno's](https://www.youtube.com/@TheCherno) Game Engine series,
- [Khronos Vulkan Tutorial](https://docs.vulkan.org/tutorial/latest/00_Introduction.html).
