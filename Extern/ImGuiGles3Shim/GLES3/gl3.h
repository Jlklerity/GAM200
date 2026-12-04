/**
 * @file  gl3.h
 * @author Damian Lee
 * @brief Lets Dear ImGui's OpenGL ES 3 backend use glad on desktop.
 *
 * With IMGUI_IMPL_OPENGL_ES3 defined, imgui_impl_opengl3.cpp includes <GLES3/gl3.h>. Desktop has no
 * such header: the engine gets its ES 3.0 functions from glad (loaded in Window::Create), so this
 * stand-in points ImGui at the same glad functions. Only the imgui target sees this folder.
 */
#pragma once
#include <glad/gles2.h>
