#include <Engine.hpp>

class Wall
{
    Entity* m_entity = nullptr;
    //collider*
    //actually not sure how were handling this
    //float right, left, up down
    //float bLeft, bRight, tLeft, tRight

    public:
    void Update(float dt); 
    //bool CheckCollision(??)
};