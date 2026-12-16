#include "logger.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace sis {

namespace {

const char* level_name(LogLevel level) {
    switch (level) {
        case LogLevel::Info:
            return "INFO";
        case LogLevel::Warn:
            return "WARN";
        case LogLevel::Error:
            return "ERROR";
    }
    return "INFO";
}

std::string timestamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm_buf{};
    gmtime_r(&t, &tm_buf);
    std::ostringstream out;
    out << std::put_time(&tm_buf, "%Y-%m-%dT%H:%M:%SZ");
    return out.str();
}

}  // namespace

Logger& Logger::instance() {
    static Logger logger;
    return logger;
}

void Logger::open(const std::string& path) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (file_.is_open()) {
        file_.close();
    }
    file_.open(path, std::ios::app);
    use_stderr_ = !file_.is_open();
}

void Logger::info(const std::string& message) { write(LogLevel::Info, message); }
void Logger::warn(const std::string& message) { write(LogLevel::Warn, message); }
void Logger::error(const std::string& message) { write(LogLevel::Error, message); }

void Logger::write(LogLevel level, const std::string& message) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::ostream& out = use_stderr_ ? std::cerr : static_cast<std::ostream&>(file_);
    out << timestamp() << " [" << level_name(level) << "] " << message << std::endl;
}

}  // namespace sis
