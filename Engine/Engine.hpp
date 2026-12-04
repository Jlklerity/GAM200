/**
 * @file  Engine.hpp
 * @author Jeremy Lim
 * @brief Public umbrella header: everything game code needs from the engine.
 */
#pragma once

// Everything game code needs from the engine. Engine-internal headers (Shader, SpriteBatch,
// FileSystem, ...) are deliberately left out.
#include "Core/Application.hpp"
#include "Components/Scene.hpp"
#include "GameObjects/GridObject.hpp"
#include "GameObjects/GameObject.hpp"
#include "GameObjects/TileMapObject.hpp"
#include "Core/Vector.hpp"
#include "Components/SpriteRenderer.hpp"
#include "Components/Transform.hpp"
#include "GameObjects/TextObject.hpp"
#include "Renderer/Texture/Texture.hpp"
#include "Core/Platform/Input/InputManager.hpp"
#include "Renderer/Renderer2d/Renderer2D.hpp"
#include "Components/Camera2D.hpp"
#include "Core/TileSystem/TileMapRegistry.hpp"
