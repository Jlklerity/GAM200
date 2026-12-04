#include "Enemy.hpp"
#include "GameObjects/TileMapObject.hpp"
#include "Physics/BinaryMap.hpp"
#include <glm/geometric.hpp>
#include <iostream>

namespace
{
    constexpr float DRIVE_SPEED_MULTIPLIER = 1.5f;
}

Enemy::Enemy(GameObject& gameobject, const EnemyStats& stats)
    : m_gameobject{&gameobject},
      m_stats{stats},
      m_baseStats{stats},
      m_home{gameobject.GetTransform().GetPosition()}
{
    gameobject.GetShadowCaster().castsShadows = true;  
}

bool Enemy::Detect(const Vector2& target_pos) const
{
    return glm::distance(GetPosition(), target_pos) <= m_stats.detectRange;
}

bool Enemy::HearingDetection(const std::vector<HearingSound>& noises, float threshold, Vector2& out_origin) const 
{
    float loudest = 0.0f;
    bool  trigger  = false;

    for (const HearingSound& n : noises)
    {
        if (n.loudness > loudest)
        {
            loudest = n.loudness;
            out_origin = n.origin;
            trigger     = true;
        }
    }
    return trigger && loudest >= threshold;
}


bool Enemy::MoveToward(const Vector2& goal, float dt)
{
    const Vector2 to_goal   = goal - GetPosition();
    const float   distance = glm::length(to_goal);

    if (distance <= m_stats.arriveDistance)
    {
        return true;
    }

    //const float miles = m_stats.speed * dt;

    // Testing
    const float speed = (m_state == EnemyState::Drive) ? m_stats.speed * DRIVE_SPEED_MULTIPLIER : m_stats.speed;

    const float miles = speed * dt;

    if (miles >= distance)
    {
        m_gameobject->GetTransform().Translate(to_goal);
        return true;
    }

    m_gameobject->GetTransform().Translate(to_goal / distance * miles);
    return false;
}

void Enemy::MoveAway(const Vector2& threst, float dt, const TileMapObject& tilemap)
{
    const Vector2 movaway = GetPosition() - threst;

    const float distance = glm::length(movaway);

    if (distance <= 0.0001f)
    {
        return;
    }

    const Vector2 steps = movaway / distance * (m_stats.speed * dt);
    const Vector2 attempts[3] = {steps, Vector2{steps.x, 0.0f}, Vector2{0.0f, steps.y}};

    for (const Vector2& attempt : attempts)
    {
        const Vector2 next = GetPosition() + attempt;
        if (Pathfinding::IsWalkable(tilemap, tilemap.WorldToCell(next)))
        {
            m_gameobject->GetTransform().Translate(attempt);
            return;
        }
    }
    //m_GameObject->Transform().Translate(movaway / distance * (m_stats.speed * dt));
}

void Enemy::Repath(const TileMapObject& tilemap)
{
    m_path = Pathfinding::FindPath(tilemap, GetPosition(), m_lastKnownPos);
    m_pathId = 0;
    m_repathTimer = m_stats.repathInterval;
}

bool Enemy::FollowPath(float dt) 
{ 
    if (m_pathId >= m_path.size())
    {
        return false;
    }

    if (MoveToward(m_path[m_pathId], dt))
    {
        ++m_pathId;
    }
    return true;
}

void Enemy::ChangeState(EnemyState nxt)
{
    m_state     = nxt;
    m_lostTimer = 0.0f;
    m_path.clear();
    m_pathId = 0;
    m_repathTimer = 0.0f;
}

// Difficulty changes call this function
void Enemy::ApplyDifficulty(const DifficultySettings& d) 
{ 
    // reset 
    m_stats = m_baseStats;

    // apply the changes
    m_stats.speed          *= d.speedMultiplier;
    m_stats.alertThreshold *= d.alertThresholdMultiplier;
    m_stats.lostTime       *= d.lostTimeMultiplier;
}

void Enemy::ResetToHome() 
{ 
    m_gameobject->GetTransform().SetPosition(m_home);
    m_lastKnownPos = m_home;
    ChangeState(EnemyState::Idle);
}

void Enemy::PlaceAt(Vector2 pos) 
{ 
    m_gameobject->GetTransform().SetPosition(pos);
    m_home         = pos;
    m_lastKnownPos = pos;
    ChangeState(EnemyState::Idle);
}

void Enemy::Update(float dt, const Vector2& target_pos, const std::vector<HearingSound>& noises, const TileMapObject& map)
{

    const float threshold = (m_state == EnemyState::Idle) ? m_stats.alertThreshold : m_stats.suspiciousThreshold;
    
    const bool seen = Detect(target_pos) && BinaryMap::RaycastSolidCount(GetPosition(), target_pos) == 0;
    Vector2    soundorigin{0.0f};
    const bool heard    = HearingDetection(noises, threshold, soundorigin);
    /*
    if (seen)
    {
        m_lastKnownPos = targetPos;
    }
    */
    if (heard)
    {
        m_lastKnownPos = soundorigin;
    }

    const bool detected = heard;

    switch (m_state)
    {
        case EnemyState::Idle:
        {
            if (detected)
            {
                if (m_stats.type == EnemyType::Avoidant)
                {
                    ChangeState(EnemyState::Flee);
                }
                else
                {
                    ChangeState(EnemyState::Chase);
                }
            }
            break;
        }

        case EnemyState::Chase:
        {
            if (m_stats.type == EnemyType::Aggressive && seen)
            {
                ChangeState(EnemyState::Drive);
                break;
            }
            m_repathTimer -= dt;
            if (m_repathTimer <= 0.0f)
            {
                Repath(map);
            }

            if (!FollowPath(dt))
            {
                //MoveToward(m_lastKnownPos, dt);
            }
            //MoveToward(m_lastKnownPos, dt);
            if (detected)
            {
                m_lostTimer = 0.0f;
            }
            else
            {
                m_lostTimer += dt;
                if (m_lostTimer >= m_stats.lostTime)
                {
                    if (m_stats.type == EnemyType::Normal || !m_objective.empty())
                    {
                        ChangeState(EnemyState::Return);
                    }
                    else
                    {
                        ChangeState(EnemyState::Idle);
                    }
                   
                }
            }
            break;
        }

        case EnemyState::Flee:
        {
            MoveAway(m_lastKnownPos, dt, map);

            if (detected)
            {
                m_lostTimer = 0.0f;
            }
            else
            {
                m_lostTimer += dt;

                if (m_lostTimer >= m_stats.lostTime)
                {
                    ChangeState(EnemyState::Idle);
                }
            }
            break;
        }

        case EnemyState::Return:
        {
            
            if (detected)
            {
                ChangeState(EnemyState::Chase);
                break;
            }
            
            m_repathTimer -= dt;
            if (m_repathTimer <= 0.0f)
            {
                m_path = Pathfinding::FindPath(map, GetPosition(), m_home);
                m_pathId = 0;
                m_repathTimer = m_stats.repathInterval;

            }
            if (!FollowPath(dt) && m_repathTimer < m_stats.repathInterval)
            {
                ChangeState(EnemyState::Idle);
            }
            break;
            /*
            if (MoveToward(m_home, dt))
            {
                ChangeState(EnemyState::Idle);
            }
            break;
            */
        }

        case EnemyState::Drive:
        {
            if (!seen)
            {
                ChangeState(EnemyState::Chase);
                break;
            }

            m_lastKnownPos = target_pos;

            m_repathTimer -= dt;
            if (m_repathTimer <= 0.0f)
            {
                Repath(map);
            }
            FollowPath(dt);
            break;
        }
    }
}
