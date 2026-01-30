#include "utils/PathUtils.h"
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <cstring>
#include <cerrno>
#include <algorithm>
#include <sstream>
#include <iostream>
#include <cstdlib>
#include <fnmatch.h>
#include <fstream>

#ifdef _WIN32
    #include <direct.h>
    #include <windows.h>
    #define PATH_SEPARATOR '\\'
    #define mkdir(dir, mode) _mkdir(dir)
#else
    #define PATH_SEPARATOR '/'
#endif

std::string PathUtils::joinPath(const std::string& path1, const std::string& path2) {
    if (path1.empty()) {
        return path2;
    }
    
    if (path2.empty()) {
        return path1;
    }
    
    // 处理路径分隔符
    char lastChar = path1[path1.length() - 1];
    char firstChar = path2[0];
    
    if (lastChar == PATH_SEPARATOR && firstChar == PATH_SEPARATOR) {
        // 如果path1结尾和path2开头都有分隔符，去掉path2开头的分隔符
        return path1 + path2.substr(1);
    } else if (lastChar != PATH_SEPARATOR && firstChar != PATH_SEPARATOR) {
        // 如果两者都没有分隔符，添加一个
        return path1 + PATH_SEPARATOR + path2;
    } else {
        // 只有一方有分隔符，直接连接
        return path1 + path2;
    }
}

std::string PathUtils::getBasename(const std::string& path) {
    if (path.empty()) {
        return "";
    }
    
    // 找到最后一个路径分隔符
    size_t pos = path.find_last_of("/\\");
    
    // 如果没有找到分隔符或路径以分隔符结尾，返回整个路径或空字符串
    if (pos == std::string::npos) {
        return path;
    } else if (pos == path.length() - 1) {
        // 路径以分隔符结尾，递归处理去掉结尾分隔符的路径
        return getBasename(path.substr(0, pos));
    } else {
        // 返回最后一个分隔符后的部分
        return path.substr(pos + 1);
    }
}

std::string PathUtils::getDirname(const std::string& path) {
    if (path.empty()) {
        return "";
    }
    
    // 找到最后一个路径分隔符
    size_t pos = path.find_last_of("/\\");
    
    // 如果没有找到分隔符，返回当前目录（.）
    if (pos == std::string::npos) {
        return ".";
    } else if (pos == 0) {
        // 如果分隔符在首位（如 /file），返回根目录（/）
        return "/";
    } else if (pos == path.length() - 1) {
        // 路径以分隔符结尾，递归处理去掉结尾分隔符的路径
        return getDirname(path.substr(0, pos));
    } else {
        // 返回最后一个分隔符前的部分
        return path.substr(0, pos);
    }
}

std::string PathUtils::getExtension(const std::string& path) {
    std::string basename = getBasename(path);
    
    // 找到最后一个点号
    size_t pos = basename.find_last_of('.');
    
    // 如果没有找到点号或点号在首位，返回空字符串
    if (pos == std::string::npos || pos == 0) {
        return "";
    } else {
        // 返回最后一个点号及之后的部分
        return basename.substr(pos);
    }
}

bool PathUtils::fileExists(const std::string& path) {
    struct stat buffer;
    if (stat(path.c_str(), &buffer) != 0) {
        return false;
    }
    
    // 检查是否为常规文件
    return S_ISREG(buffer.st_mode);
}

bool PathUtils::directoryExists(const std::string& path) {
    struct stat buffer;
    if (stat(path.c_str(), &buffer) != 0) {
        return false;
    }
    
    // 检查是否为目录
    return S_ISDIR(buffer.st_mode);
}

bool PathUtils::createDirectory(const std::string& path, bool createParents) {
    if (directoryExists(path)) {
        return true;
    }
    
    if (createParents) {
        // 递归创建父目录
        std::string parent = getDirname(path);
        if (parent != "." && parent != "/" && !directoryExists(parent)) {
            if (!createDirectory(parent, true)) {
                return false;
            }
        }
    }
    
    // 创建目录
#ifdef _WIN32
    int result = mkdir(path.c_str());
#else
    int result = mkdir(path.c_str(), 0755);  // 设置默认权限
#endif
    return result == 0;
}

std::vector<std::string> PathUtils::listFiles(const std::string& directory, const std::string& pattern) {
    std::vector<std::string> result;
    
    if (!directoryExists(directory)) {
        return result;
    }
    
    DIR* dir = opendir(directory.c_str());
    if (!dir) {
        return result;
    }
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        // 排除 . 和 ..
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        // 如果有模式匹配，检查是否匹配
        if (pattern != "*") {
            if (fnmatch(pattern.c_str(), entry->d_name, FNM_PATHNAME) != 0) {
                continue;
            }
        }
        
        result.push_back(entry->d_name);
    }
    
    closedir(dir);
    
    // 对结果进行排序
    std::sort(result.begin(), result.end());
    
    return result;
}

std::string PathUtils::getAbsolutePath(const std::string& path) {
    if (path.empty()) {
        return getCurrentDirectory();
    }
    
    if (isAbsolutePath(path)) {
        return normalizePath(path);
    } else {
        // 获取当前工作目录并连接相对路径
        return normalizePath(joinPath(getCurrentDirectory(), path));
    }
}

std::string PathUtils::normalizePath(const std::string& path) {
    if (path.empty()) {
        return path;
    }
    
    // 分割路径
    std::vector<std::string> components;
    std::string currentComponent;
    
    bool isAbsolute = isAbsolutePath(path);
    
    for (size_t i = 0; i < path.length(); ++i) {
        char c = path[i];
        
        if (c == '/' || c == '\\') {
            // 处理连续的分隔符
            if (!currentComponent.empty()) {
                if (currentComponent == ".") {
                    // 忽略当前目录标记
                } else if (currentComponent == "..") {
                    // 处理父目录标记
                    if (!components.empty() && components.back() != "..") {
                        components.pop_back();
                    } else if (!isAbsolute) {
                        // 相对路径中的父目录标记，保留
                        components.push_back("..");
                    }
                } else {
                    // 普通目录名
                    components.push_back(currentComponent);
                }
                currentComponent.clear();
            }
        } else {
            currentComponent += c;
        }
    }
    
    // 处理最后一个组件
    if (!currentComponent.empty()) {
        if (currentComponent == ".") {
            // 忽略
        } else if (currentComponent == "..") {
            // 处理父目录标记
            if (!components.empty() && components.back() != "..") {
                components.pop_back();
            } else if (!isAbsolute) {
                components.push_back("..");
            }
        } else {
            components.push_back(currentComponent);
        }
    }
    
    // 重建路径
    std::stringstream resultPath;
    
    // 处理绝对路径的根
#ifdef _WIN32
    if (isAbsolute && path.length() >= 2 && path[1] == ':') {
        // Windows盘符
        resultPath << path.substr(0, 2);
        if (path.length() >= 3 && (path[2] == '/' || path[2] == '\\')) {
            resultPath << '\\';
        }
    } else if (isAbsolute) {
        resultPath << '\\';
    }
#else
    if (isAbsolute) {
        resultPath << '/';
    }
#endif
    
    // 添加路径组件
    for (size_t i = 0; i < components.size(); ++i) {
        if (i > 0) {
            resultPath << PATH_SEPARATOR;
        }
        resultPath << components[i];
    }
    
    return resultPath.str();
}

std::string PathUtils::getCurrentDirectory() {
    char buffer[FILENAME_MAX];
    
#ifdef _WIN32
    if (_getcwd(buffer, FILENAME_MAX) == nullptr) {
        return "";
    }
#else
    if (getcwd(buffer, FILENAME_MAX) == nullptr) {
        return "";
    }
#endif
    
    return std::string(buffer);
}

bool PathUtils::isAbsolutePath(const std::string& path) {
    if (path.empty()) {
        return false;
    }
    
#ifdef _WIN32
    // Windows绝对路径: C:\ 或 \\server\share
    if (path.length() >= 2 && path[1] == ':') {
        return true;
    }
    if (path.length() >= 2 && path[0] == '\\' && path[1] == '\\') {
        return true;
    }
    return false;
#else
    // Unix绝对路径: /path
    return path[0] == '/';
#endif
}

bool PathUtils::findFiles(const std::string& directory, 
                        const std::string& extension, 
                        std::vector<std::string>& results, 
                        bool recursive) {
    if (!directoryExists(directory)) {
        return false;
    }
    
    DIR* dir = opendir(directory.c_str());
    if (!dir) {
        return false;
    }
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        // 排除 . 和 ..
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        std::string fullPath = joinPath(directory, entry->d_name);
        
        if (directoryExists(fullPath)) {
            if (recursive) {
                // 递归搜索子目录
                findFiles(fullPath, extension, results, recursive);
            }
        } else {
            // 检查文件扩展名
            std::string entryExt = getExtension(entry->d_name);
            if (extension.empty() || entryExt == extension) {
                results.push_back(fullPath);
            }
        }
    }
    
    closedir(dir);
    return true;
}

bool PathUtils::readFileToString(const std::string& filePath, std::string& content) {
    std::ifstream file(filePath, std::ios::in | std::ios::binary);
    if (!file) {
        return false;
    }
    
    // 获取文件大小
    file.seekg(0, std::ios::end);
    size_t size = file.tellg();
    file.seekg(0, std::ios::beg);
    
    // 预分配内存
    content.resize(size);
    
    // 读取文件内容
    file.read(&content[0], size);
    
    return !file.fail();
}

bool PathUtils::writeStringToFile(const std::string& filePath, const std::string& content) {
    std::ofstream file(filePath, std::ios::out | std::ios::binary);
    if (!file) {
        return false;
    }
    
    file.write(content.c_str(), content.size());
    
    return !file.fail();
}


bool PathUtils::readLastLines(const std::string& filePath, size_t maxLines, std::vector<std::string>& lines) {
    lines.clear();
    if (maxLines == 0) {
        return true;
    }
    if (!fileExists(filePath)) {
        return false;
    }

    std::ifstream file(filePath, std::ios::in | std::ios::binary);
    if (!file) {
        return false;
    }

    file.seekg(0, std::ios::end);
    std::streamoff pos = file.tellg();
    if (pos <= 0) {
        return false;
    }

    constexpr std::streamoff kBlockSize = 4096;

    std::string current;
    current.reserve(256);

    while (pos > 0 && lines.size() < maxLines) {
        std::streamoff readSize = std::min(kBlockSize, pos);
        pos -= readSize;
        file.seekg(pos);

        std::string block(static_cast<size_t>(readSize), '\0');
        file.read(block.data(), readSize);
        if (!file) {
            break;
        }

        for (std::streamoff i = readSize; i-- > 0;) {
            char c = block[static_cast<size_t>(i)];
            if (c == '\n') {
                std::reverse(current.begin(), current.end());
                if (!current.empty() && current.back() == '\r') current.pop_back();
                lines.push_back(current);
                current.clear();
                if (lines.size() >= maxLines) break;
            } else {
                current.push_back(c);
            }
        }
    }

    if (lines.size() < maxLines && !current.empty()) {
        std::reverse(current.begin(), current.end());
        if (!current.empty() && current.back() == '\r') current.pop_back();
        lines.push_back(current);
    }

    std::reverse(lines.begin(), lines.end());
    return !lines.empty();
}

bool PathUtils::readLastLine(const std::string& filePath, std::string& lastLine) {
    if (!fileExists(filePath)) {
        return false;
    }
    
    std::ifstream file(filePath);
    if (!file) {
        return false;
    }
    
    lastLine.clear();
    std::string line;
    
    while (std::getline(file, line)) {
        if (!line.empty()) {
            lastLine = line;
        }
    }
    
    return true;
}

bool PathUtils::moveFile(const std::string& sourcePath, const std::string& destPath) {
    if (!fileExists(sourcePath)) {
        return false;
    }
    
    // 确保目标目录存在
    std::string destDir = getDirname(destPath);
    if (!directoryExists(destDir)) {
        if (!createDirectory(destDir, true)) {
            return false;
        }
    }
    
    // 尝试使用rename函数移动文件
    if (rename(sourcePath.c_str(), destPath.c_str()) == 0) {
        return true;
    }
    
    // 如果rename失败（可能是跨设备移动），尝试复制后删除
    std::string content;
    if (!readFileToString(sourcePath, content)) {
        return false;
    }
    
    if (!writeStringToFile(destPath, content)) {
        return false;
    }
    
    // 删除源文件
    if (remove(sourcePath.c_str()) != 0) {
        // 如果删除失败，也认为移动成功，但是打印警告
        std::cerr << "警告: 无法删除源文件: " << sourcePath << std::endl;
    }
    
    return true;
} 