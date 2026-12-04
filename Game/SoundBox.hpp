#pragma once
#include <Core/Vector.hpp>
#include <string>
#include <Engine.hpp>
#include <Components/AudioComponent.hpp>

class SoundBox
{
public:
    SoundBox(GameObject& gameObj, float radius);

    void Update(Vector2 listener_pos);

    // Return current Transform
    Vector2 GetPosition() const;

    AudioComponent& GetAudioCmp();

private:
    GameObject*     m_gameobject;
    AudioComponent m_audiocomp;
    float           triggerRadius;
};