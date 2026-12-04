#pragma once
#include "GameObjects/GameObject.hpp"
#include "BinaryMap.hpp"
#include <algorithm>

//collision flags
//int COLLISION_LEFT   = 0x00000001; // 0001
//int COLLISION_RIGHT  = 0x00000002; // 0010
//int COLLISION_TOP    = 0x00000004; // 0100
//int COLLISION_BOTTOM = 0x00000008; // 1000

namespace collisionmath
{
    /*// collision flags
    int COLLISION_LEFT   = 0x00000001; // 0001
    int COLLISION_RIGHT  = 0x00000002; // 0010
    int COLLISION_TOP    = 0x00000004; // 0100
    int COLLISION_BOTTOM = 0x00000008; // 1000*/
	//static
    bool PointCircleCollision(GameObject* Point, GameObject* Circle);
	bool CircleCircleCollision(GameObject* circle_a, GameObject* circle_b);
	bool PointRectangleCollision(GameObject* Point, GameObject* Rectangle);
	bool CircleRectangleCollision(GameObject* Circle, GameObject* Rectangle);
    bool RectangleCollision(GameObject* rect_a, GameObject* rect_b); //AABB

	//Dynamic collision functions also check for time of estimated collision
    /* bool DPointCircleCollision(GameObject* Point, GameObject* Circle, float& TimeOfCollision, float DeltaTime);
    bool DCircleCircleCollision(GameObject* CircleA, GameObject* CircleB, float& TimeOfCollision, float DeltaTime);
    bool DPointRectangleCollision(GameObject* Point, GameObject* Rectangle, float& TimeOfCollision, float DeltaTime);
    bool DCircleRectangleCollision(GameObject* Circle, GameObject* Rectangle, float& TimeOfCollision, float DeltaTime);*/
    bool DRectangleCollision(GameObject* rect_a, GameObject* rect_b, float& time_of_collision, float delta_time); // AABB

	// Hotspot check and binary map collision
	//int CheckInstanceBinaryMapCollision(float PosX, float PosY, float scaleX, float scaleY, int map[], int index, int mapX);
}
