#pragma once
#include "Engine.hpp"
#include "Pathfinding.hpp"
#include "Difficulty.hpp"
#include "Serializer/JsonUtils.hpp"
#include <vector>
    // #include "Core/math/Vector.hpp"

class TileMapObject;

    // Types of enemy
enum class EnemyType
{
    Normal,
    Aggressive,
    Avoidant
};

// Base Enemy Stats
struct EnemyStats
{
    EnemyType type           = EnemyType::Normal;
    float     speed          = 2.0f;
    float     detectRange    = 0.5f;  //detect range
    float     lostTime       = 2.0f;
    float     arriveDistance = 0.02f;
    float     repathInterval = 0.25f; //path recalculate


    // Writes { "type": "Normal", "speed": 2, "detectRange": 5, "lostTime": 2,
    // "arriveDistance": 0.02, "repathInterval": 0.25, "alertThreshold": 0.6,
    // "suspiciousThreshold": 0.25 }. The type is saved by name.
    void Serialize(nlohmann::json& out) const;
    // Reads what Serialize writes. Missing keys keep their current value. If anything is malformed,
    // adds messages starting with `path` to `errors`, changes nothing and returns false.
    bool Deserialize(nlohmann::json const& in, std::string const& path, std::vector<std::string>& errors);

    float     alertThreshold = 0.6f;
    float     suspiciousThreshold = 0.25f;
};

struct HearingSound
{
    Vector2 origin {0.0f};
    float   loudness = 0.0f;
};

// Enemy States
enum class EnemyState
{
    Idle,
    Chase,
    Flee,
    Return,
    Drive //testing
};

// Enemy class
class Enemy
{
public:
    // Enemy Constructor
    explicit Enemy(GameObject& GameObject, const EnemyStats& stats = {});

    // Behaviour change in the state machine
    void Update(float dt, const Vector2& target_pos, const std::vector<HearingSound>& noises, const TileMapObject& map);

    // Return current state
    [[nodiscard]] EnemyState GetState() const noexcept { return m_state; }

    // Return current Trasform
    [[nodiscard]] Vector2 GetPosition() const noexcept { return m_gameobject->GetTransform().GetPosition(); }

    // The GameObject this enemy moves. Its Transform and Sprite are saved with the scene, not here.
    [[nodiscard]] GameObject& GetGameObject() const noexcept { return *m_gameobject; }

    // Return current stats
    [[nodiscard]] EnemyStats const& GetStats() const noexcept { return m_stats; }

    [[nodiscard]] const std::string& GetObjective() const { return m_objective;  }

    void SetObjective(const std::string& id) { m_objective = id;  }

    void ApplyDifficulty(const DifficultySettings& d);

    void ResetToHome();
    
    void PlaceAt(Vector2 pos);

    bool IsActiveOn(Difficulty tier) const { return m_minTier <= tier && tier <= m_maxTier; }

    // Writes { "stats": {...}, "state": "Chase", "home": [x, y], "lastKnownPos": [x, y],
    // "lostTimer": 0.5 }, so a reloaded enemy carries on where it was. The path is not saved:
    // it is recalculated on the next Update.
    void Serialize(nlohmann::json& out) const;
    // Reads what Serialize writes. Missing keys keep their current value. If anything is malformed,
    // adds messages starting with `path` to `errors`, changes nothing and returns false.
    bool Deserialize(nlohmann::json const& in, std::string const& path, std::vector<std::string>& errors);

private:
    // Check target is within range
    bool Detect(const Vector2& target_pos) const;

    bool HearingDetection(const std::vector<HearingSound>& noises, float threshold, Vector2& out_origin) const; 

    // Move one frame towards goal without overshootin
    bool MoveToward(const Vector2& goal, float dt);

    void Repath(const TileMapObject& tilemap);

    bool FollowPath(float dt);

    void MoveAway(const Vector2& threst, float dt, const TileMapObject& tilemap);

    // Change state and reset
    void ChangeState(EnemyState nxt);

    

    GameObject*          m_gameobject;
    EnemyStats           m_stats;
    EnemyStats           m_baseStats;
    EnemyState           m_state = EnemyState::Idle;
    Vector2              m_home;
    Vector2              m_lastKnownPos{0.0f};
    float                m_lostTimer = 0.0f;
    std::vector<Vector2> m_path;
    std::size_t          m_pathId = 0;
    std::string          m_objective;
    float                m_repathTimer = 0;
    Difficulty           m_minTier     = Difficulty::Easy;
    Difficulty           m_maxTier     = Difficulty::Hard;
};