# ===========================================================================
# ImportDependencies.cmake
#
# Downloads SDL2 + glad (OpenGL ES 3.0 loader) + FreeType for the desktop build.
# Android and Emscripten have built-in GL support and skip this.
# ===========================================================================

include(FetchContent)

function(importDependencies)

    if(ANDROID)
        return()
    endif()

    # SDL2 -- NOT "master", which is SDL3 now. Verified tag: release-2.32.10
    message(STATUS "[ImportDependencies] Fetching SDL2 ...")
    FetchContent_Declare(
        SDL2
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG        release-2.32.10
        GIT_SHALLOW    TRUE
    )
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON  CACHE BOOL "" FORCE)
    set(SDL_TEST   OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(SDL2)

    # glad2 generates the OpenGL ES 3.0 loader. Needs Python on PATH, and
    # network access on the first configure (it downloads the Khronos specs).
    message(STATUS "[ImportDependencies] Fetching glad2 ...")
    FetchContent_Declare(
        glad
        GIT_REPOSITORY https://github.com/Dav1dde/glad.git
        GIT_TAG        v2.0.8
        GIT_SHALLOW    TRUE
        SOURCE_SUBDIR  cmake
    )
    FetchContent_MakeAvailable(glad)

    # Creates target 'glad_gles2' exposing <glad/gles2.h> and gladLoadGLES2().
    glad_add_library(glad_gles2 REPRODUCIBLE API gles2=3.0)
	
    message(STATUS "[ImportDependencies] Fetching GLM ...")
    FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.1
    GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(glm)
    message(STATUS "[ImportDependencies] All desktop dependencies ready.")

    # stb is header-only and has no CMakeLists.txt, so MakeAvailable just
    # downloads it. Expose it as an INTERFACE target that carries the include path.
    message(STATUS "[ImportDependencies] Fetching stb ...")
    FetchContent_Declare(
        stb
        GIT_REPOSITORY https://github.com/nothings/stb.git
        GIT_TAG        master
        UPDATE_DISCONNECTED TRUE
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(stb)

    add_library(stb INTERFACE)
    target_include_directories(stb SYSTEM INTERFACE "${stb_SOURCE_DIR}")
    add_library(stb::stb ALIAS stb)

    # FreeType turns font files (.ttf, .otf) into images of each letter, for drawing text.
    # Only the core library is needed: its optional extras (zlib, bzip2, PNG, HarfBuzz, Brotli)
    # are turned off, so nothing else has to be downloaded or installed. Verified tag: VER-2-13-3
    # Creates target 'freetype' exposing <ft2build.h>.
    message(STATUS "[ImportDependencies] Fetching FreeType ...")
    FetchContent_Declare(
        freetype
        GIT_REPOSITORY https://github.com/freetype/freetype.git
        GIT_TAG        VER-2-13-3
        GIT_SHALLOW    TRUE
    )
    set(FT_DISABLE_ZLIB     ON CACHE BOOL "" FORCE)
    set(FT_DISABLE_BZIP2    ON CACHE BOOL "" FORCE)
    set(FT_DISABLE_PNG      ON CACHE BOOL "" FORCE)
    set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)
    set(FT_DISABLE_BROTLI   ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(freetype)

    # nlohmann/json reads and writes saved scenes. Header-only; the release tarball holds just the
    # headers and CMake files, not the whole repository.
    # Creates target 'nlohmann_json::nlohmann_json' exposing <nlohmann/json.hpp>.
    message(STATUS "[ImportDependencies] Fetching nlohmann/json ...")
    FetchContent_Declare(
        json
        URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(json)

    # Dear ImGui draws the DevTools overlay (Engine/DevTools). Desktop only. The docking branch lets
    # panels dock to the window edges. ImGui has no CMakeLists.txt, so MakeAvailable only downloads it
    # and the 'imgui' target is built here from its sources plus the SDL2 and OpenGL3 backends.
    if(NOT EMSCRIPTEN)
        message(STATUS "[ImportDependencies] Fetching Dear ImGui ...")
        FetchContent_Declare(
            imgui
            GIT_REPOSITORY https://github.com/ocornut/imgui.git
            GIT_TAG        v1.92.9b-docking
            GIT_SHALLOW    TRUE
        )
        FetchContent_MakeAvailable(imgui)

        add_library(imgui STATIC
            "${imgui_SOURCE_DIR}/imgui.cpp"
            "${imgui_SOURCE_DIR}/imgui_demo.cpp"
            "${imgui_SOURCE_DIR}/imgui_draw.cpp"
            "${imgui_SOURCE_DIR}/imgui_tables.cpp"
            "${imgui_SOURCE_DIR}/imgui_widgets.cpp"
            "${imgui_SOURCE_DIR}/backends/imgui_impl_sdl2.cpp"
            "${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp"
            "${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp")   # InputText with std::string
        target_include_directories(imgui SYSTEM PUBLIC
            "${imgui_SOURCE_DIR}"
            "${imgui_SOURCE_DIR}/backends"
            "${imgui_SOURCE_DIR}/misc/cpp")
        # The OpenGL3 backend in ES 3 mode includes <GLES3/gl3.h>; this shim forwards it to glad.
        target_include_directories(imgui PRIVATE "${PROJECT_SOURCE_DIR}/Extern/ImGuiGles3Shim")
        target_compile_definitions(imgui PRIVATE IMGUI_IMPL_OPENGL_ES3)
        target_link_libraries(imgui PUBLIC SDL2::SDL2-static PRIVATE glad_gles2)
        set_target_properties(imgui PROPERTIES FOLDER "Extern")
    endif()

endfunction()
