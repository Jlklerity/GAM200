/**
 * @file  JsonUtils.hpp
 * @brief Small helpers for components reading themselves from JSON, with readable error messages.
 */
#pragma once
#include "Core/Vector.hpp"
#include <nlohmann/json.hpp>
#include <array>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Reasons a saved scene could not be loaded, one readable message each, for example
// "gameobjects[2].sprite.layer: 'Middle' is not one of Floor, FloorDecals, Objects, Overhead, UI".
using ErrorList = std::vector<std::string>;

// Every Read* function reads `object[key]` into `out` if the key is there. A missing key leaves
// `out` unchanged and is fine. A value of the wrong type adds a message starting with `path` to
// `errors`, leaves `out` unchanged and returns false.
namespace JsonUtils
{
    // Adds a message for every key of `object` not in `allowed`, so a typo is reported, not
    // silently ignored. Also reports `object` not being an object at all. Returns false if anything was wrong.
    bool CheckKeys(nlohmann::json const& object, std::initializer_list<std::string_view> allowed,
                   std::string const& path, ErrorList& errors);

    bool ReadBool(nlohmann::json const& object, char const* key, bool& out, std::string const& path,
                  ErrorList& errors);
    bool ReadFloat(nlohmann::json const& object, char const* key, float& out, std::string const& path,
                   ErrorList& errors);
    bool ReadString(nlohmann::json const& object, char const* key, std::string& out, std::string const& path,
                    ErrorList& errors);
    // Reads a whole number from 0 to count - 1, for example the position of a GameObject in the scene.
    bool ReadIndex(nlohmann::json const& object, char const* key, std::size_t count, std::size_t& out,
                   std::string const& path, ErrorList& errors);
    // Reads [x, y].
    bool ReadVector2(nlohmann::json const& object, char const* key, Vector2& out, std::string const& path,
                     ErrorList& errors);

    // Reads [x, y, z].
    bool ReadVector3(nlohmann::json const& object, char const* key, Vector3& out, std::string const& path,
                     ErrorList& errors);

    // [x, y] as written by ReadVector2.
    [[nodiscard]] inline nlohmann::json ToJson(Vector2 v)
    {
        return nlohmann::json::array({ v.x, v.y });
    }

    // [x, y, z] as read by ReadVector3.
    [[nodiscard]] inline nlohmann::json ToJson(Vector3 v)
    {
        return nlohmann::json::array({ v.x, v.y, v.z });
    }

    // Enums are saved by name, so files survive the enum being reordered. `names` pairs every value
    // with its name.
    template <class E, std::size_t N>
    [[nodiscard]] std::string_view NameOf(E value, std::array<std::pair<E, std::string_view>, N> const& names)
    {
        for (auto const& [e, name] : names)
        {
            if (e == value)
                return name;
        }
        return {};
    }

    template <class E, std::size_t N>
    bool ReadEnum(nlohmann::json const& object, char const* key, E& out,
                  std::array<std::pair<E, std::string_view>, N> const& names, std::string const& path,
                  ErrorList& errors)
    {
        std::string name;
        if (!object.contains(key) || !ReadString(object, key, name, path, errors))
        {
            return !object.contains(key);
        }
        std::string allowed;
        for (auto const& [e, n] : names)
        {
            if (n == name)
            {
                out = e;
                return true;
            }
            allowed += (allowed.empty() ? "" : ", ") + std::string{ n };
        }
        errors.push_back(path + "." + key + ": '" + name + "' is not one of " + allowed);
        return false;
    }
}
