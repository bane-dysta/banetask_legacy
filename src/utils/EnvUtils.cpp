#include "utils/EnvUtils.h"
#include <cstdlib>
#include <unistd.h>
#include <linux/limits.h>
#include "utils/StringUtils.h"
#include "utils/PathUtils.h"

std::string EnvUtils::get(const std::string& name, const std::string& defaultValue) {
    const char* value = getenv(name.c_str());
    return value ? std::string(value) : defaultValue;
}

bool EnvUtils::set(const std::string& name, const std::string& value, bool overwrite) {
    return setenv(name.c_str(), value.c_str(), overwrite ? 1 : 0) == 0;
}

bool EnvUtils::exists(const std::string& name) {
    return getenv(name.c_str()) != nullptr;
}

std::map<std::string, std::string> EnvUtils::loadConfig(
    const std::map<std::string, std::string>& configMap,
    const std::string& envPrefix,
    const std::map<std::string, std::string>& defaultValues) {
    
    std::map<std::string, std::string> result = defaultValues;
    
    // 首先应用配置文件中的值（覆盖默认值）
    for (const auto& pair : configMap) {
        result[pair.first] = pair.second;
    }
    
    // 然后应用环境变量中的值（覆盖配置文件和默认值）
    for (auto& pair : result) {
        std::string envName = envPrefix + pair.first;
        if (exists(envName)) {
            pair.second = get(envName);
        }
    }
    
    return result;
}

std::map<std::string, std::string> EnvUtils::getWithPrefix(const std::string& prefix) {
    std::map<std::string, std::string> result;
    
    // 获取环境变量
    extern char** environ;  // 环境变量数组
    
    for (char** env = environ; *env != nullptr; env++) {
        std::string envString = *env;
        size_t pos = envString.find('=');
        
        if (pos != std::string::npos) {
            std::string name = envString.substr(0, pos);
            std::string value = envString.substr(pos + 1);
            
            // 检查前缀
            if (StringUtils::startsWith(name, prefix)) {
                // 移除前缀
                std::string key = name.substr(prefix.length());
                result[key] = value;
            }
        }
    }
    
    return result;
}

std::string EnvUtils::getExecutableDir() {
    char result[PATH_MAX];
    ssize_t count = readlink("/proc/self/exe", result, PATH_MAX);
    
    if (count != -1) {
        std::string path(result, count);
        return PathUtils::getDirname(path);
    }
    
    // 如果无法获取可执行文件路径，则返回当前工作目录
    return PathUtils::getCurrentDirectory();
}

std::string EnvUtils::getHomeDir() {
    // 获取HOME环境变量
    const char* homeEnv = getenv("HOME");
    if (homeEnv != nullptr) {
        return std::string(homeEnv);
    }
    
    // 如果HOME环境变量不存在，返回空字符串
    // 注：移除了getpwuid调用，避免静态链接警告
    return "";
}

std::string EnvUtils::getTempDir() {
    // 首先尝试获取TMPDIR环境变量
    const char* tmpdir = getenv("TMPDIR");
    if (tmpdir != nullptr) {
        return std::string(tmpdir);
    }
    
    // 如果TMPDIR环境变量不存在，则返回/tmp
    return "/tmp";
} 

std::string EnvUtils::expandVariables(const std::string& value) {
    std::string result = value;
    
    // 替换$HOME
    std::string homePattern = "$HOME";
    size_t homePos = result.find(homePattern);
    while (homePos != std::string::npos) {
        std::string homeDir = getHomeDir();
        result.replace(homePos, homePattern.length(), homeDir);
        homePos = result.find(homePattern, homePos + homeDir.length());
    }
    
    // 替换$USER
    std::string userPattern = "$USER";
    size_t userPos = result.find(userPattern);
    while (userPos != std::string::npos) {
        std::string userName = get("USER", "");
        if (!userName.empty()) {
            result.replace(userPos, userPattern.length(), userName);
            userPos = result.find(userPattern, userPos + userName.length());
        } else {
            break;
        }
    }
    
    // 替换$PWD
    std::string pwdPattern = "$PWD";
    size_t pwdPos = result.find(pwdPattern);
    while (pwdPos != std::string::npos) {
        std::string currentDir = PathUtils::getCurrentDirectory();
        result.replace(pwdPos, pwdPattern.length(), currentDir);
        pwdPos = result.find(pwdPattern, pwdPos + currentDir.length());
    }
    
    return result;
} 