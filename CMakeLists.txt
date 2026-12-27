cmake_minimum_required(VERSION 3.20)
project(Atlas VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)
find_program(SLANGC_EXECUTABLE slangc REQUIRED)

include(FetchContent)
set(FETCHCONTENT_UPDATES_DISCONNECTED ON CACHE BOOL "Disable FetchContent update steps" FORCE)

set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    glfw
    URL https://github.com/glfw/glfw/archive/refs/tags/3.4.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(glfw)

FetchContent_Declare(
    glm
    URL https://github.com/g-truc/glm/archive/refs/tags/1.0.1.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(glm)

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG docking
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(imgui)

FetchContent_Declare(
    entt
    GIT_REPOSITORY https://github.com/skypjack/entt.git
    GIT_TAG v3.15.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(entt)

FetchContent_Declare(
    spdlog
    URL https://github.com/gabime/spdlog/archive/refs/tags/v1.15.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(spdlog)

FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG master
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(stb)

FetchContent_Declare(
    yaml-cpp
    URL https://github.com/jbeder/yaml-cpp/archive/refs/tags/yaml-cpp-0.9.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(yaml-cpp)

FetchContent_Declare(
    imguizmo
    URL https://github.com/CedricGuillemet/ImGuizmo/archive/refs/tags/1.10.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(imguizmo)
if(TARGET imguizmo)
    target_include_directories(imguizmo PUBLIC "${imgui_SOURCE_DIR}")
endif()

add_library(AtlasSTB INTERFACE)
target_include_directories(AtlasSTB INTERFACE
    ${stb_SOURCE_DIR}
)

add_library(AtlasEnTT INTERFACE)
target_include_directories(AtlasEnTT INTERFACE
    ${entt_SOURCE_DIR}/src
)

add_library(AtlasImGui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
)

target_include_directories(AtlasImGui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

target_link_libraries(AtlasImGui PUBLIC
    Vulkan::Vulkan
    glfw
)

set(MONO_ROOT "${CMAKE_SOURCE_DIR}/Atlas/vendor/mono" CACHE PATH "Path to Mono SDK/vendor directory")

find_library(MONO_LIBRARY
    NAMES libmono-static-sgen
    PATHS "${MONO_ROOT}/lib/Debug"
    NO_DEFAULT_PATH
)

add_library(AtlasMono INTERFACE)
target_include_directories(AtlasMono INTERFACE "${MONO_ROOT}/include")
target_link_libraries(AtlasMono INTERFACE "${MONO_LIBRARY}")
if(WIN32)
    target_link_libraries(AtlasMono INTERFACE Ws2_32 Winmm Version Bcrypt Advapi32)
endif()

set(SCRIPT_CORE_DIR  "${CMAKE_SOURCE_DIR}/Atlas-ScriptCore")
set(SCRIPT_CORE_PROJ "${SCRIPT_CORE_DIR}/Atlas-ScriptCore.csproj")

find_program(DOTNET_EXECUTABLE NAMES dotnet)

if(EXISTS "${SCRIPT_CORE_PROJ}" AND DOTNET_EXECUTABLE)
    add_custom_target(AtlasScriptCore ALL
        COMMAND "${DOTNET_EXECUTABLE}" build "${SCRIPT_CORE_PROJ}" -c $<CONFIG> --nologo
        WORKING_DIRECTORY "${SCRIPT_CORE_DIR}"
        COMMENT "Building Atlas-ScriptCore.dll"
        VERBATIM
    )
endif()

set(EXAMPLE_SCRIPT_DIR  "${CMAKE_SOURCE_DIR}/Resources/ExampleProject/Assets/Scripts")
set(EXAMPLE_SCRIPT_PROJ "${EXAMPLE_SCRIPT_DIR}/ExampleProject.csproj")

if(EXISTS "${EXAMPLE_SCRIPT_PROJ}" AND DOTNET_EXECUTABLE)
    file(TO_NATIVE_PATH "${CMAKE_SOURCE_DIR}/Atlas-ScriptCore/bin/$<CONFIG>/Atlas-ScriptCore.dll" CORE_SCRIPT_DLL_NATIVE)

    add_custom_target(ExampleProjectScriptApp ALL
        COMMAND "${DOTNET_EXECUTABLE}" build "${EXAMPLE_SCRIPT_PROJ}" -c $<CONFIG> --nologo
            "-p:AtlasScriptCoreDll=${CORE_SCRIPT_DLL_NATIVE}"
        WORKING_DIRECTORY "${EXAMPLE_SCRIPT_DIR}"
        DEPENDS AtlasScriptCore
        COMMENT "Building ExampleProject.dll"
        VERBATIM
    )
endif()

add_subdirectory(Atlas)
add_subdirectory(Editor)