#pragma once

#include <string>
#include <vector>

namespace bane {

class FileFinder {
public:
    static std::vector<std::string> findLogFilesInCurrentDir();

    static std::vector<std::string> findFilesByExtension(
        const std::string& extension,
        const std::string& directory);

    static std::vector<std::string> findFilesInDirectory(const std::string& directory);

    static bool fileExists(const std::string& filepath);
    static bool isDirectory(const std::string& path);

    // Utility: when CLI option suggests auto-detecting a log file.
    static std::string findLogFileOrError(bool firstArgIsOption, bool skipIfCondition);

    static bool validateFileExists(const std::string& filepath);
    static bool validateGaussianFile(const std::string& filepath);
};

} // namespace bane
