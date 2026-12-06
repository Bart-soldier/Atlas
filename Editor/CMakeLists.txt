add_executable(AtlasEditor
	EditorApp.cpp
	EditorLayer.cpp
	"Panels/SceneHierarchyPanel.h"
	"Panels/SceneHierarchyPanel.cpp"
	"Utils/AssetUtils.h"
	"Utils/ImGuiUtils.h"
	"Utils/ImGuiUtils.cpp"
	"Utils/ImGuiImage.h"
	"Utils/ImGuiImage.cpp"
	"Platform/Vulkan/VulkanImGuiImage.h"
	"Platform/Vulkan/VulkanImGuiImage.cpp")

target_link_libraries(AtlasEditor PRIVATE
	AtlasEngine
)

set(EDITOR_ASSET_DIR_RESOLVED "${CMAKE_CURRENT_SOURCE_DIR}/assets")
target_compile_definitions(AtlasEditor PRIVATE
    EDITOR_ASSET_DIR="${EDITOR_ASSET_DIR_RESOLVED}"
)