/**
 * @file  Logger.hpp
 * @author Teo Zijie
 * @brief Thread-safe singleton logger writing to a file and, optionally, the console.
 */
#pragma once
#include <mutex> // protect shared data from being accessed by multiple threads simultaneously (forbid two messages trying to print at the same time.).
#include <memory>
#include <string>
#include <fstream>
#include <atomic>
#include <cstdint>

/************************************************************************/
/* !
\enum LogLevel
\brief
Represents the severity levels of log messages.

This enumeration categorizes log messages according to their importance,
allowing developers to distinguish debugging information, general
application events, warnings, errors, and critical failures.
*/
/************************************************************************/
// NOLINTBEGIN(readability-identifier-naming) - Logging levels intentionally use uppercase names. (This is for clang-tidy)
enum class LogLevel
{
    DEBUG,
    INFO,
    WARNING,
    ERROR,
    CRITICAL
};
// NOLINTEND(readability-identifier-naming)

enum class LogCategory : uint32_t
{
    General = 1u << 0,
    Render = 1u << 1,
    Audio = 1u << 2,
    Transform = 1u << 3,
    Input = 1u << 4,
    Serialization = 1u << 5,
    Physics = 1u << 6,
    Event = 1u << 7,
    Perf = 1u << 8,
    All = 0xFFFFFFFFu
};

/************************************************************************/
/*!
\class Logger
\brief
Provides a centralized logging system for an application.

This class implements the Singleton design pattern to provide a shared
logger instance that can be accessed by different parts of the application.
It supports logging messages with different severity levels to a file and
optionally to the console.

Mutexes are used to synchronize access to shared logging resources, helping
prevent concurrent logging operations from interfering with one another.
The logger's lifecycle is managed explicitly through initialization and
shutdown functions.

Typical use cases include recording application startup and shutdown,
tracking program execution during debugging, reporting failed operations,
and documenting critical errors.
*/
/************************************************************************/
class Logger{

    public:

    /*************************************************************************/
    /*!
    \brief
     Destroys the logger instance.

     Releases the resources owned by the logger. The associated output file
     stream is closed when it is destroyed.

     This destructor is public, but LoggerShutdown() should normally be used
     to manage the lifecycle of the global logger instance.
    */
    /*************************************************************************/
    ~Logger();

    /*************************************************************************/
    /*!
    \brief
     Initializes the global logger instance.

     Creates the logger using the specified filename and prepares it for
     recording application messages. This function should be called before
     other parts of the application attempt to log messages.

    \param filename
     The path to the file where log messages will be written.

    \note
     The implementation should define how repeated initialization requests
     are handled.
    */
    /*************************************************************************/
    static void LoggerInit(const std::string& filename);

    /*************************************************************************/
    /*!
    \brief
     Shuts down the global logger instance.

     Releases the logger instance managed by the Singleton and allows its
     owned resources to be destroyed. This function should be called after
     the application has finished recording log messages.
    */
    /*************************************************************************/
    static void LoggerShutdown();

    /*************************************************************************/
    /*!
    \brief
     Retrieves the current global logger instance.

     Provides access to the logger initialized by LoggerInit() without
     requiring callers to construct a logger directly.

    \return
     A pointer to the logger instance, or nullptr if no instance is available.

    \note
     The returned pointer is non-owning. Callers should not delete it or
     retain it beyond the lifetime of the logger instance.
    */
    /*************************************************************************/
    static Logger* GetInstance();

    /************************************************************************/
    /*!
    \brief
    Retrieves the current console logging state.

    Checks whether console output is currently enabled for the global logger
    instance. This can be used to determine the current state before toggling
    console logging or updating a user interface element such as a settings
    button.

    \return
    True if console logging is enabled, or false if console logging is disabled
    or the logger instance is unavailable.
    */
    /************************************************************************/
    static bool GetConsoleLogging();
    
    /*************************************************************************/
    /*!
    \brief
     Records a message with the specified severity level.

     Writes a log entry containing the message and its associated severity.
     The entry can be written to the log file and, if console output is
     enabled, to the console.

     This function is useful for recording application events, debugging
     information, unexpected conditions, and errors encountered during
     execution.

    \param level
     The severity level assigned to the message.

    \param message
     The text describing the event or condition being recorded.
    */
    /*************************************************************************/
    void Log(LogLevel level, const std::string& message);

    void Log(LogLevel level, LogCategory category, const std::string& message);

    /*************************************************************************/
    /*!
    \brief
     Enables or disables console logging.

     Controls whether log messages are displayed in the console in addition
     to being written to the log file. This is useful when console output is
     needed during development but should be suppressed during other runs.

    \param enable
     True to enable console output, or false to disable it.

    \note
     The effect of this function depends on how consoleOutput is updated
     by its implementation.
    */
    /*************************************************************************/
    static void SetConsoleLogging(bool enable);

    static void EnableCategory(LogCategory category);

    static void DisableCategory(LogCategory category);

    static void ToggleCategory(LogCategory category);

    static bool IsCategoryEnabled(LogCategory category);

    /*************************************************************************/
    /*!
    \brief
     Prevents copying and moving of logger instances.

     Copy construction, copy assignment, move construction, and move
     assignment are disabled to prevent duplication or transfer of logger
     objects and their associated resources.

     This restriction supports the Singleton design by preventing ordinary
     copying and moving of logger instances.
    */
    /*************************************************************************/
    Logger(const Logger&)            = delete;
    Logger& operator=(const Logger&) = delete;
    Logger(const Logger&&)           = delete;
    Logger& operator=(const Logger&&) = delete;
    
private:
    
    /*************************************************************************/
    /*!
    \brief
     Constructs a logger instance.

     Opens the specified file for recording log messages. The constructor is
     private to prevent application code from creating logger instances
     directly. Initialization is performed through LoggerInit().

    \param filename
     The path to the file used to store log messages.
    */
    /*************************************************************************/
    Logger(const std::string& filename);

    /*************************************************************************/
    /*!
    \brief
     Converts a log level into its textual representation.

     Produces the text associated with a severity level so that log entries
     can identify whether a message is informational, a warning, an error,
     or another supported category.

    \param level
     The severity level to convert.

    \return
     The textual representation of the specified log level.
    */
    /*************************************************************************/
    static std::string LevelToString(LogLevel level);

    static char const* CategoryToString(LogCategory category) noexcept;

    /*************************************************************************/
    /*!
    \brief
     Generates a timestamp for a log entry.

     Creates a formatted representation of the time used to identify when
     a message is recorded. Timestamps help developers trace the order and
     timing of events when investigating application behavior.

    \return
     A formatted timestamp string.
    */
    /*************************************************************************/
    static std::string GetTimeStamp();


    std::ofstream logFile; // Output file stream used to store log messages.
    std::mutex logMutex; // Synchronizes logging operations that access shared logging resources.
    bool consoleOutput = true; // Determines whether log messages are also displayed in the console.

    static std::unique_ptr<Logger> instance; // Owns the global logger instance.
    static std::mutex instanceMutex; // Synchronizes access to the global logger instance during lifecycle operations.
    inline static std::atomic<std::uint32_t> s_categoryMask{static_cast<uint32_t>(LogCategory::All)};

};

/**********************************************************************************************/
// Global helper macros that safely checks if the system is alive before writing
/**********************************************************************************************/

/************************************************************************/
/* !
\brief
Logs a DEBUG message if the logger is available.

This macro provides a convenient way to record detailed diagnostic
information during development, such as variable states or execution steps.
If the logger has not been initialized or is unavailable, the message
is not logged.
*/
/************************************************************************/
//#define LOG_DEBUG(msg) if(Logger::getInstance()) Logger::getInstance()->log(LogLevel::DEBUG, msg)

/************************************************************************/
/*!
\brief
Logs an INFO message if the logger is available.

This macro is intended for recording normal application events, such as
successful initialization, loading completion, or scene transitions.
*/
/************************************************************************/
//#define LOG_INFO(msg) if(Logger::getInstance()) Logger::getInstance()->log(LogLevel::INFO, msg)

/************************************************************************/
/* !
\brief
Logs a WARNING message if the logger is available.

This macro records unexpected conditions that may require attention but
do not necessarily prevent the application from continuing.
*/
/************************************************************************/
//#define LOG_WARNING(msg) if(Logger::getInstance()) Logger::getInstance()->log(LogLevel::WARNING, msg)

/************************************************************************/
/* !
\brief
Logs an ERROR message if the logger is available.

This macro records failures that prevent an operation from completing
successfully, such as failing to load a resource or open a file.
*/
/************************************************************************/
//#define LOG_ERROR(msg) if(Logger::getInstance()) Logger::getInstance()->log(LogLevel::ERROR, msg)

/************************************************************************/
/* !
\brief
Logs a CRITICAL message if the logger is available.

This macro records severe failures that may compromise the application's
ability to continue operating normally.
*/
/************************************************************************/
//#define LOG_CRITICAL(msg) if(Logger::getInstance()) Logger::getInstance()->log(LogLevel::CRITICAL, msg)


/************************************************************************/

// NOLINTBEGIN(cppcoreguidelines-avoid-do-while)
#define LOG_WRITE(level, cat, msg) do { if (Logger* logger_ = Logger::GetInstance()) logger_->Log(level, cat, msg); } while(0)

// Verbose logs: Active in Debug builds, completely compiled out in Release / Web builds
#ifndef NDEBUG

#define LOG_DEBUG(cat, msg) do { if (Logger::IsCategoryEnabled(cat)) LOG_WRITE(LogLevel::DEBUG, cat, msg); } while(0)

#define LOG_INFO(cat, msg) do { if (Logger::IsCategoryEnabled(cat)) LOG_WRITE(LogLevel::INFO, cat, msg); } while(0)

#define LOG_WARNING(cat, msg) do { if (Logger::IsCategoryEnabled(cat)) LOG_WRITE(LogLevel::WARNING, cat, msg); } while(0)

#else

#define LOG_DEBUG(cat, msg) ((void)0)

#define LOG_INFO(cat, msg) ((void)0)

#define LOG_WARNING(cat, msg) ((void)0)

#endif // !NDEBUG
// NOLINTEND(cppcoreguidelines-avoid-do-while)

#define LOG_ERROR(cat, msg) LOG_WRITE(LogLevel::ERROR, cat, msg)

#define LOG_CRITICAL(cat, msg) LOG_WRITE(LogLevel::CRITICAL, cat, msg)
