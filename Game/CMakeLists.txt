file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB_RECURSE GAME_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp")

# Exclude main.cpp from the library.
list(FILTER GAME_SOURCES EXCLUDE REGEX ".*/main\\.cpp$")

if(NOT GAME_SOURCES)
    message(FATAL_ERROR "No .cpp files found in ${CMAKE_CURRENT_SOURCE_DIR}")
endif()

add_library(GameCore STATIC ${GAME_SOURCES} ${GAME_HEADERS})
add_executable(Game main.cpp)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" PREFIX "" FILES ${GAME_SOURCES} ${GAME_HEADERS})

target_include_directories(GameCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(GameCore PUBLIC Engine SDL2::SDL2main FMOD_Studio)
target_link_libraries(Game PRIVATE GameCore Engine SDL2::SDL2main FMOD_Studio)

if(MSVC)
    target_compile_options(Game PRIVATE /W4 /permissive- /MP)
endif()

set(GAME_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>")
set_target_properties(Game PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${GAME_OUTPUT_DIR}")

if(WIN32)
    add_custom_command(TARGET Game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${PROJECT_SOURCE_DIR}/Extern/FMOD/lib/fmod.dll"
            "$<TARGET_FILE_DIR:Game>/fmod.dll"

        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${PROJECT_SOURCE_DIR}/Extern/FMOD/lib/fmodstudio.dll"
            "$<TARGET_FILE_DIR:Game>/fmodstudio.dll"

        COMMENT "Copying FMOD dependencies"
    )
endif()

add_custom_target(CopyAssets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${PROJECT_SOURCE_DIR}/shaders"  "${GAME_OUTPUT_DIR}/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${PROJECT_SOURCE_DIR}/images"   "${GAME_OUTPUT_DIR}/images"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${PROJECT_SOURCE_DIR}/tilemaps" "${GAME_OUTPUT_DIR}/tilemaps"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${PROJECT_SOURCE_DIR}/fonts"    "${GAME_OUTPUT_DIR}/fonts"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${PROJECT_SOURCE_DIR}/data"     "${GAME_OUTPUT_DIR}/data"
	COMMAND ${CMAKE_COMMAND} -E copy_directory "${PROJECT_SOURCE_DIR}/sounds" 	"${GAME_OUTPUT_DIR}/sounds"
    COMMENT "Copying game assets")
add_dependencies(Game CopyAssets) # pressing F5 on Game also runs CopyAssets

set_target_properties(Game PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:Game>")