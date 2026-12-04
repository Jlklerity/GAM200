#pragma once
#include "Core/Platform/Input/InputManager.hpp"
#include "Core/Vector.hpp"
#include "Renderer/Renderer2d/SortingLayer.hpp"
#include "Serializer/JsonUtils.hpp"
#include <optional>
#include <string>
#include <vector>

// How GameScene behaves, read from data/settings/game_settings.json. The values here do nothing on
// their own: until the file has been read there is no text, sound or key, and nothing moves.
struct GameSettings
{
    struct Text
    {
        std::string  Label;
        Vector2      Position{0.0f};
        float        Size  = 1.0f;
        SortingLayer Layer = SortingLayer::UI;
    };

    struct Sound
    {
        std::string Name;
        std::string Path;
        bool        Stream = false;
    };

    // A key that is not in the file does nothing.
    struct Keys
    {
        std::optional<Key> ToggleConsoleLogging;
        std::optional<Key> Save;
        std::optional<Key> Load;
        std::optional<Key> MoveUp;
        std::optional<Key> MoveLeft;
        std::optional<Key> MoveDown;
        std::optional<Key> MoveRight;
        std::optional<Key> HidePlayer;
        std::optional<Key> Quit;
        std::optional<Key> ZoomIn;
        std::optional<Key> ZoomOut;
        std::optional<Key> NoiseRangeUp;
        std::optional<Key> NoiseRangeDown;
        std::optional<Key> MakeNoise;
        std::optional<Key> PlaySound;
    };

    std::string        SaveFile;
    std::string        Font;
    std::vector<Sound> Sounds;

    float FpsRefreshInterval = 1.0f;
    Text  FpsText;
    Text  GameObjectCountText;

    float CameraZoom      = 1.0f;
    float CameraMoveSpeed = 0.0f;
    float CameraZoomStep  = 0.0f;

    float NoiseRange     = 3.0f;
    float NoiseRangeStep = 0.0f;
    float NoiseLoudness  = 0.0f;

    // The sound the PlaySound key plays.
    std::string PlaySoundName;
    int         PlaySoundChannel = 0;
    bool        PlaySoundLoop    = false;

    Keys KeyBindings;

    // Reads the format in data/settings/game_settings.json. Missing keys keep their current value.
    // If anything is malformed, adds messages starting with `path` to `errors`, changes nothing and
    // returns false.
    bool Deserialize(nlohmann::json const& in, std::string const& path, std::vector<std::string>& errors);

    // Reads data/settings/<file_name> (relative to the working directory) with Deserialize. On failure
    // adds the reasons to `errors`, changes nothing and returns false.
    bool Load(std::string const& file_name, std::vector<std::string>& errors);
};
