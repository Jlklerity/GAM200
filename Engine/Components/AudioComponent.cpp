#include "Logging/Logger.hpp"
#include <Audio/AudioSystem.hpp>
#include <Components/AudioComponent.hpp>

void AudioComponent::Play(const Vector2& pos)
{
    // Deserialized components start with all defaults, so an empty name must be harmless.
    if (settings.soundName.empty())
    {
        LOG_WARNING(LogCategory::Audio, "AudioComponent::Play: no soundName set.");
        return;
    }

    AudioSystem* audio = AudioSystem::getInstance();
    if (!audio)
        return;

    // Without this, replaying would orphan the previous instance (still audible, untracked).
    Stop();

    // The system warns if the name isn't loaded and returns an invalid handle.
    active = audio->Play(settings.soundName, settings, pos);
}

void AudioComponent::PlayOneShot(const Vector2& pos)
{
    if (settings.soundName.empty())
    {
        LOG_WARNING(LogCategory::Audio, "AudioComponent::PlayOneShot: no soundName set.");
        return;
    }

    AudioSystem* audio = AudioSystem::getInstance();
    if (!audio)
        return;

    // A looping one-shot has no handle, so it could never be stopped.
    SoundSettings oneShot = settings;
    oneShot.loop          = false;
    audio->PlayOneShot(settings.soundName, oneShot, pos);
}

void AudioComponent::Stop()
{
    // Null-checked: the destructor can run after AudioSystem::Shutdown().
    // In that case FMOD has already stopped everything.
    if (active)
    {
        if (AudioSystem* audio = AudioSystem::getInstance())
            audio->Stop(active);
    }
    active = {};
}

void AudioComponent::SetPaused(bool pause)
{
    if (AudioSystem* audio = AudioSystem::getInstance())
        audio->SetPaused(active, pause);
}

void AudioComponent::SetVolume(float volume)
{
    settings.volume = volume;
    if (AudioSystem* audio = AudioSystem::getInstance())
        audio->SetVolume(active, volume);
}

void AudioComponent::SetOcclusion(float occlusion)
{
    settings.occlusion = occlusion;
    if (AudioSystem* audio = AudioSystem::getInstance())
        audio->SetOcclusion(active, occlusion);
}

void AudioComponent::SetPosition(const Vector2& pos)
{
    if (!settings.spatial)
        return;
    if (AudioSystem* audio = AudioSystem::getInstance())
        audio->SetPosition(active, pos);
}

bool AudioComponent::IsPlaying()
{
    AudioSystem* audio = AudioSystem::getInstance();
    return audio && audio->IsPlaying(active);
}

bool AudioComponent::IsPaused()
{
    AudioSystem* audio = AudioSystem::getInstance();
    return audio && audio->IsPaused(active);
}
