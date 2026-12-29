# All third-party libraries are declared here.
# Each one is downloaded once from GitHub into build/_deps, and announced
# with a [DOWNLOAD] line first. To upgrade one, change its version below.

include(FetchContent)

set(FETCHCONTENT_QUIET OFF)            # show the git progress
set(FETCHCONTENT_UPDATES_DISCONNECTED ON) # no network access once downloaded

set(GLFW_TAG   3.5.1)
set(GLM_TAG    1.0.3)
set(ASSIMP_TAG v6.0.6)
set(IMGUI_TAG  v1.93.1)
set(JSON_VERSION 3.12.0) # also change its SHA256 below
set(MINIAUDIO_VERSION 0.11.26) # also change its SHA256 below
set(STB_TAG    21866938dc8288aec83f31bb02e655a0d3847cd7) # stb has no releases, so a commit

# Hides warnings coming from library headers (option added in CMake 3.25)
set(FETCH_SYSTEM "")
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.25)
	set(FETCH_SYSTEM SYSTEM)
endif()

# fetch_dependency(<name> <git url> <tag or commit> <shallow ON/OFF>)
macro(fetch_dependency NAME URL TAG SHALLOW)
	if(EXISTS "${FETCHCONTENT_BASE_DIR}/${NAME}-src/.git")
		message(STATUS "[OK]       ${NAME} ${TAG} (already downloaded)")
	else()
		message(STATUS "[DOWNLOAD] ${NAME} ${TAG} from ${URL}")
	endif()

	FetchContent_Declare(${NAME}
		GIT_REPOSITORY ${URL}
		GIT_TAG        ${TAG}
		GIT_SHALLOW    ${SHALLOW}
		GIT_PROGRESS   ON
		GIT_CONFIG     core.longpaths=true
		${FETCH_SYSTEM}
	)
	FetchContent_MakeAvailable(${NAME})
endmacro()

# Everything below is linked statically: no .dll to copy next to the .exe
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# ---- GLFW: window and input -------------------------------------------------
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
fetch_dependency(glfw https://github.com/glfw/glfw.git ${GLFW_TAG} ON)

# ---- GLM: maths -------------------------------------------------------------
fetch_dependency(glm https://github.com/g-truc/glm.git ${GLM_TAG} ON)

# ---- Assimp: model loading --------------------------------------------------
# Only the common formats are compiled, which keeps the first build short.
# To add one: set(ASSIMP_BUILD_<FORMAT>_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_EXPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT                      ON  CACHE BOOL "" FORCE)
foreach(FORMAT OBJ FBX GLTF COLLADA STL PLY)
	set(ASSIMP_BUILD_${FORMAT}_IMPORTER ON CACHE BOOL "" FORCE)
endforeach()
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS        OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES      OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL            OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL_PDB        OFF CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ZLIB         ON  CACHE BOOL "" FORCE)
fetch_dependency(assimp https://github.com/assimp/assimp.git ${ASSIMP_TAG} ON)
if(APPLE)
	# Its zlib takes any Mac for a very old one and removes "fdopen", which breaks the headers of macOS.
	# It only does that when the name is not defined yet.
	target_compile_definitions(zlibstatic PRIVATE fdopen=fdopen)
endif()

# ---- Dear ImGui: debug panel (has no CMakeLists.txt of its own) --------------
fetch_dependency(imgui https://github.com/ocornut/imgui.git ${IMGUI_TAG} ON)
add_library(imgui STATIC
	"${imgui_SOURCE_DIR}/imgui.cpp"
	"${imgui_SOURCE_DIR}/imgui_draw.cpp"
	"${imgui_SOURCE_DIR}/imgui_tables.cpp"
	"${imgui_SOURCE_DIR}/imgui_widgets.cpp"
	"${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp" # text fields with std::string
	"${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp"
	"${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp"
)
target_include_directories(imgui SYSTEM PUBLIC "${imgui_SOURCE_DIR}" "${imgui_SOURCE_DIR}/backends" "${imgui_SOURCE_DIR}/misc/cpp")
target_link_libraries(imgui PUBLIC glfw ${CMAKE_DL_LIBS})
if(WIN32)
	target_link_libraries(imgui PUBLIC opengl32)
endif()

# ---- stb_image: texture loading (single header) -----------------------------
fetch_dependency(stb https://github.com/nothings/stb.git ${STB_TAG} OFF)
add_library(stb_image INTERFACE)
target_include_directories(stb_image SYSTEM INTERFACE "${stb_SOURCE_DIR}")

# ---- nlohmann/json: scene files ---------------------------------------------
# The release archive (110 KB) instead of the very big git repository
set(JSON_URL https://github.com/nlohmann/json/releases/download/v${JSON_VERSION}/json.tar.xz)
if(EXISTS "${FETCHCONTENT_BASE_DIR}/json-src/CMakeLists.txt")
	message(STATUS "[OK]       json ${JSON_VERSION} (already downloaded)")
else()
	message(STATUS "[DOWNLOAD] json ${JSON_VERSION} from ${JSON_URL}")
endif()
if(POLICY CMP0135)
	cmake_policy(SET CMP0135 NEW) # extracted files get the current date
endif()
FetchContent_Declare(json
	URL      ${JSON_URL}
	URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa
	${FETCH_SYSTEM}
)
FetchContent_MakeAvailable(json)

# ---- miniaudio: sounds (wav, mp3, flac, and ogg with stb_vorbis) -------------
# One file of 4 MB, instead of the whole git repository
set(MINIAUDIO_URL https://raw.githubusercontent.com/mackron/miniaudio/${MINIAUDIO_VERSION}/miniaudio.h)
if(EXISTS "${FETCHCONTENT_BASE_DIR}/miniaudio-src/miniaudio.h")
	message(STATUS "[OK]       miniaudio ${MINIAUDIO_VERSION} (already downloaded)")
else()
	message(STATUS "[DOWNLOAD] miniaudio ${MINIAUDIO_VERSION} from ${MINIAUDIO_URL}")
endif()
FetchContent_Declare(miniaudio
	URL      ${MINIAUDIO_URL}
	URL_HASH SHA256=6b376c7fbb1352ba1e0e432ab66069b335ea9405e45cb6c30b97ef0f3c9c3e0e
	DOWNLOAD_NO_EXTRACT ON
)
FetchContent_MakeAvailable(miniaudio)
add_library(miniaudio STATIC "${CMAKE_SOURCE_DIR}/dependencies/miniaudio/miniaudio.c")
target_include_directories(miniaudio SYSTEM PUBLIC "${miniaudio_SOURCE_DIR}" PRIVATE "${stb_SOURCE_DIR}")
target_compile_definitions(miniaudio PUBLIC MA_NO_ENCODING MA_NO_GENERATION)
if(MSVC)
	target_compile_options(miniaudio PRIVATE /W0)
else()
	target_compile_options(miniaudio PRIVATE -w)
endif()
if(UNIX)
	target_link_libraries(miniaudio PUBLIC pthread m ${CMAKE_DL_LIBS})
endif()

# ---- GLAD: OpenGL 4.5 core functions ----------------------------------------
# Generated code, stored in the project, so there is nothing to download.
add_library(glad STATIC
	"${CMAKE_SOURCE_DIR}/dependencies/GLAD/src/glad.c"
	"${CMAKE_SOURCE_DIR}/dependencies/GLAD/include/glad/glad.h"
)
target_include_directories(glad SYSTEM PUBLIC "${CMAKE_SOURCE_DIR}/dependencies/GLAD/include")

# Groups the libraries under "Dependencies" in the solution explorer
foreach(LIB glfw glm assimp zlibstatic imgui miniaudio glad update_mappings uninstall)
	if(TARGET ${LIB})
		get_target_property(LIB_ALIASED ${LIB} ALIASED_TARGET)
		if(NOT LIB_ALIASED)
			set_target_properties(${LIB} PROPERTIES FOLDER "Dependencies")
		endif()
	endif()
endforeach()
