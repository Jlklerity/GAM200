#pragma once
#include "Engine.hpp"
#include "Serializer/JsonUtils.hpp"
#include <string>
#include <vector>

class Item
{
	public:

    explicit Item(GameObject& gameobject);

    bool CollectCheck(Vector2 player_pos);

    const std::string& GetItem() const;

    const std::string& GetItemId() const;

    int GetValue() const;

    Vector2 GetPosition() const;

    bool IsCollected() const;

    void Serialize(nlohmann::json& out) const;

    bool Deserialize(nlohmann::json const& in, std::string const& path, std::vector<std::string>& errors);

    private:

    GameObject* m_gameobject = nullptr;
    std::string m_item;
    std::string m_itemid;
    int         m_value      = 0;
    float       m_radius     = 0.3f;
    bool        m_collected  = false;

};