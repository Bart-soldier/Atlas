set(SHADERS_DIR ${CMAKE_CURRENT_BINARY_DIR}/shaders)
file(MAKE_DIRECTORY "${SHADERS_DIR}")
    
file(GLOB SHADER_SLANG_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/*.slang"
)

add_custom_command(
    OUTPUT  ${SHADERS_DIR}/slang.spv
    COMMAND ${SLANGC_EXECUTABLE} ${SHADER_SLANG_SOURCES}
        -target spirv -profile spirv_1_4 -emit-spirv-directly -fvk-use-entrypoint-name
        -entry vertMain -entry fragMain
        -o "${SHADERS_DIR}/slang.spv"
    DEPENDS ${SHADER_SLANG_SOURCES}
    COMMENT "Compiling Slang Shaders to SPIR-V"
    VERBATIM
)
add_custom_target(CompileShaders DEPENDS "${SHADERS_DIR}/slang.spv")

set(ATLAS_FILES
    src/Core/Application.cpp
    src/Core/Application.h
    src/Core/Assert.h
    src/Core/Base.h
    src/Core/EntryPoint.h
    src/Core/Input.h
    src/Core/KeyCodes.h
    src/Core/Layer.cpp
    src/Core/Layer.h
    src/Core/LayerStack.cpp
    src/Core/LayerStack.h
    src/Core/Log.cpp
    src/Core/Log.h
    src/Core/MouseCodes.h
    src/Core/PlatformDetection.h
    src/Core/Timestep.h
    src/Core/UUID.cpp
    src/Core/UUID.h
    src/Core/Window.cpp
    src/Core/Window.h

    src/Events/ApplicationEvent.h
    src/Events/Event.h
    src/Events/KeyEvent.h
    src/Events/MouseEvent.h

    src/ImGui/ImGuiLayer.cpp
    src/ImGui/ImGuiLayer.h

    src/Math/Math.cpp
    src/Math/Math.h

    src/Platform/Vulkan/VulkanBuffer.cpp
    src/Platform/Vulkan/VulkanBuffer.h
    src/Platform/Vulkan/VulkanContext.cpp
    src/Platform/Vulkan/VulkanContext.h
    src/Platform/Vulkan/VulkanDescriptor.cpp
    src/Platform/Vulkan/VulkanDescriptor.h
    src/Platform/Vulkan/VulkanDescriptorAllocator.cpp
    src/Platform/Vulkan/VulkanDescriptorAllocator.h
    src/Platform/Vulkan/VulkanFramebuffer.cpp
    src/Platform/Vulkan/VulkanFramebuffer.h
    src/Platform/Vulkan/VulkanFrameManager.cpp
    src/Platform/Vulkan/VulkanFrameManager.h
    src/Platform/Vulkan/VulkanGraphicsPipeline.cpp
    src/Platform/Vulkan/VulkanGraphicsPipeline.h
    src/Platform/Vulkan/VulkanImGuiLayer.cpp
    src/Platform/Vulkan/VulkanImGuiLayer.h
    src/Platform/Vulkan/VulkanRendererAPI.cpp
    src/Platform/Vulkan/VulkanRendererAPI.h
    src/Platform/Vulkan/VulkanShader.cpp
    src/Platform/Vulkan/VulkanShader.h
    src/Platform/Vulkan/VulkanTexture.cpp
    src/Platform/Vulkan/VulkanTexture.h
    src/Platform/Vulkan/VulkanUniformBuffer.cpp
    src/Platform/Vulkan/VulkanUniformBuffer.h
    src/Platform/Vulkan/VulkanUtils.h

    src/Platform/Windows/WindowsInput.cpp
    src/Platform/Windows/WindowsPlatformUtils.cpp
    src/Platform/Windows/WindowsWindow.cpp
    src/Platform/Windows/WindowsWindow.h

    src/Project/Project.cpp
    src/Project/Project.h
    src/Project/ProjectSerializer.cpp
    src/Project/ProjectSerializer.h

    src/Renderer/Buffer.cpp
    src/Renderer/Buffer.h
    src/Renderer/Camera.h
    src/Renderer/Descriptor.cpp
    src/Renderer/Descriptor.h
    src/Renderer/EditorCamera.cpp
    src/Renderer/EditorCamera.h
    src/Renderer/Framebuffer.cpp
    src/Renderer/Framebuffer.h
    src/Renderer/GraphicsContext.h
    src/Renderer/GraphicsPipeline.cpp
    src/Renderer/GraphicsPipeline.h
    src/Renderer/Renderer.cpp
    src/Renderer/Renderer.h
    src/Renderer/RendererAPI.h
    src/Renderer/Shader.cpp
    src/Renderer/Shader.h
    src/Renderer/SubTexture2D.cpp
    src/Renderer/SubTexture2D.h
    src/Renderer/Texture.cpp
    src/Renderer/Texture.h
    src/Renderer/UniformBuffer.cpp
    src/Renderer/UniformBuffer.h

    src/Scene/Components.h
    src/Scene/Entity.cpp
    src/Scene/Entity.h
    src/Scene/Scene.cpp
    src/Scene/Scene.h
    src/Scene/SceneCamera.cpp
    src/Scene/SceneCamera.h
    src/Scene/SceneSerializer.cpp
    src/Scene/SceneSerializer.h
    src/Scene/ScriptableEntity.h
    src/Scene/ScriptableEntity.cpp

    src/Scripting/ScriptEngine.cpp
    src/Scripting/ScriptEngine.h

    src/Utils/AssetUtils.h
    src/Utils/ColorUtils.h
    src/Utils/PlatformUtils.h
)

add_library(AtlasEngine STATIC ${ATLAS_FILES})
add_dependencies(AtlasEngine CompileShaders)

target_include_directories(AtlasEngine PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

set(ATLAS_ASSET_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets")

target_compile_definitions(AtlasEngine PRIVATE
    ATLAS_SHADER_DIR="${SHADERS_DIR}"
    ENGINE_ASSET_DIR="${ATLAS_ASSET_DIR}"
    ATLAS_SCRIPT_TEMPLATE_DIR="${ATLAS_ASSET_DIR}/scripting/templates"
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