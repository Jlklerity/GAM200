/**
 * @file   DifficultyType.hpp
 * @author Damian Lee
 * @brief  Each difficulty's name in JSON files.
 */
#pragma once
#include "Difficulty.hpp"
#include <array>
#include <string_view>
#include <utility>

// Used for enemy tiers and for the difficulty a save file was made on.
inline constexpr std::array<std::pair<Difficulty, std::string_view>, 2> DIFFICULTY_NAMES{ {
    { Difficulty::Easy, "Easy" },
    { Difficulty::Hard, "Hard" },
} };
