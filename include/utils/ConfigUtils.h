#ifndef CONFIG_UTILS_H
#define CONFIG_UTILS_H

#include <string>
#include <map>
#include <vector>

/**
 * @class ConfigUtils
 * @brief 提供配置文件处理相关的工具函数
 * 
 * 此类提供了配置文件读取、路径搜索等功能
 */
class ConfigUtils {
public:
    /**
     * 读取配置文件
     * @param configName 配置文件名（如 "banetask.conf"）
     * @return 配置键值对映射
     */
    static std::map<std::string, std::string> readConfigFile(const std::string& configName);
    
    /**
     * 获取配置文件搜索路径列表
     * @param configName 配置文件名
     * @return 搜索路径列表
     */
    static std::vector<std::string> getConfigSearchPaths(const std::string& configName);
    
    /**
     * 获取实际使用的配置文件路径
     * @param configName 配置文件名（如 "banetask.conf"）
     * @return 实际使用的配置文件路径，如果未找到则返回空字符串
     */
    static std::string getConfigFilePath(const std::string& configName);

private:
    /**
     * 解析配置文件内容
     * @param content 文件内容
     * @return 解析后的配置映射
     */
    static std::map<std::string, std::string> parseConfigContent(const std::string& content);
};

#endif // CONFIG_UTILS_H 