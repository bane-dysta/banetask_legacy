#pragma once

#include <string>
#include <memory>

namespace bane {

// 将Level枚举移到类外部，这样其他文件可以直接使用
enum class Level {
    DEBUG,
    INFO,
    WARNING,
    ERROR
};

// 基础Logger类
class Logger {
public:
    static Logger& getInstance();
    
    void setLevel(Level level);
    Level getLevel() const;  // 新增：获取当前日志级别
    void enableColorOutput(bool enable);
    
    void log(Level level, const std::string& message);
    
    // 便捷方法
    void debug(const std::string& message);
    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);
    
protected:
    Logger();  // 改为protected以允许继承
    
    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

// 新增：库专用Logger
class LibraryLogger : public Logger {
public:
    static LibraryLogger& getInstance();
    
private:
    LibraryLogger();  // 构造函数设置默认级别为ERROR
};

// 应用程序使用的便捷函数
void log_debug(const std::string& message);
void log_info(const std::string& message);
void log_warning(const std::string& message);
void log_error(const std::string& message);

// 库内部使用的便捷函数
void lib_log_debug(const std::string& message);
void lib_log_info(const std::string& message);
void lib_log_warning(const std::string& message);
void lib_log_error(const std::string& message);

} // namespace bane 