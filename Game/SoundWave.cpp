#include "SoundWave.hpp"
#include <vector>

void SoundWaves::Emit(Vector2 origin, float max_radius, float duration) 
{ 
	m_waves.push_back(SoundWave{origin, max_radius, duration, 0.0f});
}

void SoundWaves::Update(float dt) 
{ 
	for (SoundWave& wave : m_waves)
    {
        wave.elapsed += dt;
    }

    std::erase_if(m_waves, [](const SoundWave& wave) 
                            { return wave.Finished(); });

}