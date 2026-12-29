cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0 CACHE STRING "Oldest macOS that can run it")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Apple Silicon and Intel in the same program")

project("BaseOpenGL CCC" LANGUAGES C CXX)
if(APPLE)
	enable_language(OBJCXX)
	set(CMAKE_OBJCXX_STANDARD 17)
endif()

# CMake does not allow spaces in target names. The .exe still has the full name.
set(APP_TARGET BaseOpenGL_CCC)

# ---- Global settings --------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Single-config generators (Ninja, Makefiles) need a build type; Visual Studio ignores this.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
	set(CMAKE_BUILD_TYPE Debug CACHE STRING "Debug or Release" FORCE)
endif()

# Shows projects in folders inside the Visual Studio solution explorer
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# Puts the Visual C++ runtime inside the .exe, so an exported game runs without installing anything.
# The policy applies it to the libraries that ask for an old version of CMake too.
set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# ---- Dependencies (GLFW, GLM, Assimp, ImGui, stb, GLAD) ---------------------
include(cmake/Dependencies.cmake)
include(cmake/Licenses.cmake)

# ---- Application ------------------------------------------------------------
# CONFIGURE_DEPENDS: new .h/.cpp files are picked up at the next build
file(GLOB_RECURSE APP_HEADERS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/include/*.h")
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE APP_SHADERS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/resources/shaders/*.glsl")

# src/Core/Platform has one file for each system: only the one of this computer is compiled
list(FILTER APP_SOURCES EXCLUDE REGEX "/src/Core/Platform/")
if(WIN32)
	list(APPEND APP_SOURCES "${CMAKE_SOURCE_DIR}/src/Core/Platform/PlatformWindows.cpp")
elseif(APPLE)
	list(APPEND APP_SOURCES "${CMAKE_SOURCE_DIR}/src/Core/Platform/PlatformMac.mm")
else()
	list(APPEND APP_SOURCES "${CMAKE_SOURCE_DIR}/src/Core/Platform/PlatformLinux.cpp")
endif()

add_executable(${APP_TARGET} ${APP_HEADERS} ${APP_SOURCES} ${APP_SHADERS})

# Generates root_directory.h, so the app finds the project wherever it is started from
configure_file(configuration/root_directory.h.in "${CMAKE_BINARY_DIR}/configuration/root_directory.h" @ONLY)

target_include_directories(${APP_TARGET} PRIVATE
	"${CMAKE_SOURCE_DIR}/include"
	"${CMAKE_BINARY_DIR}/configuration"
)

target_link_libraries(${APP_TARGET} PRIVATE
	glad
	glfw
	glm::glm
	assimp::assimp
	imgui
	stb_image
	miniaudio
	nlohmann_json::nlohmann_json
)

target_compile_definitions(${APP_TARGET} PRIVATE
	GLFW_INCLUDE_NONE       # glad provides the OpenGL functions
	GLM_ENABLE_EXPERIMENTAL
)

if(APPLE)
	target_compile_options(${APP_TARGET} PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
	target_link_libraries(${APP_TARGET} PRIVATE "-framework AppKit" "-framework UniformTypeIdentifiers")
endif()

if(MSVC)
	target_compile_options(${APP_TARGET} PRIVATE /W4 /utf-8 /MP)
	target_compile_definitions(${APP_TARGET} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
else()
	target_compile_options(${APP_TARGET} PRIVATE -Wall -Wextra)
endif()

# No console window behind an exported game. Its messages go to log.txt.
set_target_properties(${APP_TARGET} PROPERTIES WIN32_EXECUTABLE $<CONFIG:Release>)
if(MSVC)
	target_link_options(${APP_TARGET} PRIVATE $<$<CONFIG:Release>:/ENTRY:mainCRTStartup>) # keeps the normal main()
endif()

# The .exe goes to bin/Debug or bin/Release
set_target_properties(${APP_TARGET} PROPERTIES
	OUTPUT_NAME "${PROJECT_NAME}"
	PROJECT_LABEL "${PROJECT_NAME}" # name in the solution explorer
	RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin/$<CONFIG>"
	VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

# F5 in Visual Studio starts the app instead of ALL_BUILD
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT ${APP_TARGET})

# Mirrors the real folder layout in the solution explorer
source_group(TREE "${CMAKE_SOURCE_DIR}" FILES ${APP_HEADERS} ${APP_SOURCES} ${APP_SHADERS})
