#include "Logger.h"
#include <chrono>
#include <iomanip>
#include <sstream>
#include <mutex>

// 初始化静态成员
Logger* Logger::instance = nullptr;
static std::mutex instanceMutex;

Logger& Logger::getInstance() {
    // 使用双重检查锁定模式确保线程安全
    if (instance == nullptr) {
        std::lock_guard<std::mutex> lock(instanceMutex);
        if (instance == nullptr) {
            instance = new Logger();
        }
    }
    return *instance;
}

void Logger::reset() {
    std::lock_guard<std::mutex> lock(instanceMutex);
    if (instance != nullptr) {
        // 确保关闭日志文件
        instance->close();
        
        // 删除实例并设置为nullptr
        delete instance;
        instance = nullptr;
    }
}

Logger::Logger() : fileMinimumLevel(LogLevel::INFO), consoleMinimumLevel(LogLevel::INFO), 
                 initialized(false), useConsoleColor(true) {
    // 初始化日志级别名称映射
    levelNames[LogLevel::DEBUG] = "DEBUG";
    levelNames[LogLevel::SKIP] = "SKIP";
    levelNames[LogLevel::INFO] = "INFO";
    levelNames[LogLevel::WARNING] = "WARNING";
    levelNames[LogLevel::ERROR] = "ERROR";
    
    // 初始化日志级别颜色映射
    levelColors[LogLevel::DEBUG] = ConsoleColor::CYAN;
    levelColors[LogLevel::SKIP] = ConsoleColor::MAGENTA;
    levelColors[LogLevel::INFO] = ConsoleColor::BLUE;
    levelColors[LogLevel::WARNING] = ConsoleColor::YELLOW;
    levelColors[LogLevel::ERROR] = ConsoleColor::RED;
}

Logger::~Logger() {
    close();
}

void Logger::init(const std::string& logFilePath, LogLevel fileMinLevel, 
                LogLevel consoleMinLevel, bool enableConsoleColor) {
    std::lock_guard<std::mutex> lock(logMutex);
    
    // 如果已经初始化，先关闭之前的文件
    if (initialized && logFile.is_open()) {
        logFile.close();
    }
    
    // 打开日志文件，追加模式
    logFile.open(logFilePath, std::ios::app);
    
    fileMinimumLevel = fileMinLevel;
    consoleMinimumLevel = consoleMinLevel;
    useConsoleColor = enableConsoleColor;
    initialized = logFile.is_open();
    
    if (initialized) {
        // 直接写入初始化消息，不调用log()方法
        logFile << getCurrentTimeString() << " - " 
                << "INFO" << " - " 
                << "Logger initialized" << std::endl;
        logFile.flush();
    }
    
    // 同样在控制台输出初始化信息
    if (LogLevel::INFO >= consoleMinimumLevel) {
        std::cout << (useConsoleColor ? getColorCode(ConsoleColor::BLUE) : "")
                  << "日志系统初始化完成，日志文件：" << logFilePath
                  << (useConsoleColor ? getResetColorCode() : "") 
                  << std::endl;
    }
}

void Logger::debug(const std::string& message) {
    log(LogLevel::DEBUG, message);
}

void Logger::skip(const std::string& message) {
    log(LogLevel::SKIP, message);
}

void Logger::info(const std::string& message) {
    log(LogLevel::INFO, message);
}

void Logger::warning(const std::string& message) {
    log(LogLevel::WARNING, message);
}

void Logger::error(const std::string& message) {
    log(LogLevel::ERROR, message);
}

void Logger::display(const std::string& message, ConsoleColor color) {
    // 只输出到控制台，不写入日志文件
    std::lock_guard<std::mutex> lock(logMutex);
    
    if (useConsoleColor && color != ConsoleColor::DEFAULT) {
        std::cout << getColorCode(color) << message << getResetColorCode() << std::endl;
    } else {
        std::cout << message << std::endl;
    }
}

void Logger::displayError(const std::string& message) {
    // 输出到stderr，同时写入日志文件
    log(LogLevel::ERROR, message, true, ConsoleColor::RED, true);
}

void Logger::log(LogLevel level, const std::string& message, 
               bool forceConsole, ConsoleColor consoleColor, bool useStderr) {
    std::lock_guard<std::mutex> lock(logMutex);
    
    // 获取当前时间字符串和日志级别字符串
    std::string timeStr = getCurrentTimeString();
    std::string levelStr = getLevelString(level);
    
    // 写入日志文件
    if (initialized && level >= fileMinimumLevel && logFile.is_open()) {
        // 格式：[时间] - [级别] - [消息]
        logFile << timeStr << " - " 
                << levelStr << " - " 
                << message << std::endl;
        logFile.flush();
    }
    
    // 输出到控制台
    if (forceConsole || level >= consoleMinimumLevel) {
        std::ostream& outStream = useStderr ? std::cerr : std::cout;
        
        if (useConsoleColor) {
            ConsoleColor color = (consoleColor != ConsoleColor::DEFAULT) ? 
                               consoleColor : levelColors[level];
            
            outStream << getColorCode(color)
                      << "[" << levelStr << "] " << message
                      << getResetColorCode() << std::endl;
        } else {
            outStream << "[" << levelStr << "] " << message << std::endl;
        }
    }
}

std::string Logger::getColorCode(ConsoleColor color) const {
    switch (color) {
        case ConsoleColor::RED:     return "\033[31m";
        case ConsoleColor::GREEN:   return "\033[32m";
        case ConsoleColor::YELLOW:  return "\033[33m";
        case ConsoleColor::BLUE:    return "\033[34m";
        case ConsoleColor::MAGENTA: return "\033[35m";
        case ConsoleColor::CYAN:    return "\033[36m";
        default:                   return "";
    }
}

std::string Logger::getResetColorCode() const {
    return "\033[0m";
}

std::string Logger::getLevelString(LogLevel level) const {
    auto it = levelNames.find(level);
    if (it != levelNames.end()) {
        return it->second;
    }
    return "UNKNOWN";
}

std::string Logger::getCurrentTimeString() const {
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    
    // 获取毫秒部分
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::stringstream ss;
    
    try {
        ss << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %H:%M:%S");
        ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    } catch (const std::exception& e) {
        return "ERROR-TIMESTAMP";
    }
    
    return ss.str();
}

void Logger::close() {
    std::lock_guard<std::mutex> lock(logMutex);
    
    if (initialized && logFile.is_open()) {
        // 直接写入关闭消息，不调用log()方法
        logFile << getCurrentTimeString() << " - " 
                << "INFO" << " - " 
                << "Logger closed" << std::endl;
        logFile.flush();
        
        logFile.close();
    }
    
    initialized = false;
} 