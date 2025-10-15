#include "utils/ConfigUtils.h"
#include "utils/StringUtils.h"
#include "utils/PathUtils.h"
#include "utils/EnvUtils.h"
#include <unistd.h>
#include <linux/limits.h>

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