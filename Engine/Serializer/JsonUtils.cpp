#include "Serializer/JsonUtils.hpp"
#include <algorithm>

namespace
{
    // How a JSON value is described in error messages, for example `"fast" (string)`.
    std::string Describe(nlohmann::json const& value)
    {
        std::string text = value.dump();
        if (text.size() > 40)
        {
            text = text.substr(0, 37) + "...";
        }
        return text + " (" + value.type_name() + ")";
    }

    // Adds "path.key: expected <what>, got <value>" and returns false.
    bool WrongType(nlohmann::json const& value, char const* key, char const* expected, std::string const& path,
                   ErrorList& errors)
    {
        errors.push_back(path + "." + key + ": expected " + expected + ", got " + Describe(value));
        return false;
    }
}

bool JsonUtils::CheckKeys(nlohmann::json const& object, std::initializer_list<std::string_view> allowed,
                          std::string const& path, ErrorList& errors)
{
    if (!object.is_object())
    {
        errors.push_back(path + ": expected an object, got " + Describe(object));
        return false;
    }

    bool ok = true;
    for (auto const& [key, value] : object.items())
    {
        if (std::ranges::find(allowed, std::string_view{ key }) == allowed.end())
        {
            std::string names;
            for (std::string_view const name : allowed)
            {
                names += (names.empty() ? "" : ", ") + std::string{ name };
            }
            errors.push_back(path + ": unknown key '" + key + "' (allowed: " + names + ")");
            ok = false;
        }
    }
    return ok;
}

bool JsonUtils::ReadBool(nlohmann::json const& object, char const* key, bool& out, std::string const& path,
                         ErrorList& errors)
{
    auto const value = object.find(key);
    if (value == object.end())
    {
        return true;
    }
    if (!value->is_boolean())
    {
        return WrongType(*value, key, "true or false", path, errors);
    }
    out = value->get<bool>();
    return true;
}

bool JsonUtils::ReadFloat(nlohmann::json const& object, char const* key, float& out, std::string const& path,
                          ErrorList& errors)
{
    auto const value = object.find(key);
    if (value == object.end())
    {
        return true;
    }
    if (!value->is_number())
    {
        return WrongType(*value, key, "a number", path, errors);
    }
    out = value->get<float>();
    return true;
}

bool JsonUtils::ReadString(nlohmann::json const& object, char const* key, std::string& out,
                           std::string const& path, ErrorList& errors)
{
    auto const value = object.find(key);
    if (value == object.end())
    {
        return true;
    }
    if (!value->is_string())
    {
        return WrongType(*value, key, "a string", path, errors);
    }
    out = value->get<std::string>();
    return true;
}

bool JsonUtils::ReadIndex(nlohmann::json const& object, char const* key, std::size_t count, std::size_t& out,
                          std::string const& path, ErrorList& errors)
{
    auto const value = object.find(key);
    if (value == object.end())
    {
        return true;
    }
    if (!value->is_number_unsigned() || value->get<std::size_t>() >= count)
    {
        std::string const range = count == 0 ? std::string{ "an index, but there is nothing to refer to" }
                                             : "a whole number from 0 to " + std::to_string(count - 1);
        return WrongType(*value, key, range.c_str(), path, errors);
    }
    out = value->get<std::size_t>();
    return true;
}

bool JsonUtils::ReadVector2(nlohmann::json const& object, char const* key, Vector2& out, std::string const& path,
                            ErrorList& errors)
{
    auto const value = object.find(key);
    if (value == object.end())
    {
        return true;
    }
    if (!value->is_array() || value->size() != 2 || !(*value)[0].is_number() || !(*value)[1].is_number())
    {
        return WrongType(*value, key, "[x, y] with two numbers", path, errors);
    }
    out = Vector2{ (*value)[0].get<float>(), (*value)[1].get<float>() };
    return true;
}

bool JsonUtils::ReadVector3(nlohmann::json const& object, char const* key, Vector3& out, std::string const& path,
                            ErrorList& errors)
{
    auto const value = object.find(key);
    if (value == object.end())
    {
        return true;
    }
    if (!value->is_array() || value->size() != 3 || !(*value)[0].is_number() || !(*value)[1].is_number() ||
        !(*value)[2].is_number())
    {
        return WrongType(*value, key, "[x, y, z] with three numbers", path, errors);
    }
    out = Vector3{ (*value)[0].get<float>(), (*value)[1].get<float>(), (*value)[2].get<float>() };
    return true;
}
