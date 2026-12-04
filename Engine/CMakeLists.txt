file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB_RECURSE ENGINE_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp")
    
if(NOT ENGINE_SOURCES)
    message(FATAL_ERROR "No .cpp files found in ${CMAKE_CURRENT_SOURCE_DIR}")
endif()

add_library(Engine STATIC ${ENGINE_SOURCES} ${ENGINE_HEADERS})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" PREFIX "" FILES ${ENGINE_SOURCES} ${ENGINE_HEADERS})

target_include_directories(Engine PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

target_compile_features(Engine PUBLIC cxx_std_20)
if(WIN32)
    target_compile_definitions(Engine PUBLIC PLATFORM_WINDOWS)
endif()

# PUBLIC so Game can include SDL/glm/glad headers through Engine's headers
target_link_libraries(Engine PUBLIC SDL2::SDL2-static glad_gles2 glm::glm stb::stb FMOD_Studio
                                    nlohmann_json::nlohmann_json)

# DevTools overlay (Engine/DevTools): built in Debug and RelWithDebInfo on desktop, left out of
# Release and the web build. PUBLIC so Game sees the same ENGINE_DEVTOOLS as the engine does.
if(TARGET imgui)
    target_link_libraries(Engine PUBLIC imgui)
    target_compile_definitions(Engine PUBLIC "$<$<NOT:$<CONFIG:Release>>:ENGINE_DEVTOOLS>")
    # The JSON editor saves into the project's own data/ folder, not only the copy next to the executable.
    target_compile_definitions(Engine PRIVATE ENGINE_PROJECT_DIR="${PROJECT_SOURCE_DIR}/")
endif()

# PRIVATE: only the engine loads fonts, so game code never sees FreeType's headers.
# The web build gets FreeType from Emscripten instead (-sUSE_FREETYPE=1 in build_web.bat).
target_link_libraries(Engine PRIVATE freetype)

if(MSVC)
    target_compile_options(Engine PRIVATE /W4 /permissive- /MP)
endif()

# Debug builds reload a tile map while the game runs when its CSV is saved, reading it from the
# project's own tilemaps/ folder (see FileSystem::TileMapSourcePath), so tell the engine where it is.
target_compile_definitions(Engine PRIVATE ENGINE_TILEMAP_SOURCE_DIR="${PROJECT_SOURCE_DIR}/tilemaps/")