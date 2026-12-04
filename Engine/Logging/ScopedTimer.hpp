/**
 * @file  ScopedTimer.hpp
 * @author Teo Zijie
 * @brief Logs how long a scope took, measured from construction to destruction.
 */
#pragma once
#include <chrono>
#include <string>

// Choice between One-off timer and per-frame timer
enum class TimerMode
{
    Log,
    Accumulate
};

/************************************************************************/
/*!
\class ScopedTimer
\brief
Measures the execution time of a scope using RAII.

A ScopedTimer starts measuring time when it is constructed and calculates
the elapsed duration when it is destroyed. This allows the execution time
of a function or code block to be measured automatically, since the
destructor is called when the timer leaves its scope.

The timer is intended for performance monitoring and debugging. For example,
a ScopedTimer can be created at the beginning of a game system, resource
loading function, or other operation to determine how long that operation
takes to complete.

The timer cannot be copied or assigned to prevent multiple timer objects
from incorrectly representing the same measurement.
*/
/************************************************************************/
class ScopedTimer
{    
    public:
    
    static void FlushStats();
    
    /*************************************************************************/
    /*!
    \brief
    Starts measuring the execution time of the specified scope.
    
    Records the current time when the ScopedTimer is constructed. The timer
    remains active until the object is destroyed.
    
    \param systemName
    Name used to identify the scope or system being measured in the log.
    
    \note
    Creating a ScopedTimer starts the measurement automatically, so no
    separate start function is required.
    */
   /*************************************************************************/
   explicit ScopedTimer(char const* name, TimerMode mode = TimerMode::Log);
   
   /*************************************************************************/
   /*!
   \brief
   Stops the timer and records the elapsed execution time.
   
   The elapsed duration is calculated from the time recorded during
   construction until destruction. This allows the timer to automatically
   measure the complete lifetime of its scope.
   
   \note
   The destructor is called automatically when the ScopedTimer leaves its
   scope.
   */
  /*************************************************************************/
  ~ScopedTimer();
  
  /************************************************************************/
  /*!
  \brief
  Prevents copying and moving of ScopedTimer objects.
  
  A ScopedTimer represents a single timing operation associated with the
  lifetime of a specific scope. Copying or moving the timer could cause
  multiple objects to represent the same timing operation or cause the
  measurement to become associated with a different scope.
  
  Copy construction, copy assignment, move construction, and move assignment
  are therefore disabled.
  */
 /************************************************************************/
 ScopedTimer(const ScopedTimer&)            = delete;
 ScopedTimer& operator=(const ScopedTimer&) = delete;
 ScopedTimer(ScopedTimer&&)                 = delete;
 ScopedTimer& operator=(ScopedTimer&&)      = delete;
 
 private:
 
    static void Record(char const* name, double ms);
    
    std::string                           m_name;  // Name used to identify the scope being measured.
    TimerMode                             m_mode;
    std::chrono::steady_clock::time_point m_start; // Time point recorded when the timer is constructed.

};

// Token-pasting helpers so multiple timers in the same function get unique variable names
#define TIMER_CONCAT_INNER(a, b) a##b
#define TIMER_CONCAT(a, b) TIMER_CONCAT_INNER(a, b)

#ifndef NDEBUG
#    define PROFILE_SCOPE(name) const ScopedTimer TIMER_CONCAT(scopedTimer_, __LINE__)(name, TimerMode::Log)
#    define PROFILE_SCOPE_ACCUM(name) const ScopedTimer TIMER_CONCAT(scopedTimer_, __LINE__)(name, TimerMode::Accumulate)
#    define PROFILE_FLUSH() ScopedTimer::FlushStats()
#else
#    define PROFILE_SCOPE(name) ((void)0)
#    define PROFILE_SCOPE_ACCUM(name) ((void)0)
#    define PROFILE_FLUSH() ((void)0)
#endif