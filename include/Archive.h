#ifndef ARCHIVE_H
#define ARCHIVE_H

#include <string>
#include <vector>
#include <map>
#include "core/TaskInfo.h"
#include "core/TaskParser.h"

/**
 * @struct ArchiveData
 * @brief 存储归档的相关信息
 */
struct ArchiveData {
    // 来自BT文件头部的YAML变量值
    std::map<std::string, std::string> headerVariables;
    
    // 来自TaskInfo的归档属性
    std::vector<std::string> archiveProperties;
    
    // 结构ID
    std::string strucId;
    
    // 任务名称
    std::string taskName;
    
    // 任务路径
    std::string taskPath;
    
    // 原始日志文件路径
    std::string logFilePath;
    
    // 计算关键词
    std::string keywords;
    
    // 额外关键词
    std::string extraKeywords;
};

/**
 * @class Archive
 * @brief 处理任务归档信息生成功能
 * 
 * 此类用于收集和整理任务的归档信息，
 * 并生成JSON格式的归档数据文件，以供后续处理
 */
class Archive {
public:
    /**
     * 构造函数
     * @param taskInfo 任务信息
     * @param taskFileData 任务文件数据
     */
    Archive(const TaskInfo& taskInfo, const TaskFileData& taskFileData);
    
    /**
     * 析构函数
     */
    ~Archive();
    
    /**
     * 收集归档信息
     * @param outputDir 任务输出目录
     * @param originalFileName 原始文件名
     * @return 成功返回true，失败返回false
     */
    bool collectArchiveInfo(const std::string& outputDir, const std::string& originalFileName);
    
    /**
     * 生成JSON归档文件
     * @param outputDir 输出目录
     * @return 归档文件路径，失败返回空字符串
     */
    std::string generateJsonFile(const std::string& outputDir);
    
    /**
     * 此方法已弃用，仅保留接口兼容性
     * 实际的归档处理应在量子化学计算完成后由外部程序执行
     * @param jsonFilePath JSON文件路径
     * @return 总是返回true
     * @deprecated 此方法在当前实现中不执行实际操作
     */
    bool processBaneJS(const std::string& jsonFilePath);
    
    /**
     * 执行归档信息收集和JSON文件生成过程
     * @param outputDir 任务输出目录
     * @param originalFileName 原始文件名
     * @return 成功返回true，失败返回false
     */
    bool execute(const std::string& outputDir, const std::string& originalFileName);
    
private:
    /**
     * 从任务文件头部提取YAML变量
     * @param fileContent 文件内容
     * @return YAML变量映射表
     */
    std::map<std::string, std::string> extractHeaderVariables(const std::string& fileContent);
    
    /**
     * 将归档数据序列化为JSON字符串
     * @return JSON字符串
     */
    std::string serializeToJson();
    
    /**
     * 根据关键词自动添加归档属性
     * 检测关键词中的freq、td等并自动添加相应的归档属性
     * 对高斯任务默认添加logfile和fchkfile归档属性
     */
    void parseKeywordsForArchiveProperties();
    
    // 归档数据
    ArchiveData archiveData;
    
    // 任务信息
    const TaskInfo& taskInfo;
    
    // 任务文件数据
    const TaskFileData& taskFileData;
};

#endif // ARCHIVE_H 