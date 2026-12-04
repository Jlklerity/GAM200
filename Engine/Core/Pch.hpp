/**
 * @file  pch.hpp
 * @author Jeremy Lim
 * @brief Common includes shared by most engine files.
 */
#pragma once

// Common includes shared by most engine files.
#include "Logging/Logger.hpp" // before Platform.hpp: Windows headers define a macro named ERROR
#include "Core/Platform/Platform.hpp"

#include <glm/glm.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>
