cmake_minimum_required(VERSION 3.20)
project(ProjectScripts LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(ProjectScripts SHARED
	"${CMAKE_CURRENT_SOURCE_DIR}/_ScriptRegistry.cpp"
)

target_include_directories(ProjectScripts PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}"
)

set(BIN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../bin")
foreach(config IN ITEMS "" "_DEBUG" "_RELEASE")
	set_target_properties(ProjectScripts PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY${config} "${BIN_DIR}"
		LIBRARY_OUTPUT_DIRECTORY${config} "${BIN_DIR}"
		ARCHIVE_OUTPUT_DIRECTORY${config} "${BIN_DIR}"
	)
endforeach()

if(MSVC)
	target_compile_options(ProjectScripts PRIVATE /W3)
else()
	target_compile_options(ProjectScripts PRIVATE -Wall -Wextra)
endif()