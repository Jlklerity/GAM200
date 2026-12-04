#include "Difficulty.hpp"
#include <fstream>
#include <nlohmann/json.hpp>

bool LoadDifficulty(const std::string& file, DifficultySettings& out) 
{ 
	std::ifstream stream(file);
	
	if (!stream) 
    { return false; }

	nlohmann::json json;
    try
    {
        json = nlohmann::json::parse(stream);
        out.speedMultiplier          = json.value("speedMultiplier", 1.0f);
        out.alertThresholdMultiplier = json.value("alertThresholdMultiplier", 1.0f);
        out.lostTimeMultiplier       = json.value("lostTimeMultiplier", 1.0f);
    }
    catch (const nlohmann::json::exception&)
    {
        return false;
    }

    return true;
}