#pragma once

#include <string>

namespace bane {

class PathUtils {
public:
    static std::string getBaseName(const std::string& path);
    static std::string getDirName(const std::string& path);
    static std::string getExtension(const std::string& path);
    static std::string getFileName(const std::string& path);

    static std::string joinPath(const std::string& base, const std::string& part);
    static std::string normalizePath(const std::string& path);
};

} // namespace bane
