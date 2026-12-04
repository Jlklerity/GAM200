#include "Item.hpp"
#include <glm/geometric.hpp>

Item::Item(GameObject& gameobject) : m_gameobject{&gameobject}{}

bool Item::CollectCheck(Vector2 player_pos)
{
    if (m_collected)
    {
        return false;
    }

    const float dist = glm::distance(GetPosition(), player_pos);
    if (dist > m_radius)
    {
        return false;
    }

    m_gameobject->GetSpriteRenderer().Visible = false;

    m_collected = true;

    return true;
}

const std::string& Item::GetItem() const 
{ return m_item;  }

const std::string& Item::GetItemId() const 
{ return m_itemid;  }

int Item::GetValue() const 
{ return m_value; }

Vector2 Item::GetPosition() const 
{ return m_gameobject->GetTransform().GetPosition(); }

bool Item::IsCollected() const 
{ return m_collected; }