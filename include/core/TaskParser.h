#ifndef TASK_PARSER_H
#define TASK_PARSER_H

#include <string>
#include <vector>
#include <map>
#include <memory>
#include "core/TaskInfo.h"
#include "core/GeometryProcessor.h"

/**
 * @class TaskFileData
 * @brief 存储整个任务文件的数据
 * 
 * 包括元数据、定义的变量和任务列表以及相关的几何数据
 */
class TaskFileData {
public:
    // 文件头部元数据
    std::map<std::string, std::string> metadata;
    
    // 全局变量定义
    std::map<std::string, std::string> defines;
    
    // 任务列表
    std::vector<TaskInfo> tasks;
    
    // 文件路径
    std::string filePath;
    
    // 原始文件名（不含路径和扩展名）
    std::string originName;
    
    // 存储解析后的几何数据（键为任务名）
    std::map<std::string, GeometryData> geometryCache;
    
    /**
     * 根据名称查找任务
     * @param name 任务名称
     * @return 任务指针，如果找不到则返回nullptr
     */
    TaskInfo* getTaskByName(const std::string& name);
    
    /**
     * 检查任务是否有效（是否有必要的字段）
     * @param task 要检查的任务
     * @return 如果任务有效则返回true
     */
    bool isValidTask(const TaskInfo& task) const;
    
    /**
     * 获取指定任务的几何数据
     * 如果数据已缓存，则直接返回；否则，尝试从源文件解析
     * @param taskName 任务名称
     * @param baseDir 任务文件所在目录，用于解析相对路径
     * @return 包含几何数据的GeometryData结构体，如果失败则valid为false
     */
    GeometryData getGeometryDataForTask(const std::string& taskName, const std::string& baseDir);
};

/**
 * @class TaskParser
 * @brief 任务文件解析器
 * 
 * 负责解析.bt格式的任务文件，提取元数据、变量定义和任务块
 */
class TaskParser {
public:
    /**
     * 默认构造函数
     */
    TaskParser();
    
    /**
     * 析构函数
     */
    ~TaskParser();
    
    /**
     * 解析任务文件
     * @param filePath 文件路径
     * @return 解析后的TaskFileData
     * @throw std::runtime_error 如果解析失败
     */
    TaskFileData parseFile(const std::string& filePath);
    
    /**
     * 解析任务文件内容字符串
     * @param content 文件内容
     * @param filePath 可选的文件路径（用于错误报告）
     * @return 解析后的TaskFileData
     * @throw std::runtime_error 如果解析失败
     */
    TaskFileData parseContent(const std::string& content, const std::string& filePath = "");
    
private:
    TaskFileData parseContentInternal(
        const std::string& content,
        const std::string& filePath,
        const std::map<std::string, std::string>& inheritedDefines);

    /**
     * 解析YAML格式的头部
     * @param lines 文件行
     * @param startLine 开始行索引
     * @param endLine 结束行索引（输出参数）
     * @param filePath 当前文件路径（用于解析相对路径的#INCLUDE）
     * @param includedDefines 从包含文件中收集的defines（输出参数）
     * @return 解析后的元数据
     */
    std::map<std::string, std::string> parseHeader(
        const std::vector<std::string>& lines, 
        size_t startLine, 
        size_t& endLine,
        const std::string& filePath = "",
        std::map<std::string, std::string>* includedDefines = nullptr);
    
    /**
     * 解析被包含的YAML文件
     * @param includePath 被包含文件的路径
     * @param baseDir 基础目录（用于解析相对路径）
     * @return pair，第一个是metadata，第二个是defines
     */
    std::pair<std::map<std::string, std::string>, std::map<std::string, std::string>> parseIncludedYamlFile(
        const std::string& includePath,
        const std::string& baseDir);
    
    /**
     * 解析define部分
     * @param lines 文件行
     * @param startLine 开始行索引
     * @param endLine 结束行索引（输出参数）
     * @return 解析后的变量定义
     */
    std::map<std::string, std::string> parseDefines(
        const std::vector<std::string>& lines, 
        size_t startLine, 
        size_t& endLine);
    
    /**
     * 解析任务块
     * @param lines 文件行
     * @param startLine 开始行索引
     * @param endLine 结束行索引（输出参数）
     * @param defines 全局变量定义（用于变量替换）
     * @return 解析后的任务
     */
    TaskInfo parseTaskBlock(
        const std::vector<std::string>& lines, 
        size_t startLine, 
        size_t& endLine,
        const std::map<std::string, std::string>& defines);
    
    /**
     * 处理行，去除注释和多余空格
     * @param line 输入行
     * @return 处理后的行
     */
    std::string processLine(const std::string& line);
    
    /**
     * 将文本行处理成YAML条目
     * @param line 输入行
     * @return 包含键值的pair，如果不是有效的YAML行则键为空
     */
    std::pair<std::string, std::string> parseYamlLine(const std::string& line);
    
    /**
     * 解析mod格式的行，返回键值对
     * @param line 输入行
     * @return 包含键值的pair，如果不是有效的mod行则键为空
     */
    std::pair<std::string, std::string> parseModLine(const std::string& line);
    
    /**
     * 解析YAML列表项
     * @param line 输入行
     * @return 如果是列表项则返回值（不含-前缀），否则返回空字符串
     */
    std::string parseYamlListItem(const std::string& line);
    
    /**
     * 检查是否为任务块开始
     * @param line 输入行
     * @return 如果是任务块开始则返回任务名，否则返回空字符串
     */
    std::string isTaskBlockStart(const std::string& line);
    
    /**
     * 检查是否为任务指令
     * @param line 输入行
     * @return 如果是任务指令则返回指令名（不含%前缀），否则返回空字符串
     */
    std::string isTaskDirective(const std::string& line);

    /**
     * 检查是否为 &INCLUDE 指令
     */
    bool isAmpIncludeDirective(const std::string& line, std::string& includePath);

    /**
     * 解析出 &INCLUDE 指向的文件的绝对路径
     */
    std::string resolveIncludePath(const std::string& includePath, const std::string& currentFilePath);

    /**
     * 将被包含文件中的任务附加到当前 TaskFileData
     */
    void appendIncludedTasks(const std::string& includePath,
                             const std::string& currentFilePath,
                             TaskFileData& data);

    /**
     * 处理 %source 指令
     */
    void handleSourceDirective(const std::string& directiveContent, TaskInfo& task);

    /**
     * 处理 %extrakeywords 指令（可能跨多行）
     */
    void handleExtraKeywordsDirective(const std::vector<std::string>& lines,
                                      size_t& endLine,
                                      const std::string& directiveContent,
                                      TaskInfo& task);

    /**
     * 处理 %preprocess 指令块
     */
    void handlePreprocessDirective(const std::vector<std::string>& lines,
                                   size_t& endLine,
                                   TaskInfo& task);

    /**
     * 处理 %process 指令块
     */
    void handleProcessDirective(const std::vector<std::string>& lines,
                                size_t& endLine,
                                TaskInfo& task);

    /**
     * 处理 %mod 指令块
     */
    void handleModDirective(const std::vector<std::string>& lines,
                            size_t& endLine,
                            TaskInfo& task);

    /**
     * 处理 %archive 指令块
     */
    void handleArchiveDirective(const std::vector<std::string>& lines,
                                size_t& endLine,
                                TaskInfo& task);

    /**
     * 处理 %control 指令块
     */
    void handleControlDirective(const std::vector<std::string>& lines,
                                size_t& endLine,
                                TaskInfo& task);

    /**
     * 对解析完成的任务做统一的二次处理：
     * - 替换 source 中的变量
     * - 处理 keywords 外层引号
     */
    void finalizeParsedTask(TaskInfo& task,
                            const std::map<std::string, std::string>& defines);
};

#endif // TASK_PARSER_H 