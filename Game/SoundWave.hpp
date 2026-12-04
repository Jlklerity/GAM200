#pragma once
#include "Engine.hpp"
#include <vector>

struct SoundWave
{
    Vector2 origin {0.0f}; //spaewn pt
    float   maxRadius = 1.0f; //max range
    float   duration  = 1.0f; //seconds frm 0 to maxRadius
    float   elapsed   = 0.0f; 

    [[nodiscard]] float Progress() const noexcept 
    { return elapsed / duration; }

    [[nodiscard]] float Radius() const noexcept 
    { return Progress() * maxRadius; }

    [[nodiscard]] bool Finished() const noexcept 
    { return elapsed >= duration; }
};

class SoundWaves
{
    public:

    void Emit(Vector2 origin, float max_radius, float duration);

    void Update(float dt);

    [[nodiscard]] const std::vector<SoundWave>& Get() const noexcept 
    { return m_waves; }

    private:
    std::vector<SoundWave> m_waves;
};