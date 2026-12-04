#include "Core/Time/Time.hpp"
#include "Core/Platform/Platform.hpp"

double Time::GetTime() noexcept
{
    return static_cast<double>(SDL_GetPerformanceCounter()) / static_cast<double>(SDL_GetPerformanceFrequency());
}