// Serialize/Deserialize for every game component, kept together in one file. Each component
// still serializes itself (they are member functions, declared in each component's header), but
// all the JSON code lives here. Engine components are in Engine/Serializer/ComponentSerialization.cpp.
#include "Enemy.hpp"
#include "Item.hpp"
#include "DifficultyType.hpp"
#include "GameSettings.hpp"
#include "Serializer/JsonUtils.hpp"
#include "Serializer/SceneSerializer.hpp"
#include "Serializer/SortingLayerNames.hpp"

namespace
{
    constexpr std::array<std::pair<EnemyType, std::string_view>, 3> TYPE_NAMES{ {
        { EnemyType::Normal, "Normal" },
        { EnemyType::Aggressive, "Aggressive" },
        { EnemyType::Avoidant, "Avoidant" },
    } };

    constexpr std::array<std::pair<EnemyState, std::string_view>, 5> STATE_NAMES{ {
        { EnemyState::Idle, "Idle" },
        { EnemyState::Chase, "Chase" },
        { EnemyState::Flee, "Flee" },
        { EnemyState::Return, "Return" },
        { EnemyState::Drive, "Drive" },
    } };

    constexpr std::array<std::pair<Key, std::string_view>, 49> KEY_NAMES{ {
        { Key::A, "A" }, { Key::B, "B" }, { Key::C, "C" }, { Key::D, "D" }, { Key::E, "E" }, { Key::F, "F" },
        { Key::G, "G" }, { Key::H, "H" }, { Key::I, "I" }, { Key::J, "J" }, { Key::K, "K" }, { Key::L, "L" },
        { Key::M, "M" }, { Key::N, "N" }, { Key::O, "O" }, { Key::P, "P" }, { Key::Q, "Q" }, { Key::R, "R" },
        { Key::S, "S" }, { Key::T, "T" }, { Key::U, "U" }, { Key::V, "V" }, { Key::W, "W" }, { Key::X, "X" },
        { Key::Y, "Y" }, { Key::Z, "Z" },
        { Key::Up, "Up" }, { Key::Down, "Down" }, { Key::Left, "Left" }, { Key::Right, "Right" },
        { Key::Num0, "Num0" }, { Key::Num1, "Num1" }, { Key::Num2, "Num2" }, { Key::Num3, "Num3" },
        { Key::Num4, "Num4" }, { Key::Num5, "Num5" }, { Key::Num6, "Num6" }, { Key::Num7, "Num7" },
        { Key::Num8, "Num8" }, { Key::Num9, "Num9" },
        { Key::Escape, "Escape" }, { Key::Enter, "Enter" }, { Key::Backspace, "Backspace" },
        { Key::LeftControl, "LeftControl" }, { Key::RightControl, "RightControl" },
        { Key::LeftShift, "LeftShift" }, { Key::RightShift, "RightShift" },
        { Key::ScrollUp, "ScrollUp" }, { Key::ScrollDown, "ScrollDown" },
    } };

    // Sound channels are numbered by the game; a number above this is a mistake.
    constexpr std::size_t MAX_SOUND_CHANNEL = 1024;

    // Adds "path.key: must be above 0" and returns false if `value` isn't.
    bool CheckAboveZero(float value, char const* key, std::string const& path, ErrorList& errors)
    {
        if (value > 0.0f)
        {
            return true;
        }
        errors.push_back(path + "." + key + ": must be above 0");
        return false;
    }

    // Adds "path.key: must not be negative" and returns false if `value` is.
    bool CheckNotNegative(float value, char const* key, std::string const& path, ErrorList& errors)
    {
        if (value >= 0.0f)
        {
            return true;
        }
        errors.push_back(path + "." + key + ": must not be negative");
        return false;
    }

    // Reads the section `in[key]`, if there is one, into `out`.
    bool ReadText(nlohmann::json const& in, char const* key, GameSettings::Text& out, std::string const& path,
                  ErrorList& errors)
    {
        auto const section = in.find(key);
        if (section == in.end())
        {
            return true;
        }
        std::string const text_path = path + "." + key;
        if (!JsonUtils::CheckKeys(*section, { "label", "position", "size", "layer" }, text_path, errors))
        {
            return false;
        }

        bool ok = JsonUtils::ReadString(*section, "label", out.Label, text_path, errors);
        ok      = JsonUtils::ReadVector2(*section, "position", out.Position, text_path, errors) && ok;
        ok      = JsonUtils::ReadFloat(*section, "size", out.Size, text_path, errors) && ok;
        ok      = JsonUtils::ReadEnum(*section, "layer", out.Layer, SORTING_LAYER_NAMES, text_path, errors) && ok;
        return CheckAboveZero(out.Size, "size", text_path, errors) && ok;
    }

    // Reads the list `in["sounds"]`, if there is one, into `out`. Every sound needs a name and a path.
    bool ReadSounds(nlohmann::json const& in, std::vector<GameSettings::Sound>& out, std::string const& path,
                    ErrorList& errors)
    {
        auto const list = in.find("sounds");
        if (list == in.end())
        {
            return true;
        }
        if (!list->is_array())
        {
            errors.push_back(path + ".sounds: expected an array, got " + list->dump());
            return false;
        }

        out.clear();
        bool ok = true;
        for (std::size_t i = 0; i < list->size(); ++i)
        {
            std::string const     sound_path = path + ".sounds[" + std::to_string(i) + "]";
            nlohmann::json const& entry     = (*list)[i];
            if (!JsonUtils::CheckKeys(entry, { "name", "path", "stream" }, sound_path, errors))
            {
                ok = false;
                continue;
            }
            GameSettings::Sound sound;
            bool read = JsonUtils::ReadString(entry, "name", sound.Name, sound_path, errors);
            read      = JsonUtils::ReadString(entry, "path", sound.Path, sound_path, errors) && read;
            read      = JsonUtils::ReadBool(entry, "stream", sound.Stream, sound_path, errors) && read;
            if (read && (sound.Name.empty() || sound.Path.empty()))
            {
                errors.push_back(sound_path + ": needs a name and a path");
                read = false;
            }
            if (read)
            {
                out.push_back(std::move(sound));
            }
            ok = read && ok;
        }
        return ok;
    }

    // Reads the section `in["keys"]`, if there is one, into `out`.
    bool ReadKeys(nlohmann::json const& in, GameSettings::Keys& out, std::string const& path, ErrorList& errors)
    {
        auto const section = in.find("keys");
        if (section == in.end())
        {
            return true;
        }
        std::string const keys_path = path + ".keys";
        if (!JsonUtils::CheckKeys(*section,
                                  { "toggleConsoleLogging", "save", "load", "moveUp", "moveLeft", "moveDown",
                                    "moveRight", "hidePlayer", "quit", "zoomIn", "zoomOut", "noiseRangeUp",
                                    "noiseRangeDown", "makeNoise", "playSound" },
                                  keys_path, errors))
        {
            return false;
        }

        bool       ok      = true;
        auto const read_key = [&](char const* action, std::optional<Key>& key)
        {
            if (!section->contains(action))
            {
                return;
            }
            Key read{};
            if (JsonUtils::ReadEnum(*section, action, read, KEY_NAMES, keys_path, errors))
            {
                key = read;
            }
            else
            {
                ok = false;
            }
        };
        read_key("toggleConsoleLogging", out.ToggleConsoleLogging);
        read_key("save", out.Save);
        read_key("load", out.Load);
        read_key("moveUp", out.MoveUp);
        read_key("moveLeft", out.MoveLeft);
        read_key("moveDown", out.MoveDown);
        read_key("moveRight", out.MoveRight);
        read_key("hidePlayer", out.HidePlayer);
        read_key("quit", out.Quit);
        read_key("zoomIn", out.ZoomIn);
        read_key("zoomOut", out.ZoomOut);
        read_key("noiseRangeUp", out.NoiseRangeUp);
        read_key("noiseRangeDown", out.NoiseRangeDown);
        read_key("makeNoise", out.MakeNoise);
        read_key("playSound", out.PlaySound);
        return ok;
    }
}

void EnemyStats::Serialize(nlohmann::json& out) const
{
    out = { { "type", JsonUtils::NameOf(type, TYPE_NAMES) },
            { "speed", speed },
            { "detectRange", detectRange },
            { "lostTime", lostTime },
            { "arriveDistance", arriveDistance },
            { "repathInterval", repathInterval },
            { "alertThreshold", alertThreshold },
            { "suspiciousThreshold", suspiciousThreshold } };
}


bool EnemyStats::Deserialize(nlohmann::json const& in, std::string const& path, std::vector<std::string>& errors)
{
    // Read into a copy, so half-valid stats change nothing.
    EnemyStats read = *this;
    bool ok = JsonUtils::CheckKeys(
        in,
        { "type", "speed", "detectRange", "lostTime", "arriveDistance", "repathInterval", "alertThreshold",
          "suspiciousThreshold" },
        path, errors);
    if (!in.is_object())
    {
        return false;
    }
    ok = JsonUtils::ReadEnum(in, "type", read.type, TYPE_NAMES, path, errors) && ok;
    ok = JsonUtils::ReadFloat(in, "speed", read.speed, path, errors) && ok;
    ok = JsonUtils::ReadFloat(in, "detectRange", read.detectRange, path, errors) && ok;
    ok = JsonUtils::ReadFloat(in, "lostTime", read.lostTime, path, errors) && ok;
    ok = JsonUtils::ReadFloat(in, "arriveDistance", read.arriveDistance, path, errors) && ok;
    ok = JsonUtils::ReadFloat(in, "repathInterval", read.repathInterval, path, errors) && ok;
    ok = JsonUtils::ReadFloat(in, "alertThreshold", read.alertThreshold, path, errors) && ok;
    ok = JsonUtils::ReadFloat(in, "suspiciousThreshold", read.suspiciousThreshold, path, errors) && ok;
    if (ok)
    {
        *this = read;
    }
    return ok;
}

void Enemy::Serialize(nlohmann::json& out) const
{
    out = nlohmann::json::object();
    // The stats before difficulty, which the game applies again after loading.
    m_baseStats.Serialize(out["stats"]);
    out["state"]        = JsonUtils::NameOf(m_state, STATE_NAMES);
    out["home"]         = JsonUtils::ToJson(m_home);
    out["lastKnownPos"] = JsonUtils::ToJson(m_lastKnownPos);
    out["lostTimer"]    = m_lostTimer;
    out["objective"]    = m_objective;
    out["tier"]         = JsonUtils::NameOf(m_minTier, DIFFICULTY_NAMES);
    out["maxTier"]      = JsonUtils::NameOf(m_maxTier, DIFFICULTY_NAMES);
}

bool Enemy::Deserialize(nlohmann::json const& in, std::string const& path, std::vector<std::string>& errors)
{
    if (!JsonUtils::CheckKeys(in, {"stats", "state", "home", "lastKnownPos", "lostTimer", "tier", "maxTier", "objective"}, path,
                              errors))
    {
        return false;
    }

    // Read into copies, so a half-valid enemy changes nothing.
    std::string objective    = m_objective;
    EnemyStats stats        = m_baseStats;
    EnemyState state        = m_state;
    Vector2    home         = m_home;
    Vector2    last_known_pos = m_lastKnownPos;
    float      lost_timer    = m_lostTimer;
    Difficulty tier         = m_minTier;
    Difficulty max_tier      = m_maxTier;

    bool ok = !in.contains("stats") || stats.Deserialize(in["stats"], path + ".stats", errors);
    ok      = JsonUtils::ReadEnum(in, "state", state, STATE_NAMES, path, errors) && ok;
    ok      = JsonUtils::ReadVector2(in, "home", home, path, errors) && ok;
    ok      = JsonUtils::ReadVector2(in, "lastKnownPos", last_known_pos, path, errors) && ok;
    ok      = JsonUtils::ReadFloat(in, "lostTimer", lost_timer, path, errors) && ok;
    ok      = JsonUtils::ReadString(in, "objective", objective, path, errors) && ok;
    ok      = JsonUtils::ReadEnum(in, "tier", tier, DIFFICULTY_NAMES, path, errors) && ok;
    ok      = JsonUtils::ReadEnum(in, "maxTier", max_tier, DIFFICULTY_NAMES, path, errors) && ok;

    if (!ok)
    {
        return false;
    }

    m_stats        = stats;
    m_baseStats    = stats;
    m_state        = state;
    m_home         = home;
    m_lastKnownPos = last_known_pos;
    m_lostTimer    = lost_timer;
    m_minTier      = tier;
    m_maxTier      = max_tier;
    m_objective    = objective;
    // The old path belonged to the old position: find a new one on the next Update.
    m_path.clear();
    m_pathId      = 0;
    m_repathTimer = 0.0f;
    return true;
}




bool GameSettings::Deserialize(nlohmann::json const& in, std::string const& path, std::vector<std::string>& errors)
{
    bool ok = JsonUtils::CheckKeys(in,
                                   { "saveFile", "font", "sounds", "fpsRefreshInterval", "fpsText",
                                     "gameObjectCountText", "camera", "noise", "playSound", "keys" },
                                   path, errors);
    if (!in.is_object())
    {
        return false;
    }

    // Read into a copy, so half-valid settings change nothing.
    GameSettings read = *this;
    ok = JsonUtils::ReadString(in, "saveFile", read.SaveFile, path, errors) && ok;
    ok = JsonUtils::ReadString(in, "font", read.Font, path, errors) && ok;
    ok = ReadSounds(in, read.Sounds, path, errors) && ok;
    ok = JsonUtils::ReadFloat(in, "fpsRefreshInterval", read.FpsRefreshInterval, path, errors) && ok;
    ok = CheckAboveZero(read.FpsRefreshInterval, "fpsRefreshInterval", path, errors) && ok;
    ok = ReadText(in, "fpsText", read.FpsText, path, errors) && ok;
    ok = ReadText(in, "gameObjectCountText", read.GameObjectCountText, path, errors) && ok;
    ok = ReadKeys(in, read.KeyBindings, path, errors) && ok;

    if (auto const camera = in.find("camera"); camera != in.end())
    {
        std::string const camera_path = path + ".camera";
        if (JsonUtils::CheckKeys(*camera, { "zoom", "moveSpeed", "zoomStep" }, camera_path, errors))
        {
            ok = JsonUtils::ReadFloat(*camera, "zoom", read.CameraZoom, camera_path, errors) && ok;
            ok = JsonUtils::ReadFloat(*camera, "moveSpeed", read.CameraMoveSpeed, camera_path, errors) && ok;
            ok = JsonUtils::ReadFloat(*camera, "zoomStep", read.CameraZoomStep, camera_path, errors) && ok;
            ok = CheckAboveZero(read.CameraZoom, "zoom", camera_path, errors) && ok;
            ok = CheckNotNegative(read.CameraMoveSpeed, "moveSpeed", camera_path, errors) && ok;
            ok = CheckNotNegative(read.CameraZoomStep, "zoomStep", camera_path, errors) && ok;
        }
        else
        {
            ok = false;
        }
    }

    if (auto const noise = in.find("noise"); noise != in.end())
    {
        std::string const noise_path = path + ".noise";
        if (JsonUtils::CheckKeys(*noise, { "range", "rangeStep", "loudness" }, noise_path, errors))
        {
            ok = JsonUtils::ReadFloat(*noise, "range", read.NoiseRange, noise_path, errors) && ok;
            ok = JsonUtils::ReadFloat(*noise, "rangeStep", read.NoiseRangeStep, noise_path, errors) && ok;
            ok = JsonUtils::ReadFloat(*noise, "loudness", read.NoiseLoudness, noise_path, errors) && ok;
            ok = CheckNotNegative(read.NoiseRange, "range", noise_path, errors) && ok;
            ok = CheckNotNegative(read.NoiseRangeStep, "rangeStep", noise_path, errors) && ok;
            ok = CheckNotNegative(read.NoiseLoudness, "loudness", noise_path, errors) && ok;
        }
        else
        {
            ok = false;
        }
    }

    if (auto const play_sound = in.find("playSound"); play_sound != in.end())
    {
        std::string const play_path = path + ".playSound";
        if (JsonUtils::CheckKeys(*play_sound, { "name", "channel", "loop" }, play_path, errors))
        {
            std::size_t channel = static_cast<std::size_t>(read.PlaySoundChannel);
            ok = JsonUtils::ReadString(*play_sound, "name", read.PlaySoundName, play_path, errors) && ok;
            ok = JsonUtils::ReadIndex(*play_sound, "channel", MAX_SOUND_CHANNEL, channel, play_path, errors) && ok;
            ok = JsonUtils::ReadBool(*play_sound, "loop", read.PlaySoundLoop, play_path, errors) && ok;
            read.PlaySoundChannel = static_cast<int>(channel);
        }
        else
        {
            ok = false;
        }
    }

    if (ok)
    {
        *this = std::move(read);
    }
    return ok;
}

bool GameSettings::Load(std::string const& file_name, std::vector<std::string>& errors)
{
    std::string const                   path = "data/settings/" + file_name;
    std::optional<nlohmann::json> const json = SceneSerializer::ReadFile(path, errors);
    return json && Deserialize(*json, file_name, errors);
}





void Item::Serialize(nlohmann::json& out) const
{
    out = {
        {"item", m_item}, {"itemid", m_itemid}, {"value", m_value}, {"radius", m_radius}, {"collected", m_collected}};
}

bool Item::Deserialize(nlohmann::json const& in, std::string const& path, std::vector<std::string>& errors)
{
    if (!JsonUtils::CheckKeys(in, {"item", "itemid", "value", "radius", "collected"}, path, errors))
    {
        return false;
    }

  std::string item      = m_item;
  std::string itemid    = m_itemid;
  float       value     = static_cast<float>(m_value);
  float       radius    = m_radius;
  bool        collected = m_collected;

  bool ok = JsonUtils::ReadString(in, "item", item, path, errors);
  ok      = JsonUtils::ReadString(in, "itemid", itemid, path, errors) && ok;
  ok      = JsonUtils::ReadFloat(in, "value", value, path, errors) && ok;
  ok      = JsonUtils::ReadFloat(in, "radius", radius, path, errors) && ok;
  ok      = JsonUtils::ReadBool(in, "collected", collected, path, errors) && ok;

if (!ok)
{
    return false;
}

m_item                                    = item;
m_itemid                                  = itemid;
m_value                                   = static_cast<int>(value);
m_radius                                  = radius;
m_collected                               = collected;
m_gameobject->GetSpriteRenderer().Visible = !m_collected;

return true;
}


