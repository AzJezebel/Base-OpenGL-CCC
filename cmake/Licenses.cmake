# Gathers the licenses of the libraries in one file, copied into each exported game.
# They are free to use, on the condition of including these texts.

set(LICENSES_FILE "${CMAKE_BINARY_DIR}/LICENSES.txt")

file(GLOB LICENSE_SOURCES
	"${glfw_SOURCE_DIR}/LICENSE.md"
	"${glm_SOURCE_DIR}/copying.txt"
	"${imgui_SOURCE_DIR}/LICENSE.txt"
	"${json_SOURCE_DIR}/LICENSE.MIT"
	"${stb_SOURCE_DIR}/LICENSE"
	"${assimp_SOURCE_DIR}/LICENSE"
	"${assimp_SOURCE_DIR}/contrib/*/LICENSE*"
	"${assimp_SOURCE_DIR}/contrib/*/[Ll]icense*"
)
list(FILTER LICENSE_SOURCES EXCLUDE REGEX "contrib/(googletest|draco)/") # not in the program
list(REMOVE_DUPLICATES LICENSE_SOURCES)

set(LICENSES_TEXT "This game uses the following libraries.\n\nglad: generated code, public domain.\nminiaudio: David Reid, public domain.\nProggyClean and ProggyTiny fonts: Copyright (c) 2004, 2005 Tristan Grimmer, MIT license.\n")
foreach(SOURCE ${LICENSE_SOURCES})
	get_filename_component(FOLDER "${SOURCE}" DIRECTORY)
	get_filename_component(NAME "${FOLDER}" NAME)
	string(REGEX REPLACE "-src$" "" NAME "${NAME}")
	file(READ "${SOURCE}" TEXT)
	string(APPEND LICENSES_TEXT "\n\n================ ${NAME} ================\n\n${TEXT}")
endforeach()
file(READ "${CMAKE_SOURCE_DIR}/resources/fonts/Cinzel-LICENSE.txt" TEXT)
string(APPEND LICENSES_TEXT "\n\n================ Cinzel font ================\n\n${TEXT}")
file(READ "${CMAKE_SOURCE_DIR}/resources/fonts/Inter-LICENSE.txt" TEXT)
string(APPEND LICENSES_TEXT "\n\n================ Inter font ================\n\n${TEXT}")
file(WRITE "${LICENSES_FILE}" "${LICENSES_TEXT}")
