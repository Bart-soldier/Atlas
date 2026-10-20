cmake_minimum_required(VERSION 3.20)
project(VulkanViewer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)

find_program(SLANGC_EXECUTABLE slangc REQUIRED)

include(FetchContent)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    glfw
    URL https://github.com/glfw/glfw/archive/refs/tags/3.4.zip
)
FetchContent_MakeAvailable(glfw)

FetchContent_Declare(
    glm
    URL https://github.com/g-truc/glm/archive/refs/tags/1.0.1.zip
)
FetchContent_MakeAvailable(glm)

function(add_slang_shader_target TARGET)
    cmake_parse_arguments(SHADER "" "" "SOURCES" ${ARGN})
    
    set(SHADERS_DIR ${CMAKE_CURRENT_LIST_DIR}/Atlas/shaders)
    
    # Ensure the shaders directory exists at configure time
    file(MAKE_DIRECTORY ${SHADERS_DIR})

    set(ENTRY_POINTS -entry vertMain -entry fragMain)
    
    add_custom_command(
        OUTPUT ${SHADERS_DIR}/slang.spv
        COMMAND ${SLANGC_EXECUTABLE} ${SHADER_SOURCES} -target spirv -profile spirv_1_4 -emit-spirv-directly -fvk-use-entrypoint-name ${ENTRY_POINTS} -o slang.spv
        WORKING_DIRECTORY ${SHADERS_DIR}
        DEPENDS ${SHADER_SOURCES}
        COMMENT "Compiling Slang Shaders to SPIR-V"
        VERBATIM
    )

    add_custom_target(${TARGET} DEPENDS ${SHADERS_DIR}/slang.spv)
endfunction()

file(GLOB SHADER_SLANG_SOURCES 
    "${CMAKE_CURRENT_LIST_DIR}/Atlas/shaders/*.slang"
)

add_slang_shader_target(CompileShaders SOURCES ${SHADER_SLANG_SOURCES})

add_executable(VulkanViewer Atlas/src/main.cpp)

add_dependencies(VulkanViewer CompileShaders)

target_link_libraries(VulkanViewer PRIVATE 
    Vulkan::Vulkan 
    glfw 
    glm::glm
)