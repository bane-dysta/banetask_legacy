#ifndef TASK_UTILS_H
#define TASK_UTILS_H

#include <string>
#include <vector>

/**
 * @class TaskUtils
 * @brief 提供任务处理相关的工具函数
 * 
 * 此类提供了一系列静态方法，用于处理任务文件相关的操作。
 */
class TaskUtils {
public:
    /**
     * 在指定目录搜索唯一的bt文件
     * @param directory 搜索目录
     * @return 找到的唯一bt文件路径，如果没找到或找到多个则返回空字符串
     */
    static std::string findUniqueBtFile(const std::string& directory);
    
    /**
     * 检查是否为项目模板bt文件（没有同名的xyz、com、gjf文件）
     * @param btFilePath bt文件路径
     * @return 如果是项目模板返回true
     */
    static bool isProjectTemplateBt(const std::string& btFilePath);
    
    /**
     * 解析bt文件中的任务块（$开头的行）
     * @param btFilePath bt文件路径
     * @return 任务块名称列表
     */
    static std::vector<std::string> parseTaskBlocks(const std::string& btFilePath);
    
    /**
     * 根据选中的任务块搜索匹配的目录
     * @param projectDir 项目根目录
     * @param selectedBlocks 选中的任务块名称
     * @return 匹配的目录路径列表
     */
    static std::vector<std::string> findMatchingDirectories(const std::string& projectDir, 
                                                           const std::vector<std::string>& selectedBlocks);
    
    /**
     * 清除bt文件中指定任务块的引号
     * @param btFilePath bt文件路径
     * @param taskBlocks 要清除引号的任务块
     * @return 是否成功
     */
    static bool clearTaskQuotes(const std::string& btFilePath, const std::vector<std::string>& taskBlocks);
    
    /**
     * 在指定目录执行命令
     * @param directory 执行目录
     * @param command 要执行的命令
     * @return 是否成功
     */
    static bool executeCommand(const std::string& directory, const std::string& command);
    
    /**
     * 获取用户选择的索引列表
     * @param prompt 提示信息
     * @param maxIndex 最大索引值
     * @return 用户选择的索引列表（0-based）
     */
    static std::vector<int> getUserSelection(const std::string& prompt, int maxIndex);
    
    /**
     * 列出脚本目录中的可用脚本
     * @param scriptsDir 脚本目录路径
     * @return 脚本文件列表
     */
    static std::vector<std::string> listScripts(const std::string& scriptsDir);
    
    /**
     * 重置任务文件中的引号（将带引号的任务名改为不带引号）
     * @param filePath 任务文件路径
     */
    static void redoTaskFile(const std::string& filePath);
    
    /**
     * 重置当前目录下所有任务文件的引号
     */
    static void redoAllTasks();
    
    /**
     * 在指定目录中选择bt文件
     * @param directory 搜索目录
     * @return 选中的bt文件路径，如果取消或失败则返回空字符串
     */
    static std::string selectTaskFile(const std::string& directory);
    
    /**
     * 收集几何文件（.xyz, .gjf, .com, .log）
     * @param directory 搜索目录
     * @return 几何文件路径列表
     */
    static std::vector<std::string> collectGeometryFiles(const std::string& directory);
    
    /**
     * 创建任务目录（改为复制bt文件而非符号链接）
     * @param projectPath 项目根路径
     * @param geomFile 几何文件路径
     * @param mainBtFile 主bt文件路径
     */
    static void createTaskDirectory(const std::string& projectPath, const std::string& geomFile, const std::string& mainBtFile);
    
    /**
     * 检查目录是否为项目目录（包含.projbt文件）
     * @param directory 要检查的目录
     * @return 如果是项目目录返回true
     */
    static bool isProjectDirectory(const std::string& directory);
    
    /**
     * 查找项目目录中的.projbt文件
     * @param projectDir 项目根目录
     * @return .projbt文件路径，如果未找到返回空字符串
     */
    static std::string findProjbtFile(const std::string& projectDir);
    
    /**
     * 查找项目目录下的所有任务目录
     * @param projectDir 项目根目录
     * @return 任务目录路径列表
     */
    static std::vector<std::string> findTaskDirectories(const std::string& projectDir);
    
    /**
     * 从.projbt文件中提取指定任务块并应用到目标bt文件
     * @param projbtFile .projbt文件路径
     * @param taskBlocks 要提取的任务块名称列表
     * @param targetBtFile 目标bt文件路径
     * @return 是否成功
     */
    static bool applyTaskBlocksFromProjbt(const std::string& projbtFile, 
                                         const std::vector<std::string>& taskBlocks,
                                         const std::string& targetBtFile);
    
    /**
     * 批量更新项目中所有任务的bt文件
     * @param projectDir 项目根目录
     * @param projbtFile .projbt文件路径
     * @param taskBlocks 要更新的任务块名称列表
     * @return 是否成功
     */
    static bool updateProjectTaskFiles(const std::string& projectDir,
                                      const std::string& projbtFile,
                                      const std::vector<std::string>& taskBlocks);
    
    /**
     * 检查日志文件中是否包含"Normal termination"
     * @param logFilePath 日志文件路径
     * @param checkLastLineOnly 是否只检查最后一行（true）还是检查整个文件（false）
     * @return 如果找到"Normal termination"返回true
     */
    static bool checkNormalTermination(const std::string& logFilePath, bool checkLastLineOnly);
    
    /**
     * 检查ORCA任务是否正常完成
     * @param logFilePath ORCA日志文件路径
     * @return 如果找到"****ORCA TERMINATED NORMALLY****"标志返回true
     */
    static bool isOrcaTaskCompleted(const std::string& logFilePath);
    
    /**
     * 检查任务是否完成（自动识别Gaussian或ORCA任务）
     * @param logFilePath 日志文件路径
     * @param checkLastLineOnly 是否只检查最后一行（仅对Gaussian有效）
     * @return 如果任务正常完成返回true
     */
    static bool checkTaskCompletion(const std::string& logFilePath, bool checkLastLineOnly = true);
    
    /**
     * 标记任务为已完成（创建.btstatus文件）
     * @param btFilePath bt文件所在目录路径
     * @param taskName 任务名称
     * @return 是否成功
     */
    static bool markTaskAsCompleted(const std::string& btFilePath, const std::string& taskName);
    
    /**
     * 检查任务是否已完成（检查.btstatus文件）
     * @param btFilePath bt文件路径
     * @param taskName 任务名称
     * @return 如果任务已标记为完成返回true
     */
    static bool isTaskCompleted(const std::string& btFilePath, const std::string& taskName);
    
    /**
     * 清除指定任务块的完成标记（从.btstatus文件中删除）
     * @param taskDir 任务目录路径
     * @param taskBlocks 要清除的任务块名称列表
     * @return 是否成功
     */
    static bool clearTaskStatus(const std::string& taskDir, const std::vector<std::string>& taskBlocks);
};

#endif // TASK_UTILS_H 