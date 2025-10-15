#include "utils/ConfigUtils.h"
#include "utils/StringUtils.h"
#include "utils/PathUtils.h"
#include "utils/EnvUtils.h"
#include <unistd.h>
#include <linux/limits.h>

// 默认配置值定义
const std::string DefaultConfig::SCRIPTS_PATH = "~/.banetask/scripts";
const std::string DefaultConfig::WFN_EXAMPLES_PATH = "~/.banetask/wfn_examples";
const std::string DefaultConfig::EXTERNAL_SCRIPTS_PATH = "~/.banetask/external";
const std::string DefaultConfig::TASK_PATH = ".";
const std::string DefaultConfig::LOG_PATH = ".";  // 默认使用TASK_PATH
const std::string DefaultConfig::TEMPLATE_PATH = "~/.banetask/bt_templates";
const std::string DefaultConfig::OTHER_TEMPLATES_PATH = "~/.banetask/other_templates";
const std::string DefaultConfig::ORCA_TEMPLATES_PATH = "~/.banetask/orca_templates";

std::string DefaultConfig::getDefaultValue(const std::string& key) {
    if (key == "BANETASK_SCRIPTS_PATH") return SCRIPTS_PATH;
    if (key == "BANETASK_WFN_EXAMPLES_PATH") return WFN_EXAMPLES_PATH;
    if (key == "BANETASK_EXTERNAL_SCRIPTS_PATH") return EXTERNAL_SCRIPTS_PATH;
    if (key == "BANETASK_TASK_PATH") return TASK_PATH;
    if (key == "BANETASK_LOG_PATH") return LOG_PATH;
    if (key == "BANETASK_TEMPLATE_PATH") return TEMPLATE_PATH;
    if (key == "BANETASK_OTHER_TEMPLATES_PATH") return OTHER_TEMPLATES_PATH;
    if (key == "BANETASK_ORCA_TEMPLATES_PATH") return ORCA_TEMPLATES_PATH;
    return "";
}

std::map<std::string, std::string> ConfigUtils::readConfigFile(const std::string& configName) {
    std::map<std::string, std::string> config;
    std::string content;
    std::vector<std::string> searchPaths = getConfigSearchPaths(configName);
    
    // 在每个路径中查找配置文件
    for (const auto& path : searchPaths) {
        std::string configPath = PathUtils::joinPath(path, configName);
        
        if (PathUtils::fileExists(configPath) && PathUtils::readFileToString(configPath, content)) {
            return parseConfigContent(content);
        }
    }
    
    return config;
}

std::string ConfigUtils::getConfigValue(const std::string& key, const std::map<std::string, std::string>& config) {
    // 优先级：环境变量 > 配置文件 > 默认值
    std::string envValue = EnvUtils::get(key, "");
    if (!envValue.empty()) {
        return envValue;
    }
    
    if (config.count(key)) {
        return EnvUtils::expandVariables(config.at(key));
    }
    
    return DefaultConfig::getDefaultValue(key);
}

std::vector<std::string> ConfigUtils::getConfigSearchPaths(const std::string& configName) {
    std::vector<std::string> searchPaths;
    
    // 1. 当前目录
    searchPaths.push_back(".");
    
    // 2. 可执行文件所在目录
    char result[PATH_MAX];
    ssize_t count = readlink("/proc/self/exe", result, PATH_MAX);
    if (count != -1) {
        std::string exePath(result, count);
        searchPaths.push_back(PathUtils::getDirname(exePath));
    }
    
    // 3. 用户家目录的.banetask目录
    std::string homeDir = EnvUtils::getHomeDir();
    if (!homeDir.empty()) {
        std::string userConfigDir = PathUtils::joinPath(homeDir, ".banetask");
        searchPaths.push_back(userConfigDir);
    }
    
    // 4. 系统配置目录
    searchPaths.push_back("/etc/banetask");
    
    return searchPaths;
}

std::string ConfigUtils::getConfigFilePath(const std::string& configName) {
    std::vector<std::string> searchPaths = getConfigSearchPaths(configName);
    
    // 在每个路径中查找配置文件
    for (const auto& path : searchPaths) {
        std::string configPath = PathUtils::joinPath(path, configName);
        
        if (PathUtils::fileExists(configPath)) {
            return configPath;
        }
    }
    
    return "";  // 未找到配置文件
}

std::map<std::string, std::string> ConfigUtils::parseConfigContent(const std::string& content) {
    std::map<std::string, std::string> config;
    std::vector<std::string> lines = StringUtils::split(content, '\n');
    
    for (const auto& line : lines) {
        // 跳过空行和注释
        if (line.empty() || line[0] == '#') {
            continue;
        }
        
        // 解析KEY=VALUE格式
        size_t pos = line.find('=');
        if (pos != std::string::npos) {
            std::string key = StringUtils::strip(line.substr(0, pos));
            std::string value = StringUtils::strip(line.substr(pos + 1));
            // 展开环境变量（如$HOME）
            config[key] = EnvUtils::expandVariables(value);
        }
    }
    
    return config;
}
