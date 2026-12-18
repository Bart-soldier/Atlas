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