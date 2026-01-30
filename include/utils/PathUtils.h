#ifndef PATH_UTILS_H
#define PATH_UTILS_H

#include <string>
#include <vector>
#include <cstddef>

/**
 * @class PathUtils
 * @brief 提供文件路径操作的工具类
 * 
 * 此类提供了一系列静态方法，用于处理文件路径相关的操作。
 * 不使用std::filesystem库，以确保跨平台兼容性。
 */
class PathUtils {
public:
    /**
     * 连接两个路径
     * @param path1 第一部分路径
     * @param path2 第二部分路径
     * @return 连接后的路径
     */
    static std::string joinPath(const std::string& path1, const std::string& path2);
    
    /**
     * 获取路径中的文件名部分（不含路径）
     * @param path 输入路径
     * @return 文件名部分
     */
    static std::string getBasename(const std::string& path);
    
    /**
     * 获取路径中的目录部分
     * @param path 输入路径
     * @return 目录部分
     */
    static std::string getDirname(const std::string& path);
    
    /**
     * 获取文件的扩展名
     * @param path 输入路径
     * @return 扩展名（含点号）
     */
    static std::string getExtension(const std::string& path);
    
    /**
     * 检查文件是否存在
     * @param path 文件路径
     * @return 文件存在则返回true
     */
    static bool fileExists(const std::string& path);
    
    /**
     * 检查目录是否存在
     * @param path 目录路径
     * @return 目录存在则返回true
     */
    static bool directoryExists(const std::string& path);
    
    /**
     * 创建目录（如果目录不存在）
     * @param path 目录路径
     * @param createParents 是否创建父目录（类似mkdir -p）
     * @return 创建成功则返回true
     */
    static bool createDirectory(const std::string& path, bool createParents = false);
    
    /**
     * 列出目录中的文件和子目录
     * @param directory 目录路径
     * @param pattern 文件名模式（支持*作为通配符）
     * @return 匹配的文件和目录列表
     */
    static std::vector<std::string> listFiles(const std::string& directory, const std::string& pattern = "*");
    
    /**
     * 获取路径的绝对路径表示
     * @param path 输入路径
     * @return 绝对路径
     */
    static std::string getAbsolutePath(const std::string& path);
    
    /**
     * 规范化路径（移除./和../）
     * @param path 输入路径
     * @return 规范化后的路径
     */
    static std::string normalizePath(const std::string& path);
    
    /**
     * 获取当前工作目录
     * @return 当前工作目录的路径
     */
    static std::string getCurrentDirectory();
    
    /**
     * 判断路径是否为绝对路径
     * @param path 要检查的路径
     * @return 如果是绝对路径则返回true
     */
    static bool isAbsolutePath(const std::string& path);
    
    /**
     * 递归查找匹配指定扩展名的文件
     * @param directory 起始目录
     * @param extension 文件扩展名（包含点号，如".txt"）
     * @param results 结果向量，存储找到的文件的完整路径
     * @param recursive 是否递归搜索子目录
     * @return 是否成功执行搜索
     */
    static bool findFiles(const std::string& directory, 
                        const std::string& extension, 
                        std::vector<std::string>& results, 
                        bool recursive = false);
    
    /**
     * 将文件内容读入字符串
     * @param filePath 文件路径
     * @param content 输出参数，存储文件内容
     * @return 是否成功读取
     */
    static bool readFileToString(const std::string& filePath, std::string& content);
    
    /**
     * 将字符串写入文件
     * @param filePath 文件路径
     * @param content 要写入的内容
     * @return 是否成功写入
     */
    static bool writeStringToFile(const std::string& filePath, const std::string& content);
    
    /**
     * 读取文件的最后一行
     * @param filePath 文件路径
     * @param lastLine 输出参数，存储最后一行内容
     * @return 是否成功读取
     */
    static bool readLastLine(const std::string& filePath, std::string& lastLine);

    /**
     * 读取文件最后若干行（高效尾部读取）
     * @param filePath 文件路径
     * @param maxLines 最多读取的行数
     * @param lines 输出的行（按文件自然顺序）
     * @return 是否成功读取
     */
    static bool readLastLines(const std::string& filePath, size_t maxLines, std::vector<std::string>& lines);
    
    /**
     * 移动文件
     * @param sourcePath 源文件路径
     * @param destPath 目标文件路径
     * @return 是否成功移动
     */
    static bool moveFile(const std::string& sourcePath, const std::string& destPath);
};

#endif // PATH_UTILS_H 