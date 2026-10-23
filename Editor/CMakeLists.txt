add_executable(AtlasEditor
	EditorApp.cpp
)

target_link_libraries(AtlasEditor PRIVATE
	AtlasEngine
)