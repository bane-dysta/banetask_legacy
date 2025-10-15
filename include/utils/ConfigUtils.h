#ifndef CONFIG_UTILS_H
#define CONFIG_UTILS_H

#include <string>
#include <map>
#include <vector>

/**
 * @struct DefaultConfig
 * @brief 默认配置值结构体
 * 
 * 集中管理所有配置项的默认值
 */
struct DefaultConfig {
    // 路径配置
    static const std::string SCRIPTS_PATH;
    static const std::string WFN_EXAMPLES_PATH;
    static const std::string EXTERNAL_SCRIPTS_PATH;
    static const std::string TASK_PATH;
    static const std::string LOG_PATH;
    static const std::string TEMPLATE_PATH;
    static const std::string OTHER_TEMPLATES_PATH;
    static const std::string ORCA_TEMPLATES_PATH;
    
    /**
     * 获取指定配置项的默认值
     * @param key 配置项名称
     * @return 默认值，如果未找到则返回空字符串
     */
    static std::string getDefaultValue(const std::string& key);
};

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
    
    /**
     * 获取配置值（优先级：环境变量 > 配置文件 > 默认值）
     * @param key 配置项名称
     * @param config 配置文件内容
     * @return 配置值
     */
    static std::string getConfigValue(const std::string& key, const std::map<std::string, std::string>& config);

private:
    /**
     * 解析配置文件内容
     * @param content 文件内容
     * @return 解析后的配置映射
     */
    static std::map<std::string, std::string> parseConfigContent(const std::string& content);
};

#endif // CONFIG_UTILS_H 