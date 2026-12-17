function(add_slang_shader_target TARGET)
    cmake_parse_arguments(SHADER "" "" "SOURCES" ${ARGN})
    
    set(SHADERS_DIR ${CMAKE_CURRENT_BINARY_DIR}/shaders)
    
    # Ensure the shaders directory exists at configure time
    file(MAKE_DIRECTORY ${SHADERS_DIR})

    set(ENTRY_POINTS -entry vertMain -entry fragMain)
    
    add_custom_command(
        OUTPUT ${SHADERS_DIR}/slang.spv
        COMMAND ${SLANGC_EXECUTABLE} ${SHADER_SOURCES} -target spirv -profile spirv_1_4 -emit-spirv-directly -fvk-use-entrypoint-name ${ENTRY_POINTS} -o ${SHADERS_DIR}/slang.spv
        DEPENDS ${SHADER_SOURCES}
        COMMENT "Compiling Slang Shaders to SPIR-V"
        VERBATIM
    )

    add_custom_target(${TARGET} DEPENDS ${SHADERS_DIR}/slang.spv)
endfunction()

file(GLOB SHADER_SLANG_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/*.slang"
)

add_slang_shader_target(CompileShaders SOURCES ${SHADER_SLANG_SOURCES})

file(GLOB_RECURSE ATLAS_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Platform/Vulkan/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Platform/Windows/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ImGui/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Project/*.cpp"
)

file(GLOB_RECURSE ATLAS_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Events/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Utils/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Platform/Vulkan/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Platform/Windows/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Scene/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ImGui/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Project/*.h"
)

add_library(AtlasEngine STATIC ${ATLAS_SOURCES} ${ATLAS_HEADERS})

add_dependencies(AtlasEngine CompileShaders)

target_include_directories(AtlasEngine PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_compile_definitions(AtlasEngine PRIVATE
    ATLAS_SHADER_DIR="${CMAKE_CURRENT_BINARY_DIR}/shaders"
)

target_link_libraries(AtlasEngine 
    PUBLIC
        glm::glm
        AtlasImGui
        AtlasEnTT
        spdlog::spdlog
        AtlasSTB
        yaml-cpp::yaml-cpp
        imguizmo::imguizmo
    PRIVATE
        Vulkan::Vulkan
        glfw
)

target_precompile_headers(AtlasEngine PUBLIC 
    "${CMAKE_CURRENT_SOURCE_DIR}/src/atlaspch.h"
)

set(ENGINE_ASSET_DIR_RESOLVED "${CMAKE_CURRENT_SOURCE_DIR}/assets")
target_compile_definitions(AtlasEngine PRIVATE
    ENGINE_ASSET_DIR="${ENGINE_ASSET_DIR_RESOLVED}"
)