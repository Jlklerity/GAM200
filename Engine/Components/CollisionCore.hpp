#pragma once
#ifdef _MSVC
#include "Core/Vector.hpp"
#include "Components/Transform.hpp"
#endif // _MSVC
#include <nlohmann/json_fwd.hpp>
#include <string>
#include <vector>
//collidercomponent stores shape, velocity and acceleration

enum class ColliderType
{
    Rectangle,
    Circle,
    Point
};

class ColliderComponent
{
public:
    // Default constructor
    inline ColliderComponent();
    // Parameterized constructor
    inline ColliderComponent(ColliderType type, /* Vector2 position, Vector2 rectScale = {1, 1},*/
                             bool isEnabled = true);//, float radius = 0.0f);
    ~ColliderComponent() = default;

    //setters
    void SetType(ColliderType shape) { type = shape; }
    //void SetPos(const Vector2& pos) { position = pos; }
    //void SetRectScale(const Vector2& scale) { RectScale = scale; }
    //void SetRadius(float r) { radius = r; }
    void SetEnabled(bool enabled) { isEnabled = enabled; }
    void SetVelocity(Vector2 vel) { velocity = vel; }

    //getters
    ColliderType GetType() const { return type; }
    //Vector2      GetPos() const { return position; }
    //Vector2      GetRectScale() const { return RectScale; }
    //float        GetRadius() const { return radius; }
    bool         IsEnabled() const { return isEnabled; }
    Vector2        GetVelocity() const { return velocity; }

    // Writes { "type": "Rectangle", "enabled": true, "velocity": [0, 0] }. The type is saved by name.
    void Serialize(nlohmann::json& out) const;
    // Reads what Serialize writes. Missing keys keep their current value. If anything is malformed,
    // adds messages starting with `path` to `errors`, changes nothing and returns false.
    bool Deserialize(nlohmann::json const& in, std::string const& path, std::vector<std::string>& errors);

private:
    ColliderType type;
    //Vector2      position;
    //Vector2      RectScale    = {1, 1};
    bool         isEnabled    = false;
    //float        radius       = 0;
    Vector2 velocity = {0,0};
};

inline ColliderComponent::ColliderComponent()
    : type(ColliderType::Point),
      //position{0.0f, 0.0f},
      isEnabled(true)
{
}

inline ColliderComponent::ColliderComponent(ColliderType type, /* Vector2 position, Vector2 rectScale,*/
                                            bool isEnabled)//,float radius)
    : type(type),
      //position(position),
      //RectScale(rectScale),
      isEnabled(isEnabled)
      //radius(radius)
{
}