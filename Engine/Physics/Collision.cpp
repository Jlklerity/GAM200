#include "Collision.hpp"
#include "BinaryMap.hpp"
#include <algorithm>
/*
//float GameFixedDeltaTime = 0.01667; //

// stores the game loop time that you must use in all your physics calculations
float GameDeltaTime = 0.0; //g_DT

// stores to total runn time until the current loop
float GameRunningTime = 0.0;

float BOUNDING_RECT_SIZE = 1.0f;*/


namespace collisionmath
{
    // static
	bool PointCircleCollision(GameObject* point, GameObject* circle) {
        Vector2 a_pos   = point->GetTransform().GetPosition();
        Vector2 b_pos   = circle->GetTransform().GetPosition();
        const float   b_rad   = circle->GetTransform().GetRadius();
        return ((a_pos[0] - b_pos[0]) * (a_pos[0] - b_pos[0]) + (a_pos[1] - b_pos[1]) * (a_pos[1] - b_pos[1])) <=
                (b_rad * b_rad);
	}
    bool CircleCircleCollision(GameObject* circle_a, GameObject* circle_b)
    {
        Vector2 a_pos = circle_a->GetTransform().GetPosition();
        Vector2 b_pos = circle_b->GetTransform().GetPosition();
        const float a_rad = circle_a->GetTransform().GetRadius();
        const float b_rad = circle_b->GetTransform().GetRadius();
        return ((a_pos[0] - b_pos[0]) * (a_pos[0] - b_pos[0]) + (a_pos[1] - b_pos[1]) * (a_pos[1] - b_pos[1])) <=
               ((a_rad + b_rad) * (a_rad + b_rad));
    }
	bool PointRectangleCollision(GameObject* point, GameObject* rectangle) {
        Vector2 a_pos  = point->GetTransform().GetPosition();
        Vector2 b_pos   = rectangle->GetTransform().GetPosition();
        Vector2 b_scale = rectangle->GetTransform().GetScale();
        return (a_pos[0] >= (b_pos[0] - b_scale[0] / 2.f) && a_pos[0] <= (b_pos[0] + b_scale[0] / 2.f) &&
                a_pos[1] >= (b_pos[1] - b_scale[1] / 2.f) && a_pos[1] <= (b_pos[1] + b_scale[1] / 2.f));
	}
	bool CircleRectangleCollision(GameObject* circle, GameObject* rectangle) {
        Vector2 a_pos   = circle->GetTransform().GetPosition();
        const float   a_rad   = circle->GetTransform().GetRadius();
        Vector2 b_pos   = rectangle->GetTransform().GetPosition();
        Vector2 b_scale = rectangle->GetTransform().GetScale();
        const float   half_width  = b_scale[0] * 0.5f;
        const float   half_height = b_scale[1] * 0.5f;
        const float   left        = b_pos[0] - half_width;
        const float   right       = b_pos[0] + half_width;
        const float   bottom      = b_pos[1] - half_height;
        const float   top         = b_pos[1] + half_height;

        // 2. Find closest point on rectangle
        const float closest_x = std::clamp(a_pos[0], left, right);
        const float closest_y = std::clamp(a_pos[1], bottom, top);

        // 3. Calculate squared distance
        const float dx              = a_pos[0] - closest_x;
        const float dy              = a_pos[1] - closest_y;
        const float distance_squared = dx * dx + dy * dy;

        return distance_squared <= a_rad * a_rad;
	}
    bool RectangleCollision(GameObject* rect_a, GameObject* rect_b) // AABB
    {
        Vector2 a_pos   = rect_a->GetTransform().GetPosition();
        Vector2 b_pos   = rect_b->GetTransform().GetPosition();
        Vector2 a_scale = rect_a->GetTransform().GetScale();
        Vector2 b_scale = rect_b->GetTransform().GetScale();
        return (a_pos[0] - (a_scale[0] / 2.0f) <= b_pos[0] + (b_scale[0] / 2.0f) &&
                a_pos[0] + (a_scale[0] / 2.0f) >= b_pos[0] - (b_scale[0] / 2.0f) &&
                (a_pos[1] - (a_scale[1] / 2.0f) <= b_pos[1] + (b_scale[1] / 2.0f) &&
                 a_pos[1] + (a_scale[1] / 2.0f) >= b_pos[1] - (b_scale[1] / 2.0f)));
    }

	//helper function for dynamic AABB collision
    bool CheckSweptAxis(float a_min, float a_max, float b_min, float b_max, float velocity, float& t_first, float& t_last)
    {
        // No relative movement on this axis
        if (velocity == 0.0f)
        {
            return !(a_max < b_min) && !(a_min > b_max);
        }

        float t_enter{}; // holds the time collision is expected to start at the current relative velocity
        float t_exit{};  // holds the time collision is expected to end at the current relative velocity

        if (velocity > 0.0f)
        {
            t_enter = (b_min - a_max) / velocity;
            t_exit  = (b_max - a_min) / velocity;
        }
        else
        {
            t_enter = (b_max - a_min) / velocity;
            t_exit  = (b_min - a_max) / velocity;
        }

        // Narrow the possible collision interval
        t_first = std::max(t_first, t_enter);
        t_last  = std::min(t_last, t_exit);

        // No valid overlapping time interval
        return t_first <= t_last;
    }

    // Dynamic collision functions also check for time of estimated collision
    bool DPointCircleCollision(GameObject* point, GameObject* circle, float& time_of_collision, float delta_time)
    {
        time_of_collision = 0.0f;

        if (delta_time < 0.0f)
        {
            return false;
        }

        // 1. Retrieve positions and dimensions
        Vector2 a_pos = point->GetTransform().GetPosition();
        Vector2 b_pos = circle->GetTransform().GetPosition();
        const float b_rad = circle->GetTransform().GetRadius();

        // 2. Calculate boundaries
        const float a_min_x = a_pos[0];
        const float a_max_x = a_pos[0];
        const float a_min_y = a_pos[1];
        const float a_max_y = a_pos[1];

        const float b_min_x = b_pos[0] - b_rad * 0.5f;
        const float b_max_x = b_pos[0] + b_rad * 0.5f;
        const float b_min_y = b_pos[1] - b_rad * 0.5f;
        const float b_max_y = b_pos[1] + b_rad * 0.5f;

        // 3. Check whether rectangles already overlap
        if (PointCircleCollision(point, circle))
        {
            time_of_collision = 0.0f;
            return true;
        }

        // 4. Calculate relative velocity
        Vector2 rel_val = point->GetCollider().GetVelocity() - circle->GetCollider().GetVelocity();

        // 5. Initialize collision interval
        float t_first = 0.0f;
        float t_last  = delta_time;

        // 6. Check horizontal collision interval
        if (!CheckSweptAxis(a_min_x, a_max_x, b_min_x, b_max_x, rel_val[0], t_first, t_last))
        {
            return false;
        }

        // 7. Check vertical collision interval
        if (!CheckSweptAxis(a_min_y, a_max_y, b_min_y, b_max_y, rel_val[1], t_first, t_last))
        {
            return false;
        }

        // 8. Collision occurs within DeltaTime
        time_of_collision = t_first;

        return true;
    }
    bool DCircleCircleCollision(GameObject* circle_a, GameObject* circle_b, float& time_of_collision, float delta_time)
    {
        {
            time_of_collision = 0.0f;

            if (delta_time < 0.0f)
            {
                return false;
            }

            // 1. Retrieve positions and dimensions
            Vector2 a_pos = circle_a->GetTransform().GetPosition();
            Vector2 b_pos = circle_b->GetTransform().GetPosition();
            const float a_rad = circle_a->GetTransform().GetRadius();
            const float b_rad  = circle_b->GetTransform().GetRadius();

            // 2. Calculate boundaries
            const float a_min_x = a_pos[0] - a_rad * 0.5f;
            const float a_max_x = a_pos[0] + a_rad * 0.5f;
            const float a_min_y = a_pos[1] - a_rad * 0.5f;
            const float a_max_y = a_pos[1] + a_rad * 0.5f;

            const float b_min_x = b_pos[0] - b_rad * 0.5f;
            const float b_max_x = b_pos[0] + b_rad * 0.5f;
            const float b_min_y = b_pos[1] - b_rad * 0.5f;
            const float b_max_y = b_pos[1] + b_rad * 0.5f;

            // 3. Check whether rectangles already overlap
            if (CircleCircleCollision(circle_a, circle_b))
            {
                time_of_collision = 0.0f;
                return true;
            }

            // 4. Calculate relative velocity
            Vector2 rel_val = circle_a->GetCollider().GetVelocity() - circle_b->GetCollider().GetVelocity();

            // 5. Initialize collision interval
            float t_first = 0.0f;
            float t_last  = delta_time;

            // 6. Check horizontal collision interval
            if (!CheckSweptAxis(a_min_x, a_max_x, b_min_x, b_max_x, rel_val[0], t_first, t_last))
            {
                return false;
            }

            // 7. Check vertical collision interval
            if (!CheckSweptAxis(a_min_y, a_max_y, b_min_y, b_max_y, rel_val[1], t_first, t_last))
            {
                return false;
            }

            // 8. Collision occurs within DeltaTime
            time_of_collision = t_first;

            return true;
        }
    }
    bool DPointRectangleCollision(GameObject* point, GameObject* rectangle, float& time_of_collision, float delta_time)
    {
        time_of_collision = 0.0f;

        if (delta_time < 0.0f)
        {
            return false;
        }

        // 1. Retrieve positions and dimensions
        Vector2 a_pos   = point->GetTransform().GetPosition();
        Vector2 b_pos   = rectangle->GetTransform().GetPosition();
        Vector2 b_scale = rectangle->GetTransform().GetScale();

        // 2. Calculate rectangle boundaries
        const float a_min_x = a_pos[0];
        const float a_max_x = a_pos[0];
        const float a_min_y = a_pos[1];
        const float a_max_y = a_pos[1];

        const float b_min_x = b_pos[0] - b_scale[0] * 0.5f;
        const float b_max_x = b_pos[0] + b_scale[0] * 0.5f;
        const float b_min_y = b_pos[1] - b_scale[1] * 0.5f;
        const float b_max_y = b_pos[1] + b_scale[1] * 0.5f;

        // 3. Check whether rectangles already overlap
        if (PointRectangleCollision(point, rectangle))
        {
            time_of_collision = 0.0f;
            return true;
        }

        // 4. Calculate relative velocity
        Vector2 rel_vel = point->GetCollider().GetVelocity() - rectangle->GetCollider().GetVelocity();

        // 5. Initialize collision interval
        float t_first = 0.0f;
        float t_last  = delta_time;

        // 6. Check horizontal collision interval
        if (!CheckSweptAxis(a_min_x, a_max_x, b_min_x, b_max_x, rel_vel[0], t_first, t_last))
        {
            return false;
        }

        // 7. Check vertical collision interval
        if (!CheckSweptAxis(a_min_y, a_max_y, b_min_y, b_max_y, rel_vel[1], t_first, t_last))
        {
            return false;
        }

        // 8. Collision occurs within DeltaTime
        time_of_collision = t_first;

        return true;
    }
    bool DCircleRectangleCollision(GameObject* circle, GameObject* rectangle, float& time_of_collision, float delta_time)
    {
        time_of_collision = 0.0f;

        if (delta_time < 0.0f)
        {
            return false;
        }

        // 1. Retrieve positions and dimensions
        Vector2 a_pos = circle->GetTransform().GetPosition();
        Vector2 b_pos = rectangle->GetTransform().GetPosition();
        const float a_rad = circle->GetTransform().GetRadius();
        Vector2 b_scale = rectangle->GetTransform().GetScale();

        // 2. Calculate rectangle boundaries
        const float a_min_x = a_pos[0] - a_rad * 0.5f;
        const float a_max_x = a_pos[0] + a_rad * 0.5f;
        const float a_min_y = a_pos[1] - a_rad * 0.5f;
        const float a_max_y = a_pos[1] + a_rad * 0.5f;

        const float b_min_x = b_pos[0] - b_scale[0] * 0.5f;
        const float b_max_x = b_pos[0] + b_scale[0] * 0.5f;
        const float b_min_y = b_pos[1] - b_scale[1] * 0.5f;
        const float b_max_y = b_pos[1] + b_scale[1] * 0.5f;

        // 3. Check whether rectangles already overlap
        if (CircleRectangleCollision(circle, rectangle))
        {
            time_of_collision = 0.0f;
            return true;
        }

        // 4. Calculate relative velocity
        Vector2 rel_vel = circle->GetCollider().GetVelocity() - rectangle->GetCollider().GetVelocity();

        // 5. Initialize collision interval
        float t_first = 0.0f;
        float t_last  = delta_time;

        // 6. Check horizontal collision interval
        if (!CheckSweptAxis(a_min_x, a_max_x, b_min_x, b_max_x, rel_vel[0], t_first, t_last))
        {
            return false;
        }

        // 7. Check vertical collision interval
        if (!CheckSweptAxis(a_min_y, a_max_y, b_min_y, b_max_y, rel_vel[1], t_first, t_last))
        {
            return false;
        }

        // 8. Collision occurs within DeltaTime
        time_of_collision = t_first;

        return true;
    }
    bool DRectangleCollision(GameObject* rect_a, GameObject* rect_b, float& time_of_collision, float delta_time) // AABB
	{
        time_of_collision = 0.0f;

        if (delta_time < 0.0f)
        {
            return false;
        }

        // 1. Retrieve positions and dimensions
        Vector2 a_pos = rect_a->GetTransform().GetPosition();
        Vector2 b_pos = rect_b->GetTransform().GetPosition();

        Vector2 a_scale = rect_a->GetTransform().GetScale();
        Vector2 b_scale = rect_b->GetTransform().GetScale();

        // 2. Calculate rectangle boundaries
        const float a_min_x = a_pos[0] - a_scale[0] * 0.5f;
        const float a_max_x = a_pos[0] + a_scale[0] * 0.5f;
        const float a_min_y = a_pos[1] - a_scale[1] * 0.5f;
        const float a_max_y = a_pos[1] + a_scale[1] * 0.5f;

        const float b_min_x = b_pos[0] - b_scale[0] * 0.5f;
        const float b_max_x = b_pos[0] + b_scale[0] * 0.5f;
        const float b_min_y = b_pos[1] - b_scale[1] * 0.5f;
        const float b_max_y = b_pos[1] + b_scale[1] * 0.5f;

        // 3. Check whether rectangles already overlap
        if (RectangleCollision(rect_a, rect_b))
        {
            time_of_collision = 0.0f;
            return true;
        }

        // 4. Calculate relative velocity
        Vector2 rel_vel = rect_a->GetCollider().GetVelocity() - rect_b->GetCollider().GetVelocity();

        // 5. Initialize collision interval
        float t_first = 0.0f;
        float t_last  = delta_time;

        // 6. Check horizontal collision interval
        if (!CheckSweptAxis(a_min_x, a_max_x, b_min_x, b_max_x, rel_vel[0], t_first, t_last))
        {
            return false;
        }

        // 7. Check vertical collision interval
        if (!CheckSweptAxis(a_min_y, a_max_y, b_min_y, b_max_y, rel_vel[1], t_first, t_last))
        {
            return false;
        }

        // 8. Collision occurs within DeltaTime
        time_of_collision = t_first;

        return true;

	}

	





	/*// Helper: safely read 1D map array, returns 0 if out of bounds
	static inline int safeMapRead(int map[], int ix, int iy, int mapX, int mapY)
	{
		if (ix < 0 || ix >= mapX || iy < 0 || iy >= mapY)
			return 0;
		return map[iy * mapX + ix];
	}

	// Hotspot check and binary map collision.
	// mapX = number of tile columns. index = tile value to treat as solid.
	// Collision flags (COLLISION_LEFT, etc.) are defined in binaryMap.h.
	int CheckInstanceBinaryMapCollision(float PosX, float PosY, float scaleX, float scaleY, int map[], int index, int mapX)
	{
		int mapY = BINARY_MAP_HEIGHT;
		float x1, y1, x2, y2;
		int flag = 0;
		// check right collision

		x1 = PosX + scaleX / 2.0f;
		y1 = PosY + scaleY / 4.0f;

		x2 = PosX + scaleX / 2.0f;
		y2 = PosY - scaleY / 4.0f;

		if (safeMapRead(map, (int)x1, (int)y1, mapX, mapY) >= index ||
			safeMapRead(map, (int)x2, (int)y2, mapX, mapY) >= index) {
			flag = flag | COLLISION_RIGHT;
		}

		// check left collision
		x1 = PosX - scaleX / 2.0f;
		y1 = PosY - scaleY / 4.0f;

		x2 = PosX - scaleX / 2.0f;
		y2 = PosY + scaleY / 4.0f;

		if (safeMapRead(map, (int)x1, (int)y1, mapX, mapY) >= index ||
			safeMapRead(map, (int)x2, (int)y2, mapX, mapY) >= index) {
			flag = flag | COLLISION_LEFT;
		}

		// check top collision
		x1 = PosX - scaleX / 4.0f;
		y1 = PosY + scaleY / 2.0f;

		x2 = PosX + scaleX / 4.0f;
		y2 = PosY + scaleY / 2.0f;

		if (safeMapRead(map, (int)x1, (int)y1, mapX, mapY) >= index ||
			safeMapRead(map, (int)x2, (int)y2, mapX, mapY) >= index) {
			flag = flag | COLLISION_TOP;
		}

		// check bottom collision
		x1 = PosX - scaleX / 4.0f;
		y1 = PosY - scaleY / 2.0f;

		x2 = PosX + scaleX / 4.0f;
		y2 = PosY - scaleY / 2.0f;

		if (safeMapRead(map, (int)x1, (int)y1, mapX, mapY) >= index ||
			safeMapRead(map, (int)x2, (int)y2, mapX, mapY) >= index) {
			flag = flag | COLLISION_BOTTOM;
		}

		return flag;
	}
	// ====== Functions That convert coordinates ======//

	//change x world position to normalized coordinate
	float posX_to_index(float pos, float MS) {
		return (pos + 800) / (float)MS;
	}
	//change y world position to normalized coordinate
	float posY_to_index(float pos, float MS) {
		return -((pos - 450) / (float)MS);
	}
	//change x normalized coordinate to world position
	float index_to_posX(float pos, float MS) {
		return (pos * MS - 800);
	}
	//change y normalized coordinate to world position
	float index_to_posY(float pos, float MS) {
		return -(pos * MS - 450);
	}*/
	
}
