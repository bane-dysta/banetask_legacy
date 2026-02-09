#ifndef TASK_INFO_H
#define TASK_INFO_H

#include <string>
#include <vector>
#include <map>
#include <memory>

/**
 * @class TaskInfo
 * @brief 存储任务块的信息和指令
 * 
 * 此类用于存储从任务文件中解析的单个任务块的所有信息
 * 包括程序类型、计算关键词、命令以及归档信息等
 */
class TaskInfo {
public:
    // 任务基本信息
    std::string blockName;                   // 任务块名称（$后面的名称）
    std::string programType;                 // 程序类型（gaussian, orca等）
    bool quoted;                             // 任务名是否被引号包围（表示已处理）
    
    // 任务指令
    std::string source;                      // 结构来源（原始格式，用于兼容）
    std::vector<std::string> dependencies;   // 依赖任务列表（解析后的）
    bool useGuess;                           // 是否使用波函数初猜
    std::string keywords;                    // 计算关键词
    std::string extraKeywords;               // 额外关键词
    std::vector<std::string> preProcessCommands;  // 预处理命令
    std::vector<std::string> processCommands;     // 处理命令
    std::map<std::string, std::string> modValues; // 变量修改
    
    // 分子信息
    std::string smiles;                      // SMILES字符串（如果有）
    std::string filePath;                    // 文件路径（如果source是文件）
    
    // 归档信息
    std::string strucId;                     // 结构ID
    std::vector<std::string> archiveProperties;  // 归档属性
    
    // ORCA特定字段
    std::string orcaBlock;                   // ORCA块内容
    
    // 资源控制字段
    int totcore;                             // 总核心数
    int totmem;                              // 总内存(MB)
    bool hasControl;                          // 是否有%control字段
    std::string runifdef;                     // 条件运行字段，如果包含[]则跳过此块
    std::string gaussianVerbosity;            // Gaussian 路由行的 verbosity: "p", "t", or "" (empty)
    
    /**
     * 默认构造函数
     */
    TaskInfo();
    
    /**
     * 析构函数
     */
    ~TaskInfo();
    
    /**
     * 带参数的构造函数
     * @param name 任务块名称
     * @param program 程序类型
     */
    TaskInfo(const std::string& name, const std::string& program = "gaussian");
    
    /**
     * 复制构造函数
     */
    TaskInfo(const TaskInfo& other);
    
    /**
     * 赋值运算符
     */
    TaskInfo& operator=(const TaskInfo& other);
    
    /**
     * 检查任务是否使用ORCA程序
     * @return 如果程序类型是orca则返回true
     */
    bool isOrcaTask() const;
    
    /**
     * 检查任务是否使用Gaussian程序
     * @return 如果程序类型不是orca则返回true
     */
    bool isGaussianTask() const;
    
    /**
     * 检查任务是否使用Other程序
     * @return 如果程序类型是other则返回true
     */
    bool isOtherTask() const;
    
    /**
     * 检查任务是否使用Script程序
     * @return 如果程序类型是script则返回true
     */
    bool isScriptTask() const;
    
    /**
     * 检查任务是否有关键词
     * @return 如果关键词不为空则返回true
     */
    bool hasKeywords() const;
    
    /**
     * 检查任务是否需要生成输入文件
     * @return 如果有源和关键词则返回true
     */
    bool needsInput() const;
    
    /**
     * 将变量值应用到关键词和命令中
     * @param variables 变量映射表
     */
    void applyVariables(const std::map<std::string, std::string>& variables);
    
    /**
     * 向处理命令列表添加命令
     * @param command 要添加的命令
     */
    void addProcessCommand(const std::string& command);
    
    /**
     * 向预处理命令列表添加命令
     * @param command 要添加的命令
     */
    void addPreProcessCommand(const std::string& command);
    
    /**
     * 添加变量修改
     * @param name 变量名
     * @param value 变量值
     */
    void addModValue(const std::string& name, const std::string& value);
    
    /**
     * 添加归档属性
     * @param property 属性名
     */
    void addArchiveProperty(const std::string& property);
    
    /**
     * 将任务信息转换为字符串表示
     * @return 包含任务信息的字符串
     */
    std::string toString() const;
    
    /**
     * 从字符串中解析任务信息（简单实现）
     * @param str 包含任务信息的字符串
     * @return 解析出的TaskInfo对象
     */
    static TaskInfo fromString(const std::string& str);
    
    /**
     * 替换字符串中的变量引用（[var_name]格式）
     * @param input 输入字符串
     * @param variables 变量映射表
     * @return 替换后的字符串
     */
    static std::string replaceVariables(const std::string& input, 
                                      const std::map<std::string, std::string>& variables);
    
    /**
     * 应用modValues中的修改到电荷和自旋多重度，并记录修改信息
     * @param originalCharge 原始电荷
     * @param originalSpin 原始自旋多重度
     * @param finalCharge 输出参数，最终电荷
     * @param finalSpin 输出参数，最终自旋多重度
     * @return 如果发生了修改则返回true
     */
    bool applyModValuesAndLog(int originalCharge, int originalSpin, 
                             int& finalCharge, int& finalSpin) const;

    /**
     * 根据 runifdef 字段判断此任务块是否应该被跳过
     * 当前策略：如果 runifdef 仍然包含未替换的 [VAR] 占位符，则跳过
     */
    bool shouldSkipByRunIfDef() const;
};

#endif // TASK_INFO_H 