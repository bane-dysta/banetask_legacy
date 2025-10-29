#ifndef WORKFLOW_PROCESSER_H
#define WORKFLOW_PROCESSER_H

#include <string>
#include <vector>
#include <map>
#include "core/TaskInfo.h"

/**
 * @class WorkflowProcesser
 * @brief 用于生成 workflow 脚本的类
 * 
 * 根据 %program 指定的程序类型或 other 模式中的 prog 变量，
 * 生成对应的 workflow 脚本（后缀 .bwrk）
 */
class WorkflowProcesser {
public:
    /**
     * 默认构造函数
     */
    WorkflowProcesser();
    
    /**
     * 析构函数
     */
    ~WorkflowProcesser();
    
    /**
     * 为指定任务生成 workflow 脚本
     * @param task 任务信息
     * @param taskDir 任务目录
     * @param defines 定义的变量映射
     * @param config 配置文件映射
     * @return 如果成功则返回true
     */
    static bool generateWorkflow(
        const TaskInfo& task,
        const std::string& taskDir,
        const std::map<std::string, std::string>& defines,
        const std::map<std::string, std::string>& config
    );

    /**
     * 解析环境配置文件
     * @param confPath 配置文件路径
     * @return 配置键值对映射
     */
    static std::map<std::string, std::string> parseConfFile(const std::string& confPath);

private:
    /**
     * 获取程序对应的环境配置文件路径
     * @param programType 程序类型 (gaussian, orca, other)
     * @param taskDir 任务目录
     * @param config 配置文件映射
     * @param otherProgram 如果是 other 模式，存储程序名
     * @return 配置文件路径，如果找不到则返回空字符串
     */
    static std::string getConfFilePath(
        const std::string& programType,
        const std::string& taskDir,
        const std::map<std::string, std::string>& config,
        std::string& otherProgram
    );
    
    /**
     * 获取当前目录下指定后缀的所有文件
     * @param taskDir 任务目录
     * @param suffix 文件后缀
     * @return 文件列表
     */
    static std::vector<std::string> getInputFiles(const std::string& taskDir, const std::string& suffix);
    
    /**
     * 生成 workflow 脚本内容
     * @param task 任务信息
     * @param taskDir 任务目录
     * @param inputFiles 输入文件列表
     * @param confConfig 环境配置键值对
     * @param programType 程序类型
     * @param otherProgram 如果是 other 模式，程序名
     * @param otherTaskParams other_task 文件中的参数
     * @return 生成的 workflow 脚本内容
     */
    static std::string generateWorkflowContent(
        const TaskInfo& task,
        const std::string& taskDir,
        const std::vector<std::string>& inputFiles,
        const std::map<std::string, std::string>& confConfig,
        const std::string& programType,
        const std::string& otherProgram,
        const std::map<std::string, std::string>& otherTaskParams
    );
    
    /**
     * 生成 YAML 头部分
     * @param task 任务信息
     * @param taskDir 任务目录
     * @param programType 程序类型
     * @param otherProgram 如果是 other 模式，程序名
     * @param confConfig 环境配置
     * @param otherTaskParams other_task 文件中的参数
     * @return YAML 头内容
     */
    static std::string generateYamlHeader(
        const TaskInfo& task,
        const std::string& taskDir,
        const std::string& programType,
        const std::string& otherProgram,
        const std::map<std::string, std::string>& confConfig,
        const std::map<std::string, std::string>& otherTaskParams
    );
    
    /**
     * 替换模板中的变量
     * @param templateStr 模板字符串
     * @param inputFile 输入文件名
     * @param outputFile 输出文件名
     * @param cores 核心数
     * @return 替换后的字符串
     */
    static std::string replaceVariables(
        const std::string& templateStr,
        const std::string& inputFile,
        const std::string& outputFile,
        const std::string& cores
    );
    
    /**
     * 读取 .other_task 文件获取所有参数
     * @param taskDir 任务目录
     * @param params 输出参数：参数字典
     * @return 是否成功读取
     */
    static bool readOtherTaskParams(const std::string& taskDir, std::map<std::string, std::string>& params);
    
    /**
     * 从配置文件中获取默认资源值
     * @param confConfig 环境配置键值对
     * @return 包含 cores, memory, maxcore 的映射
     */
    static std::map<std::string, int> getDefaultResources(const std::map<std::string, std::string>& confConfig);
};

#endif // WORKFLOW_PROCESSER_H

