#include "AudioSystem.hpp"
#include "fmod_errors.h"
#include "Logging/Logger.hpp"
#include <algorithm>
#include "Logging/ScopedTimer.hpp"

AudioSystem* AudioSystem::instance = nullptr;

namespace
{
    // [CHANGE 10] One place that converts engine coords -> FMOD coords. Your
    //             header note says you need converters; when the coordinate
    //             systems get settled, this is the only function to edit.
    //             z is 0 for everything (see SetListenerPos).
    FMOD_VECTOR ToFMOD(const Vector2& p) { return FMOD_VECTOR{p.x, p.y, 0.f}; }

    // [CHANGE 4] Helper so every FMOD call result gets checked and logged
    //            without 4 lines of boilerplate each time.
    bool Ok(FMOD_RESULT result, const std::string& context)
    {
        if (result == FMOD_OK)
        {
            return true;
        }
        LOG_WARNING(LogCategory::Audio, "AudioSystem: " + context + ": " + FMOD_ErrorString(result));
        return false;
    }
}

AudioSystem::AudioSystem()
{
    FMOD_RESULT result = FMOD::System_Create(&system);
    if (result != FMOD_OK)
    {
        LOG_ERROR(LogCategory::Audio, std::string("FMOD failed to initialize: ") + FMOD_ErrorString(result));
        system = nullptr;
        return;
    }

    result = system->setSoftwareFormat(0, FMOD_SPEAKERMODE_STEREO, 0);
    if (result != FMOD_OK)
    {
        LOG_ERROR(LogCategory::Audio, std::string("Speaker mode setup failed: ") + FMOD_ErrorString(result));
        system->release();
        system = nullptr;
        return;
    }

    result = system->init(kMaxChannels, FMOD_INIT_NORMAL, nullptr);
    if (result != FMOD_OK)
    {
        LOG_ERROR(LogCategory::Audio, std::string("FMOD init failed: ") + FMOD_ErrorString(result));
        system->release();
        system = nullptr;
        return;
    }

    // [CHANGE 9] std::cout replaced with the logger you already use elsewhere.
    LOG_INFO(LogCategory::Audio, "FMOD instance initialized.");
}

AudioSystem ::~AudioSystem()
{
    // cleans up all the sounds
    for (auto& pair : sounds)
    {
        if (pair.second != nullptr)
        {
            pair.second->release();
        }
    }
    sounds.clear(); // clear the map, deletes the pairs and audio names
    LOG_INFO(LogCategory::Audio, "Sounds released.");

    // clean up system
    if (system != nullptr)
    {
        system->close();
        system->release();
    }
    LOG_INFO(LogCategory::Audio, "FMOD system released.");
}

void AudioSystem::Update() 
{ 
    //empty channel clearing logic here
    std::erase_if(channels, [](std::pair<const int, FMOD::Channel*> entry)
    {
        bool is_playing = false;
        return entry.second->isPlaying(&is_playing) != FMOD_OK || !is_playing;
    });
    system->update();
}

//loads a sound
//streams should be used for audio clips over 10 seconds according to gemini
//since we wont have bg audio (or maybe just 1) istsream will prob always
//be false
void AudioSystem::LoadSound(const std::string& name, const std::string& path, bool is_stream)
{
    PROFILE_SCOPE("AudioSystem::LoadSound");
    // Don't duplicate load sounds
    if (sounds.find(name) != sounds.end())
    {
        return;
    }

    FMOD::Sound* new_sound{nullptr};
    FMOD_RESULT  result;

    // [CHANGE 3] Both branches now load with FMOD_DEFAULT (2D). Previously
    //            non-streams were forced to FMOD_3D, which made even UI sounds
    //            play "at the origin" and get attenuated/panned relative to the
    //            listener, and streams were inconsistently 2D. 2D/3D is now set
    //            per play call in StartChannel().
    if (is_stream)
    {
        result = system->createStream(path.c_str(), FMOD_DEFAULT, nullptr, &new_sound);
    }
    else
    {
        result = system->createSound(path.c_str(), FMOD_DEFAULT, nullptr, &new_sound);
    }

    if (result == FMOD_OK)
    {
        sounds[name] = new_sound;
        LOG_DEBUG(LogCategory::Audio, "AudioSystem: loaded '" + name + "' from '" + path + "'.");
    }
    else
    {
        LOG_ERROR(LogCategory::Audio, "AudioSystem::LoadSound: failed to load: '" + path + "' as '" + name +
                                          "': " + FMOD_ErrorString(result));
    }
}

// ---------------------------------------------------------------------------
// Playing
// ---------------------------------------------------------------------------

// [CHANGE 4] The ONE place a sound is started. It replaces the copy-pasted
//            bodies of the old overloads and fixes their problems:
//              - set3DAttributes was called BEFORE the null check, so a failed
//                playSound dereferenced a null channel (now: return early).
//              - results of playSound/set3DAttributes were ignored.
//              - the 3D overloads silently returned on a missing sound, now it
//                warns like the 2D one did.
//              - the 3D overloads never handled an existing id, so the old
//                channel kept playing untracked. Not an issue anymore: ids are
//                always fresh (CHANGE 1).
FMOD::Channel* AudioSystem::StartChannel(const std::string& name, const SoundSettings& p, const Vector2& pos)
{
    auto it = sounds.find(name);
    if (it == sounds.end())
    {
        LOG_WARNING(LogCategory::Audio, "AudioSystem::Play: no sound named '" + name + "' is loaded.");
        return nullptr;
    }

    // Start paused to config sound
    FMOD::Channel*    channel = nullptr;
    FMOD_RESULT const result  = system->playSound(it->second, nullptr, true, &channel);
    if (result != FMOD_OK || channel == nullptr)
    {
        LOG_ERROR(LogCategory::Audio, "AudioSystem::Play: could not play '" + name + "': " + FMOD_ErrorString(result));
        return nullptr;
    }

    // [CHANGE 3] 2D/3D chosen here. Mode is built explicitly because
    //            Channel::setMode REPLACES the whole mode, and the old
    //            setMode(FMOD_LOOP_NORMAL) alone wiped the other flags.
    //Sets mode on a per sound basis instead of a global basis
    const FMOD_MODE mode    = (p.spatial ? FMOD_3D : FMOD_2D) | FMOD_3D_WORLDRELATIVE | FMOD_3D_INVERSEROLLOFF |
                           (p.loop ? FMOD_LOOP_NORMAL : FMOD_LOOP_OFF);
    Ok(channel->setMode(mode), "could not set mode for '" + name + "'");

    Ok(channel->setVolume(p.volume), "could not set volume for '" + name + "'");

    if (p.spatial)
    {
        FMOD_VECTOR const fm_pos = ToFMOD(pos);
        Ok(channel->set3DAttributes(&fm_pos, nullptr), "could not set position for '" + name + "'");

        // [CHANGE 5] min/max range was in your AudioComponent draft but never
        //            applied anywhere. Without this FMOD uses its defaults.
        Ok(channel->set3DMinMaxDistance(p.minRange, p.maxRange), "could not set range for '" + name + "'");

        if (p.occlusion > 0.f)
        {
            Ok(channel->set3DOcclusion(p.occlusion, 0.f), "could not set occlusion for '" + name + "'");
        }
    }

    Ok(channel->setPaused(false), "could not unpause '" + name + "'");
    return channel;
}

// [CHANGE 1][CHANGE 2] Replaces the three tracked PlaySound overloads.
SoundHandle AudioSystem::Play(const std::string& name, const SoundSettings& params, Vector2 pos)
{
    FMOD::Channel* channel = StartChannel(name, params, pos);
    if (channel == nullptr)
    {
        return {};
    }

    if (nextID == 0)
    {
        nextID = 1; // skip 0 if the counter ever wraps
    }
    const uint32_t id = nextID++;
    channels[id]      = channel;
    return SoundHandle{id};
}

// [CHANGE 2] Replaces PlaySound(name). Untracked, so nothing is stored.
void AudioSystem::PlayOneShot(const std::string& name, const SoundSettings& params, Vector2 pos)
{
    StartChannel(name, params, pos);
}

//checks for validity of channel, if valid returns channel
FMOD::Channel* AudioSystem::Resolve(SoundHandle h) const
{
    if (!h)
    {
        return nullptr;
    }
    auto it = channels.find(h.id);
    return it != channels.end() ? it->second : nullptr;
}

//cuts off the sound completely
void AudioSystem::Stop(SoundHandle h)
{
    auto it = channels.find(h.id);
    if (it == channels.end())
    {
        return;
    }

    if (it->second != nullptr)
    {
        it->second->stop();
    }
    channels.erase(it);
}

//self explanitory
void AudioSystem::StopAll()
{
    for (auto& pair : channels)
    {
        if (pair.second != nullptr)
        {
            pair.second->stop();
        }
    }
    channels.clear();
}

// [CHANGE 6] New. Previously position was set once when the sound started, so a
//            sound attached to a moving object stayed where it began. Call this
//            each frame (the AudioComponent can forward its owner's position).
void AudioSystem::SetPosition(SoundHandle h, const Vector2& pos)
{
    if (FMOD::Channel* ch = Resolve(h))
    {
        FMOD_VECTOR const fm_pos = ToFMOD(pos);
        ch->set3DAttributes(&fm_pos, nullptr);
    }
}

// [CHANGE 6] New. Needed for the raycast/occlusion idea you mentioned, because
//            occlusion changes over time as things move between source and listener.
void AudioSystem::SetOcclusion(SoundHandle h, float occlusion)
{
    if (FMOD::Channel* ch = Resolve(h))
    {
        ch->set3DOcclusion(occlusion, 0.f);
    }
}

// [CHANGE 14] New. Per-instance volume (fades, settings menus, etc.).
void AudioSystem::SetVolume(SoundHandle h, float volume)
{
    if (FMOD::Channel* ch = Resolve(h))
    {
        ch->setVolume(volume);
    }
}

//sets pause state of channel
void AudioSystem::SetPaused(SoundHandle h, bool paused)
{
    if (FMOD::Channel* ch = Resolve(h))
    {
        ch->setPaused(paused);
    }
}

//check if a channel is playing
bool AudioSystem::IsPlaying(SoundHandle h)
{
    FMOD::Channel* ch = Resolve(h);
    if (ch == nullptr)
    {
        return false;
    }

    bool is_playing = false;
    return ch->isPlaying(&is_playing) == FMOD_OK && is_playing;
}

//checks if channel paused
bool AudioSystem::IsPaused(SoundHandle h)
{
    FMOD::Channel* ch = Resolve(h);
    if (ch == nullptr)
    {
        return false;
    }

    bool is_paused = false;
    return ch->getPaused(&is_paused) == FMOD_OK && is_paused;
}

void AudioSystem::SetListenerPos(const Vector2 pos) { 
    FMOD_VECTOR const fm_pos{pos.x, pos.y, -5}; //hard coded pad, change later
    system->set3DListenerAttributes(0, &fm_pos, nullptr, nullptr, nullptr);
}

void AudioSystem::SanityTest(const std::string& tag) { 
    auto it = sounds[tag];
    system->playSound(it, nullptr, false, nullptr);
}