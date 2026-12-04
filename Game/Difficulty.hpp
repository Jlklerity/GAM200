#pragma once
#include <string>

enum class Difficulty
{
	Easy,
	Hard
};

struct DifficultySettings
{
    float speedMultiplier          = 1.0f;
    float alertThresholdMultiplier = 1.0f;
    float lostTimeMultiplier       = 1.0f;
};

// Read function 
bool LoadDifficulty(const std::string& file, DifficultySettings& out);