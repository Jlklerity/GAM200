#pragma once
#include <Audio/AudioSystem.hpp>
#include <Audio/SoundSetting.hpp>
#include <Core/Vector.hpp>
#include <utility>

// One AudioComponent = one sound. The sound name lives in the settings (data),
// so no code ever has to know which sound a component plays.
class AudioComponent
{
public:
    // Authoring-time values (what the serializer reads/writes).
    // Changes here only take effect on the NEXT Play(). For changes while a
    // sound is playing, use the setters below.
    SoundSettings settings;

    AudioComponent() = default;
    explicit AudioComponent(SoundSettings s)
        : settings(std::move(s))
    {
    }

    // Copy is deleted: copies would share one handle, and `for (auto x : v)`
    // style accidents become compile errors instead of silent audio bugs.
    AudioComponent(const AudioComponent&)            = delete;
    AudioComponent& operator=(const AudioComponent&) = delete;

    // Move transfers the handle and leaves the source empty, so the moved-from
    // object's destructor stops nothing. noexcept so vectors move on growth.
    AudioComponent(AudioComponent&& other) noexcept
        : settings(std::move(other.settings)),
          active(other.active)
    {
        other.active = {};
    }

    AudioComponent& operator=(AudioComponent&& other) noexcept
    {
        if (this != &other)
        {
            Stop();
            settings     = std::move(other.settings);
            active       = other.active;
            other.active = {};
        }
        return *this;
    }

    ~AudioComponent() { Stop(); } // otherwise looping sounds outlive the object

    void Play(const Vector2& pos = {});        // tracked, stops any previous instance first
    void PlayOneShot(const Vector2& pos = {}); // untracked, never loops
    void Stop();

    // Runtime controls: update the settings AND the live sound if one is playing.
    void SetPaused(bool pause);
    void SetVolume(float volume);
    void SetOcclusion(float occlusion);
    void SetPosition(const Vector2& pos); // call each frame for moving sources

    bool IsPlaying();
    bool IsPaused();

private:
    SoundHandle active; // runtime state, never serialized
};
