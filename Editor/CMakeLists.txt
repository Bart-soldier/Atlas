add_executable(AtlasEditor
	EditorApp.cpp
	EditorLayer.cpp
)

target_link_libraries(AtlasEditor PRIVATE
	AtlasEngine
)