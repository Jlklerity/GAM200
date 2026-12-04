#include "ScopedTimer.hpp"
#include "Logger.hpp"
#include <unordered_map>
#include <algorithm>
#include <iomanip>
#include <sstream>


namespace
{
    struct Stat
    {
        double TotalMs = 0.0;
        double MaxMs   = 0.0;
        int    Calls   = 0;
    };

    std::unordered_map<std::string, Stat>& GetStats()
    {
        static std::unordered_map<std::string, Stat> stats;
        return stats;
    }
}

void ScopedTimer::Record(char const* name, double ms) 
{
    Stat& stat = GetStats()[std::string{name}]; 
    stat.TotalMs += ms;
    stat.MaxMs = std::max(stat.MaxMs, ms);
    ++stat.Calls;
}

void ScopedTimer::FlushStats() 
{

    std::unordered_map<std::string, Stat>& stats = GetStats();

    for (auto const& [name, stat] : stats)
    {
        
        double const average_ms = (stat.Calls > 0) ? stat.TotalMs / stat.Calls : 0.0;

        std::ostringstream output;
        output << name << ": avg " << std::fixed << std::setprecision(3) << average_ms << " ms, max " << stat.MaxMs << " ms (" << stat.Calls << " calls)";
        LOG_INFO(LogCategory::Perf, output.str());

    }

    stats.clear();

}

ScopedTimer::ScopedTimer(char const* name, TimerMode mode) : m_name(name), m_mode(mode),  m_start(std::chrono::steady_clock::now()){}

ScopedTimer::~ScopedTimer()
{

    std::chrono::steady_clock::duration const elapsed = std::chrono::steady_clock::now() - m_start;

    //Calculate duration in milleseconds
    double const duration_ms = std::chrono::duration<double, std::milli>(elapsed).count();

    if (m_mode == TimerMode::Accumulate)
    {
        Record(m_name.c_str(), duration_ms);
        return;
    }

    //Format and log the result using logger
    std::ostringstream output;
    output << m_name << " took " << std::fixed << std::setprecision(3) << duration_ms << " ms";
    LOG_DEBUG(LogCategory::Perf, output.str());
}

