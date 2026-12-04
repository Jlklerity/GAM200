#include "SoundBox.hpp"
#include <cmath>
#include <Audio/AudioSystem.hpp>
#include <Physics/BinaryMap.hpp>

SoundBox::SoundBox(GameObject& gameobject, float radius)
    : m_gameobject{&gameobject},
      m_audiocomp{},
      triggerRadius{radius}
{
}

//should make request to a game manager to
//get the player pos
void SoundBox::Update(Vector2 listener_pos)
{
    Vector2 pos  = m_gameobject->GetTransform().GetPosition(); //own position
    double dist = pow(listener_pos.x - pos.x, 2) + pow(listener_pos.y - pos.y, 2);
    if (dist <= pow(triggerRadius, 2) && !m_audiocomp.IsPlaying())
    {
        int count = BinaryMap::RaycastSolidCount(pos, listener_pos);
        float occlusion{std::clamp(0.2f * count, 0.0f, 1.0f)};
        m_audiocomp.settings.occlusion = occlusion;
        m_audiocomp.Play(pos);
    }
}

Vector2 SoundBox::GetPosition() const 
{
    return m_gameobject->GetTransform().GetPosition(); 
}

AudioComponent& SoundBox::GetAudioCmp() { return m_audiocomp; }