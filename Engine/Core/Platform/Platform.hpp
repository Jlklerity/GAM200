/**
 * @file  Platform.hpp
 * @author Jeremy Lim
 * @brief Picks the target platform and includes its SDL2 and OpenGL ES 3.0 headers.
 */
#pragma once

// Picks the target platform and includes its OpenGL ES 3.0 and SDL2 headers.
//   PLATFORM_EMSCRIPTEN - web: WebGL 2.0 via Emscripten + SDL2 (-s USE_SDL=2)
//   PLATFORM_WINDOWS    - desktop: OpenGL ES 3.0 via SDL2 + glad
//   PLATFORM_LINUX      - desktop: OpenGL ES 3.0 via SDL2 + glad
//   PLATFORM_MACOS      - desktop: OpenGL ES 3.0 via SDL2 + glad (compiles; macOS has no native
//                         OpenGL ES, so opening a window needs an SDL built with ANGLE)
//
// Emscripten is checked first: emcc can define other platform macros (e.g. _WIN32) as well.

#if defined(__EMSCRIPTEN__)
#    ifndef PLATFORM_EMSCRIPTEN
#        define PLATFORM_EMSCRIPTEN
#    endif
#elif defined(_WIN32)
#    ifndef PLATFORM_WINDOWS
#        define PLATFORM_WINDOWS
#    endif
#elif defined(__APPLE__)
#    ifndef PLATFORM_MACOS
#        define PLATFORM_MACOS
#    endif
#elif defined(__linux__)
#    ifndef PLATFORM_LINUX
#        define PLATFORM_LINUX
#    endif
#else
#    error "Platform.hpp: unsupported target (expected Emscripten, Windows, macOS or Linux)"
#endif

#ifdef PLATFORM_EMSCRIPTEN
// WebGL2 == ES 3.0. Emscripten links the ES symbols directly, no loader.
#    include <GLES3/gl3.h>
#    include <SDL2/SDL.h>
#    include <emscripten.h>
#else
// Desktop (Windows, Linux, macOS) has no ES symbols of its own: glad supplies the ES 3.0
// entry points, resolved at runtime through SDL_GL_GetProcAddress (see Window.cpp).
#    include <SDL2/SDL.h>
#    include <glad/gles2.h>
#    define PLATFORM_NEEDS_GL_LOADER 1
#endif