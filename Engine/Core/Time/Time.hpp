/**
 * @file  Time.hpp
 * @author Jeremy Lim
 * @brief High-resolution clock in seconds.
 */
#pragma once

namespace Time
{
    // High-resolution time in seconds from an arbitrary start. Only differences are meaningful.
    double GetTime() noexcept;
}