#pragma once

#include <memory>
#include <string>

namespace bane {

// Log levels in increasing severity.
enum class Level {
    DEBUG = 0,
    INFO,
    WARNING,
    ERROR
};

class Logger {
public:
    Logger();
    virtual ~Logger();

    // Global logger instance (for applications / CLI tools).
    static Logger& getInstance();

    void setLevel(Level level);
    Level getLevel() const;

    // Enable ANSI color output on supported terminals.
    void enableColorOutput(bool enable);

    void log(Level level, const std::string& message);

    void debug(const std::string& message);
    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);

protected:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

// Separate singleton used for the library itself, defaults to ERROR level.
class LibraryLogger : public Logger {
public:
    LibraryLogger();
    static LibraryLogger& getInstance();
};

// Convenience free functions.
void log_debug(const std::string& message);
void log_info(const std::string& message);
void log_warning(const std::string& message);
void log_error(const std::string& message);

void lib_log_debug(const std::string& message);
void lib_log_info(const std::string& message);
void lib_log_warning(const std::string& message);
void lib_log_error(const std::string& message);

} // namespace bane
