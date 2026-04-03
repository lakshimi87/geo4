cmake_minimum_required(VERSION 3.14)
project(geo4 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Fetch GLFW automatically for cross-platform window/OpenGL context
include(FetchContent)
FetchContent_Declare(
	glfw
	GIT_REPOSITORY https://github.com/glfw/glfw.git
	GIT_TAG 3.4
)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

find_package(OpenGL REQUIRED)

add_executable(geo4
	src/main.cpp
	src/polytope.cpp
)

target_include_directories(geo4 PRIVATE src)
target_link_libraries(geo4 PRIVATE glfw OpenGL::GL)

# Suppress OpenGL deprecation warnings on macOS
if(APPLE)
	target_compile_definitions(geo4 PRIVATE GL_SILENCE_DEPRECATION)
endif()
