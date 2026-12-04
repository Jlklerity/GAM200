/**
 * @file  Vector.hpp
 * @author Jeremy Lim
 * @brief Unity-style names for the engine's vector types.
 */
#pragma once
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <glm/mat4x4.hpp>

// These are the same types as glm's, only with Unity's names, so they work with every glm
// function and operator and with existing engine code that uses glm::vec2, with no conversions.
using Vector2    = glm::vec2;  // like Unity's Vector2: float x, y (positions, sizes, UVs)
using Vector2Int = glm::ivec2; // like Unity's Vector2Int: int x, y (grid cells)
using Vector3    = glm::vec3;
using Vector3Int = glm::ivec3;
using Vector4	 = glm::vec4;
using Vector4Int = glm::ivec4;
using Matrix4x4  = glm::mat4;