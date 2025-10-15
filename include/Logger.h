#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#include <mutex>
#include <map>
#include <memory>
#include <iostream>

/**
 * @class Logger
 * @brief 日志记录器，支持多种日志级别并输出到文件和控制台
 */
class Logger {
public:
    /**
     * 日志级别枚举
     */
    enum class LogLevel {
        DEBUG = 0,    // 调试信息，通常仅在调试模式下记录
        SKIP = 1,     // 跳过信息，略高于调试
        INFO = 2,     // 普通信息
        WARNING = 3,  // 警告信息
        ERROR = 4     // 错误信息
    };

    /**
     * 控制台输出颜色枚举
     */
    enum class ConsoleColor {
        DEFAULT = 0,  // 默认颜色
        RED,          // 红色（错误）
        YELLOW,       // 黄色（警告）
        GREEN,        // 绿色（成功）
        BLUE,         // 蓝色（信息）
        CYAN,         // 青色（调试）
        MAGENTA       // 紫色（特殊）
    };

    /**
     * 获取全局Logger实例
     * @return Logger实例的引用
     */
    static Logger& getInstance();

    /**
     * 初始化日志器
     * @param logFilePath 日志文件路径
     * @param fileMinLevel 文件最小日志级别，低于此级别的日志不会被记录到文件
     * @param consoleMinLevel 控制台最小日志级别，低于此级别的日志不会显示在控制台
     * @param enableConsoleColor 是否启用控制台彩色输出
     */
    void init(const std::string& logFilePath, 
              LogLevel fileMinLevel = LogLevel::INFO,
              LogLevel consoleMinLevel = LogLevel::INFO,
              bool enableConsoleColor = true);

    /**
     * 记录调试级别日志
     * @param message 日志消息
     */
    void debug(const std::string& message);

    /**
     * 记录跳过级别日志（介于DEBUG和INFO之间）
     * @param message 日志消息
     */
    void skip(const std::string& message);

    /**
     * 记录信息级别日志
     * @param message 日志消息
     */
    void info(const std::string& message);

    /**
     * 记录警告级别日志
     * @param message 日志消息
     */
    void warning(const std::string& message);

    /**
     * 记录错误级别日志
     * @param message 日志消息
     */
    void error(const std::string& message);

    /**
     * 记录用户界面级别信息 - 总是显示在控制台，但不记录到日志文件
     * @param message 显示消息
     * @param color 可选的控制台颜色
     */
    void display(const std::string& message, ConsoleColor color = ConsoleColor::DEFAULT);

    /**
     * 记录用户界面级别错误 - 总是显示在stderr，并记录到日志文件
     * @param message 错误消息
     */
    void displayError(const std::string& message);

    /**
     * 关闭日志文件
     */
    void close();

    /**
     * 重置Logger状态（仅用于测试）
     * 这将释放当前实例，并允许创建新的实例
     */
    static void reset();

    /**
     * 禁用拷贝构造函数和赋值操作符
     */
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

private:
    /**
     * 私有构造函数，实现单例模式
     */
    Logger();
    
    /**
     * 析构函数，确保文件关闭
     */
    ~Logger();

    /**
     * 记录日志的内部方法
     * @param level 日志级别
     * @param message 日志消息
     * @param forceConsole 是否强制输出到控制台
     * @param consoleColor 控制台输出颜色
     * @param useStderr 是否使用标准错误输出
     */
    void log(LogLevel level, const std::string& message, 
             bool forceConsole = false, 
             ConsoleColor consoleColor = ConsoleColor::DEFAULT,
             bool useStderr = false);

    /**
     * 获取日志级别对应的字符串
     */
    std::string getLevelString(LogLevel level) const;

    /**
     * 获取当前时间的字符串表示
     */
    std::string getCurrentTimeString() const;

    /**
     * 获取控制台颜色的ANSI转义序列
     * @param color 要设置的颜色
     * @return ANSI转义序列字符串
     */
    std::string getColorCode(ConsoleColor color) const;

    /**
     * 获取重置颜色的ANSI转义序列
     * @return 重置颜色的ANSI转义序列
     */
    std::string getResetColorCode() const;

    std::ofstream logFile;                  ///< 日志文件流
    LogLevel fileMinimumLevel;              ///< 文件最小日志级别
    LogLevel consoleMinimumLevel;           ///< 控制台最小日志级别
    std::mutex logMutex;                    ///< 互斥锁，保证多线程下的日志安全
    static Logger* instance;                ///< 全局实例指针
    std::map<LogLevel, std::string> levelNames;    ///< 日志级别到字符串的映射
    std::map<LogLevel, ConsoleColor> levelColors;  ///< 日志级别到颜色的映射
    bool initialized;                       ///< 是否已初始化
    bool useConsoleColor;                   ///< 是否使用控制台彩色输出
};

#endif // LOGGER_H 