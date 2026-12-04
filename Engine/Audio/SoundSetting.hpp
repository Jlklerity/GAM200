#pragma once
#include <Core/Vector.hpp>
#include <string>

// public so the editor/serializer can build it
// discuss with damian
struct SoundSettings
{
    std::string soundName; // key into AudioSystem's loaded sounds (comes from JSON)
    float       volume   = 1.f;
    float       minRange = 1.f; // keep >= the listener z offset or nothing reaches full volume
    float       maxRange = 50.f;
    bool        loop     = false;
    bool        spatial  = true;
    // RUNTIME STATE, do not serialize. Set by game code (e.g. the raycast in SoundBox).
    float occlusion = 0.f;
};