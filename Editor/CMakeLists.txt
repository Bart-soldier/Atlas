add_executable(AtlasEditor
	EditorApp.cpp
	EditorLayer.cpp
 "Panels/SceneHierarchyPanel.h" "Panels/SceneHierarchyPanel.cpp" "Utils/ImGuiUtils.h" "Utils/ImGuiUtils.cpp")

target_link_libraries(AtlasEditor PRIVATE
	AtlasEngine
)