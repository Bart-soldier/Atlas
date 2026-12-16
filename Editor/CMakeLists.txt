add_executable(AtlasEditor
	"src/EditorApp.cpp"
	"src/EditorLayer.cpp"
	"src/Panels/SceneHierarchyPanel.h"
	"src/Panels/SceneHierarchyPanel.cpp"
	"src/Panels/SceneSettingsPanel.h"
	"src/Panels/SceneSettingsPanel.cpp"
	"src/Panels/ContentBrowserPanel.h"
	"src/Panels/ContentBrowserPanel.cpp"
	"src/Utils/AssetUtils.h"
	"src/Utils/ImGuiUtils.h"
	"src/Utils/ImGuiUtils.cpp"
	"src/Utils/ImGuiImage.h"
	"src/Utils/ImGuiImage.cpp"
	"src/Platform/Vulkan/VulkanImGuiImage.h"
	"src/Platform/Vulkan/VulkanImGuiImage.cpp")

target_link_libraries(AtlasEditor PRIVATE
	AtlasEngine
)

set(EDITOR_ASSET_DIR_RESOLVED "${CMAKE_CURRENT_SOURCE_DIR}/assets")
target_compile_definitions(AtlasEditor PRIVATE
    EDITOR_ASSET_DIR="${EDITOR_ASSET_DIR_RESOLVED}"
)