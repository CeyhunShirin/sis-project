#pragma once

#include <fstream>
#include <mutex>
#include <string>

namespace sis {

enum class LogLevel { Info, Warn, Error };

// Very small thread-safe file logger.
// If the log file cannot be opened the logger quietly falls back to stderr,
// so a missing log directory never stops the application.
class Logger {
public:
    static Logger& instance();

    // Opens (appends to) the given file. Safe to call more than once.
    void open(const std::string& path);

    void info(const std::string& message);
    void warn(const std::string& message);
    void error(const std::string& message);

private:
    Logger() = default;
    void write(LogLevel level, const std::string& message);

    std::mutex mutex_;
    std::ofstream file_;
    bool use_stderr_ = true;
};

}  // namespace sis
