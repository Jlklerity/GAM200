#include "Logger.hpp"
#include <iostream>
#include <chrono>
#include <ctime>
#include <sstream>
#include <iomanip>

// Static Members
std::unique_ptr<Logger> Logger::instance = nullptr;
std::mutex Logger::instanceMutex;

Logger::Logger(const std::string& filename) : logFile(filename, std::ios::out | std::ios::app){}

Logger::~Logger()
{
 
    if (logFile.is_open())
    {
        logFile.close();
    }

}

void Logger::LoggerInit(const std::string& filename)
{
    
    const std::lock_guard<std::mutex> lock(instanceMutex);
    if (!instance)
    {
        instance = std::unique_ptr<Logger>(new Logger(filename));
    }

}

void Logger::LoggerShutdown()
{

    const std::lock_guard<std::mutex> lock(instanceMutex);
    if (instance)
    {
        LOG_INFO(LogCategory::General, "Logging system shutting down.");
        instance.reset(); // Destroy the logger, closes the file stream.
    }

}

Logger* Logger::GetInstance() 
{
    return instance.get();
}

bool Logger::GetConsoleLogging()
{
    Logger* logger = GetInstance();

    if (logger != nullptr)
    {
        const std::lock_guard<std::mutex> lock(logger->logMutex);
        return logger->consoleOutput;
    }

    return false;
}

// Logs a message with a given log level
void Logger::Log(LogLevel level, const std::string& message)
{
    Log(level, LogCategory::General, message);
}

void Logger::Log(LogLevel level, LogCategory category, const std::string& message) 
{

    const std::lock_guard<std::mutex> lock(logMutex); // Ensure thread safety
    const std::string fmt_message = "[" + GetTimeStamp() + "] [" + LevelToString(level) + "] [" + CategoryToString(category) + "] " + message + "\n";

    // Writing to Console
    if (consoleOutput)
    {
        if (level == LogLevel::ERROR || level == LogLevel::CRITICAL)
        {
            std::cerr << fmt_message;
        }

        else
        {
            std::cout << fmt_message;
        }
    }

    // Writing to file
    if (logFile.is_open())
    {
        logFile << fmt_message;
    }

}


void Logger::SetConsoleLogging(bool enable)
{

    Logger* logger = GetInstance();

    if (logger != nullptr)
    {    
        const std::lock_guard<std::mutex> lock(logger->logMutex);
        logger->consoleOutput = enable;
    }

}

void Logger::EnableCategory(LogCategory category) 
{ 
    s_categoryMask.fetch_or(static_cast<uint32_t>(category)); 
}

void Logger::DisableCategory(LogCategory category) 
{ 
    s_categoryMask.fetch_and(~static_cast<uint32_t>(category)); 
}

void Logger::ToggleCategory(LogCategory category) 
{ 
    s_categoryMask.fetch_xor(static_cast<uint32_t>(category)); 
}

bool Logger::IsCategoryEnabled(LogCategory category)
{
    return (s_categoryMask.load(std::memory_order_relaxed) & static_cast<uint32_t>(category)) != 0;
}

std::string Logger::LevelToString(LogLevel level)
{
    
    std::string result;
 
    switch (level)
    {
        case LogLevel::DEBUG:
        result = "DEBUG"; 
        break;

        case LogLevel::INFO:
        result = "INFO"; 
        break;
        
        case LogLevel::WARNING:
        result = "WARNING"; 
        break;

        case LogLevel::ERROR:
        result = "ERROR"; 
        break;

        case LogLevel::CRITICAL:
        result = "CRITICAL"; 
        break;

        default:
        result = "UNKNOWN"; 
        break;
    }

    return result;

}

char const* Logger::CategoryToString(LogCategory category) noexcept {
    switch (category)
    {
        case LogCategory::General: return "GENERAL";
        case LogCategory::Render: return "RENDER";
        case LogCategory::Audio: return "AUDIO";
        case LogCategory::Transform: return "TRANSFORM";
        case LogCategory::Input: return "INPUT";
        case LogCategory::Serialization: return "SERIALIZATION";
        case LogCategory::Physics: return "PHYSICS";
        case LogCategory::Event: return "EVENT";
        case LogCategory::Perf: return "PERF";
        default: return "MULTIPLE";
    }
}

std::string Logger::GetTimeStamp()
{

    std::chrono::system_clock::time_point const now = std::chrono::system_clock::now();
    std::time_t const timestamp = std::chrono::system_clock::to_time_t(now);

    std::tm time_info{};

    #if defined(_WIN32)
        ::localtime_s(&time_info, &timestamp); //Only run on Windows/MSVC where localtime_s is native
    #else
        ::localtime_r(&timestamp, &time_info); // Runs on Linux, macOS, and other compilers using standard c++
    #endif

    std::stringstream output;
    output << std::put_time(&time_info, "%Y-%m-%d %H:%M:%S");
    return output.str();
    
}
