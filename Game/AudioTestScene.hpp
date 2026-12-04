#pragma once
#include "Audio/AudioSystem.hpp"
#include "Physics/BinaryMap.hpp"
#include "Components/Scene.hpp"
#include "Enemy.hpp"
#include "Engine.hpp"
#include <vector>
#include <glm/vec2.hpp>
#include "SoundBox.hpp"
#include "Physics/Collision.hpp"

class AudioTestScene : public Scene
{
public:
    void Init() override;
    void Update(float dt) override;

private:
    Camera2D* m_mainCamera = nullptr;
    std::vector<SoundBox> boxes;
    GameObject*           player = nullptr;
    AudioComponent        sceneAudioCmp;
};

