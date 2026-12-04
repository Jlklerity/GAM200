#pragma once

#include <fmod.hpp>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <Audio/SoundSetting.hpp>
#include "Logging/ScopedTimer.hpp"

struct SoundHandle
{
    uint32_t id = 0; // 0 = invalid / "nothing playing"
    explicit operator bool() const { return id != 0; }
};

class AudioSystem
{
public:
    //call this on startup
    static void Init()
    {
        if (!instance) { instance = new AudioSystem(); }
    }

    //call this on exit
    static void Shutdown()
    {
        if (instance)
        {
            delete instance;
            instance = nullptr; // Safety null
        }
    }

    //Returns the single instance
    static AudioSystem* getInstance() 
    { 
        //insert logging here
        return instance;
    }

    // Delete copy/move constructors
    AudioSystem(const AudioSystem&)     = delete;
    AudioSystem& operator=(const AudioSystem&) = delete;
    AudioSystem(AudioSystem&&)    = delete;
    AudioSystem& operator=(AudioSystem&&) = delete;

    //i think we call this in the main game loop?
    void Update();

    //sound related functions
    void LoadSound(const std::string& name, const std::string& path, bool is_stream = false);

    // [CHANGE 2] Replaces PlaySound(name, id, ...) x3. Returns a handle you keep
    //            to control the sound later. Invalid handle if it failed.
    [[nodiscard]] SoundHandle Play(const std::string& name, const SoundSettings& params = {}, Vector2 pos = {});

    // [CHANGE 2] Replaces PlaySound(name). Fire-and-forget, nothing tracked.
    //            Can now be positional too (e.g. a death sound at a location
    //            after the object is already gone). params.loop is ignored here,
    //            since a looping untracked sound could never be stopped.
    void PlayOneShot(const std::string& name, const SoundSettings& params = {}, Vector2 pos = {});

    //stops a sound
    void Stop(SoundHandle h);
    void StopAll();
    void SetPaused(SoundHandle h, bool pause);
    void SetPosition(SoundHandle h, const Vector2& pos);
    void SetVolume(SoundHandle h, float volume);
    void SetOcclusion(SoundHandle h, float occlusion);

    bool IsPlaying(SoundHandle h);
    bool IsPaused(SoundHandle h);

    //set listener position
    void SetListenerPos(const Vector2 pos);

    void SanityTest(const std::string& tag);

private:
    static AudioSystem* instance;
    static constexpr int kMaxChannels = 32;
    FMOD::System* system = nullptr;
    std::unordered_map<std::string, FMOD::Sound*> sounds;
    std::unordered_map<uint32_t, FMOD::Channel*> channels;
    uint32_t                                      nextID = 1; // 0 is reserved as invalid

    FMOD::Channel* StartChannel(const std::string& name, const SoundSettings& params, const Vector2& pos);

    // Returns nullptr if the handle is invalid or the sound already finished.
    FMOD::Channel* Resolve(SoundHandle h) const;

    AudioSystem();
    ~AudioSystem();
};