add_executable(AtlasEditor
	src/Panels/ContentBrowserPanel.cpp
	src/Panels/ContentBrowserPanel.h
	src/Panels/SceneHierarchyPanel.cpp
	src/Panels/SceneHierarchyPanel.h
	src/Panels/SceneSettingsPanel.cpp
	src/Panels/SceneSettingsPanel.h
	src/Platform/Vulkan/VulkanImGuiImage.cpp
	src/Platform/Vulkan/VulkanImGuiImage.h
	src/Utils/AssetUtils.h
	src/Utils/ImGuiImage.cpp
	src/Utils/ImGuiImage.h
	src/Utils/ImGuiUtils.cpp
	src/Utils/ImGuiUtils.h
	src/EditorApp.cpp
	src/EditorLayer.h
	src/EditorLayer.cpp
)

target_link_libraries(AtlasEditor PRIVATE
	AtlasEngine
)

target_compile_definitions(AtlasEditor PRIVATE
    EDITOR_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

set(MONO_BCL_SRC "${CMAKE_SOURCE_DIR}/Atlas/vendor/mono/lib/4.5")

if(EXISTS "${MONO_BCL_SRC}")
    add_custom_command(TARGET AtlasEditor POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${MONO_BCL_SRC}"
            "$<TARGET_FILE_DIR:AtlasEditor>/mono/lib/4.5"
        COMMENT "Copying Mono 4.5 assemblies next to AtlasEditor"
        VERBATIM
    )
endif()

if(TARGET AtlasScriptCore)
    add_dependencies(AtlasEditor AtlasScriptCore)

    set(SCRIPT_CORE_DLL "${CMAKE_SOURCE_DIR}/Atlas-ScriptCore/bin/$<CONFIG>/Atlas-ScriptCore.dll")
    add_custom_command(TARGET AtlasEditor POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:AtlasEditor>/Scripts"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SCRIPT_CORE_DLL}"
            "$<TARGET_FILE_DIR:AtlasEditor>/Scripts/Atlas-ScriptCore.dll"
        COMMENT "Copying Atlas-ScriptCore.dll to AtlasEditor output"
        VERBATIM
    )
endif()

if(TARGET ExampleProjectScriptApp)
    add_dependencies(AtlasEditor ExampleProjectScriptApp)

    set(EXAMPLE_SCRIPT_DLL "${CMAKE_SOURCE_DIR}/Resources/ExampleProject/Assets/Scripts/Binaries/$<CONFIG>/ExampleProject.dll")
    add_custom_command(TARGET AtlasEditor POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${EXAMPLE_SCRIPT_DLL}"
            "$<TARGET_FILE_DIR:AtlasEditor>/Scripts/ExampleProject.dll"
        COMMENT "Copying ExampleProject.dll to AtlasEditor output"
        VERBATIM
    )
endif()