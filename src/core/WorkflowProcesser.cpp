#include "core/WorkflowProcesser.h"
#include "utils/PathUtils.h"
#include "utils/StringUtils.h"
#include "utils/ConfigUtils.h"
#include "utils/EnvUtils.h"
#include "Logger.h"
#include <fstream>
#include <sstream>
#include <regex>

WorkflowProcesser::WorkflowProcesser() {
}

WorkflowProcesser::~WorkflowProcesser() {
}

bool WorkflowProcesser::generateWorkflow(
    const TaskInfo& task,
    const std::string& taskDir,
    const std::map<std::string, std::string>& defines,
    const std::map<std::string, std::string>& config) {
    
    auto& logger = Logger::getInstance();
    
    // 获取程序类型
    std::string programType = task.programType;
    std::string otherProgram;
    
    // 获取环境配置文件路径
    std::string confPath = getConfFilePath(programType, taskDir, config, otherProgram);
    if (confPath.empty()) {
        logger.error("无法找到程序 " + programType + " 的配置文件");
        return false;
    }
    
    logger.debug("使用环境配置文件: " + confPath);
    
    // 解析配置文件
    std::map<std::string, std::string> confConfig = parseConfFile(confPath);
    if (confConfig.empty()) {
        logger.error("无法解析环境配置文件: " + confPath);
        return false;
    }
    
    // 检查关键配置是否存在
    if (confConfig.find("SUFFIX") == confConfig.end()) {
        logger.error("配置文件缺少 SUFFIX: " + confPath);
        return false;
    }
    if (confConfig.find("ENV_SETUP") == confConfig.end()) {
        logger.error("配置文件缺少 ENV_SETUP: " + confPath);
        return false;
    }
    if (confConfig.find("RUN_CMD_TEMPLATE") == confConfig.end()) {
        logger.error("配置文件缺少 RUN_CMD_TEMPLATE: " + confPath);
        return false;
    }
    
    // 获取 SUFFIX
    std::string suffix = confConfig.at("SUFFIX");
    
    logger.debug("查找后缀为 " + suffix + " 的输入文件");
    
    // 获取所有输入文件
    std::vector<std::string> inputFiles = getInputFiles(taskDir, suffix);
    if (inputFiles.empty()) {
        logger.warning("在目录 " + taskDir + " 中未找到后缀为 " + suffix + " 的文件");
        return false;
    }
    
    logger.info("找到 " + std::to_string(inputFiles.size()) + " 个输入文件");
    
    // 读取 other_task 参数（针对 other 模式）
    std::map<std::string, std::string> otherTaskParams;
    if (programType == "other") {
        readOtherTaskParams(taskDir, otherTaskParams);
    }
    
    // 为每个输入文件生成 workflow 脚本
    bool allSuccess = true;
    for (const auto& inputFile : inputFiles) {
        std::string workflowContent = generateWorkflowContent(
            task, taskDir, {inputFile}, confConfig, programType, otherProgram, otherTaskParams
        );
        
        // 生成输出文件名：输入文件名去掉后缀，加上 .bwrk
        std::string baseName = PathUtils::getBasename(inputFile);
        std::string outputFile = baseName;
        
        // 去掉后缀
        size_t suffixPos = outputFile.rfind("." + suffix);
        if (suffixPos != std::string::npos) {
            outputFile = outputFile.substr(0, suffixPos);
        }
        outputFile += ".bwrk";
        
        std::string outputPath = PathUtils::joinPath(taskDir, outputFile);
        
        // 写入文件
        std::ofstream outFile(outputPath);
        if (outFile.is_open()) {
            outFile << workflowContent;
            outFile.close();
            logger.info("生成 workflow 脚本: " + outputPath);
        } else {
            logger.error("无法写入文件: " + outputPath);
            allSuccess = false;
        }
    }
    
    return allSuccess;
}

std::string WorkflowProcesser::getConfFilePath(
    const std::string& programType,
    const std::string& taskDir,
    const std::map<std::string, std::string>& config,
    std::string& otherProgram) {
    
    auto& logger = Logger::getInstance();
    
    std::vector<std::string> confNames;
    
    if (programType == "gaussian") {
        // 尝试 g16, gaussian
        confNames = {"g16.conf", "gaussian.conf"};
    } else if (programType == "orca") {
        confNames = {"orca.conf"};
    } else if (programType == "script") {
        confNames = {"script.conf"};
        logger.debug("script 模式使用程序: script");
    } else if (programType == "other") {
        // 读取 .other_task 文件获取程序名
        std::map<std::string, std::string> otherTaskParams;
        if (readOtherTaskParams(taskDir, otherTaskParams) && otherTaskParams.find("prog") != otherTaskParams.end()) {
            std::string program = otherTaskParams["prog"];
            confNames = {program + ".conf"};
            otherProgram = program;
            logger.debug("other 模式使用程序: " + program);
        } else {
            logger.error("无法读取 .other_task 文件");
            return "";
        }
    } else {
        logger.error("未知的程序类型: " + programType);
        return "";
    }
    
    // 获取环境配置文件路径
    std::string envConfPath = ConfigUtils::getConfigValue("BANETASK_ENVCONF_PATH", config);
    
    // 如果路径包含波浪号，需要展开
    if (!envConfPath.empty() && envConfPath[0] == '~') {
        std::string homeDir = EnvUtils::getHomeDir();
        if (!homeDir.empty()) {
            envConfPath = PathUtils::joinPath(homeDir, envConfPath.substr(1));
        }
    }
    
    // 尝试每个配置文件
    for (const auto& confName : confNames) {
        std::string confPath = PathUtils::joinPath(envConfPath, confName);
        if (PathUtils::fileExists(confPath)) {
            logger.debug("使用配置文件: " + confPath);
            return confPath;
        }
        logger.debug("配置文件不存在: " + confPath);
    }
    
    logger.error("所有配置文件都不存在");
    return "";
}

std::map<std::string, std::string> WorkflowProcesser::parseConfFile(const std::string& confPath) {
    std::map<std::string, std::string> config;
    
    auto& logger = Logger::getInstance();
    logger.debug("开始解析配置文件: " + confPath);
    
    std::ifstream file(confPath);
    if (!file.is_open()) {
        logger.error("无法打开配置文件: " + confPath);
        return config;
    }
    
    std::string line;
    std::string currentKey;
    std::string currentValue;
    bool inMultiline = false;
    
    while (std::getline(file, line)) {
        // 跳过注释行
        if (!line.empty() && line[0] == '#') {
            continue;
        }
        
        // 如果在多行模式中，优先处理多行内容
        if (inMultiline) {
            logger.debug("多行内容: [" + line + "], 当前值: [" + currentValue + "]");
            // 检查是否结束
            if (!line.empty() && line.back() == '\'') {
                currentValue += "\n" + line.substr(0, line.size() - 1);  // 去掉结尾的单引号
                config[currentKey] = currentValue;
                logger.debug("多行解析完成: " + currentKey + " = [" + config[currentKey] + "]");
                inMultiline = false;
                currentValue.clear();
                currentKey.clear();
            } else {
                currentValue += "\n" + line;
            }
            continue;
        }
        
        // 处理 KEY='multi line value' 格式
        size_t equalsPos = line.find('=');
        if (equalsPos != std::string::npos) {
            currentKey = StringUtils::strip(line.substr(0, equalsPos));
            std::string valuePart = line.substr(equalsPos + 1);
            
            logger.debug("解析键: " + currentKey + ", valuePart: [" + valuePart + "]");
            
            // 检查是否是单引号开头的多行字符串
            if (valuePart.size() >= 1 && valuePart[0] == '\'') {
                // 检查是否在单引号内结束
                if (valuePart.back() == '\'' && valuePart.size() > 1) {
                    // 单行单引号值
                    config[currentKey] = valuePart.substr(1, valuePart.size() - 2);
                    logger.debug("单行值解析: " + currentKey + " = [" + config[currentKey] + "]");
                } else {
                    // 多行单引号值
                    currentValue = valuePart.substr(1);  // 去掉开头的单引号
                    inMultiline = true;
                    logger.debug("开始多行解析: " + currentKey + ", 初始值: [" + currentValue + "]");
                }
            } else {
                // 单行值
                config[currentKey] = StringUtils::strip(valuePart);
                logger.debug("单行值解析: " + currentKey + " = [" + config[currentKey] + "]");
            }
        } else {
            // 空行或其他，忽略
            continue;
        }
    }
    
    // 检查是否有多行未正确结束
    if (inMultiline && !currentKey.empty()) {
        logger.error("配置文件多行值未正确结束，key: " + currentKey + ", 当前值: [" + currentValue + "]");
        return config;  // 返回部分解析的结果
    }
    
    logger.debug("配置文件解析完成，共 " + std::to_string(config.size()) + " 个键");
    for (const auto& pair : config) {
        logger.debug("解析的键: " + pair.first);
    }
    
    return config;
}

std::vector<std::string> WorkflowProcesser::getInputFiles(const std::string& taskDir, const std::string& suffix) {
    std::vector<std::string> files;
    
    // 获取目录下所有文件
    std::vector<std::string> allFiles = PathUtils::listFiles(taskDir);
    
    for (const auto& file : allFiles) {
        std::string filename = PathUtils::getBasename(file);
        
        // 检查是否是目标后缀
        if (filename.size() >= suffix.size() + 1 && 
            filename.substr(filename.size() - suffix.size() - 1) == "." + suffix) {
            files.push_back(filename);
        }
    }
    
    return files;
}

std::string WorkflowProcesser::generateWorkflowContent(
    const TaskInfo& task,
    const std::string& taskDir,
    const std::vector<std::string>& inputFiles,
    const std::map<std::string, std::string>& confConfig,
    const std::string& programType,
    const std::string& otherProgram,
    const std::map<std::string, std::string>& otherTaskParams) {
    
    std::stringstream ss;
    
    // 为每个输入文件生成内容
    for (const auto& inputFile : inputFiles) {
        // 1. 写入 YAML 头
        std::string yamlHeader = generateYamlHeader(task, taskDir, programType, otherProgram, confConfig, otherTaskParams);
        ss << yamlHeader;
        ss << "\n";

        // 2. 写入 ENV_SETUP
        if (confConfig.find("ENV_SETUP") != confConfig.end()) {
            ss << confConfig.at("ENV_SETUP") << "\n";
            ss << "\n";
        }
        
        // 3. 如果存在 pre_comd 文件，读取并添加
        std::string preCmdPath = PathUtils::joinPath(taskDir, "pre_comd");
        if (PathUtils::fileExists(preCmdPath)) {
            std::string preCmdContent;
            if (PathUtils::readFileToString(preCmdPath, preCmdContent)) {
                ss << preCmdContent;
                if (!preCmdContent.empty() && preCmdContent.back() != '\n') {
                    ss << "\n";
                }
            }
        }
        
        // 4. 写入 RUN_CMD_TEMPLATE（带变量替换）
        if (confConfig.find("RUN_CMD_TEMPLATE") != confConfig.end()) {
            // 计算输出文件名
            std::string baseName = PathUtils::getBasename(inputFile);
            std::string outputFileName = baseName;
            
            // 去掉输入文件的后缀
            std::string suffix = confConfig.find("SUFFIX") != confConfig.end() ? confConfig.at("SUFFIX") : "inp";
            size_t suffixPos = outputFileName.rfind("." + suffix);
            if (suffixPos != std::string::npos) {
                outputFileName = outputFileName.substr(0, suffixPos);
            }
            
            // 添加输出后缀
            std::string outputSuffix = "log";
            if (confConfig.find("OUTPUT_SUFFIX") != confConfig.end()) {
                outputSuffix = confConfig.at("OUTPUT_SUFFIX");
            }
            outputFileName += "." + outputSuffix;
            
            // 从配置文件获取默认资源值
            std::map<std::string, int> defaultResources = getDefaultResources(confConfig);
            
            // 确定核心数（优先级：other_task的nprocs > task.totcore > 配置文件默认值）
            int coresValue = defaultResources["cores"];
            if (programType == "other" && otherTaskParams.find("nprocs") != otherTaskParams.end()) {
                coresValue = std::stoi(otherTaskParams.at("nprocs"));
            } else if (task.totcore > 0) {
                coresValue = task.totcore;
            }
            std::string cores = std::to_string(coresValue);
            
            // 替换变量
            std::string runCmd = replaceVariables(
                confConfig.at("RUN_CMD_TEMPLATE"),
                inputFile,
                outputFileName,
                cores
            );
            
            ss << runCmd << "\n";
            ss << "\n";
        }
        
        // 5. 如果存在 comd 文件，读取并添加
        std::string cmdPath = PathUtils::joinPath(taskDir, "comd");
        if (PathUtils::fileExists(cmdPath)) {
            std::string cmdContent;
            if (PathUtils::readFileToString(cmdPath, cmdContent)) {
                ss << cmdContent;
                if (!cmdContent.empty() && cmdContent.back() != '\n') {
                    ss << "\n";
                }
            }
        }
        
        // 添加分隔符（如果有多个输入文件）
        if (inputFiles.size() > 1 && &inputFile != &inputFiles.back()) {
            ss << "\n---\n\n";
        }
    }
    
    return ss.str();
}

std::string WorkflowProcesser::generateYamlHeader(
    const TaskInfo& task,
    const std::string& taskDir,
    const std::string& programType,
    const std::string& otherProgram,
    const std::map<std::string, std::string>& confConfig,
    const std::map<std::string, std::string>& otherTaskParams) {
    
    std::stringstream ss;
    
    // prog
    if (programType == "gaussian") {
        ss << "prog: gaussian\n";
    } else if (programType == "orca") {
        ss << "prog: orca\n";
    } else if (programType == "other") {
        ss << "prog: " << otherProgram << "\n";
    } else {
        ss << "prog: " << programType << "\n";
    }
    
    // 判断是否有 other_task 参数
    bool hasOtherTaskFile = programType == "other" && !otherTaskParams.empty();
    
    // 从配置文件获取默认资源值
    std::map<std::string, int> defaultResources = getDefaultResources(confConfig);
    
    // nprocs
    int nprocs = defaultResources["cores"];  // 使用配置文件中的默认值
    if (hasOtherTaskFile && otherTaskParams.find("nprocs") != otherTaskParams.end()) {
        nprocs = std::stoi(otherTaskParams.at("nprocs"));
    } else if (task.totcore > 0) {
        nprocs = task.totcore;
    }
    ss << "nprocs: " << nprocs << "\n";
    
    // memory 或 maxcore
    int memory = defaultResources["memory"];  // 使用配置文件中的默认值
    int maxcore = defaultResources["maxcore"];  // 使用配置文件中的默认值
    
    if (hasOtherTaskFile && otherTaskParams.find("memory") != otherTaskParams.end()) {
        memory = std::stoi(otherTaskParams.at("memory"));
    } else if (task.totmem > 0) {
        memory = task.totmem;
    }
    
    if (hasOtherTaskFile && otherTaskParams.find("maxcore") != otherTaskParams.end()) {
        maxcore = std::stoi(otherTaskParams.at("maxcore"));
    } else if (task.totcore > 0 && task.totmem > 0) {
        maxcore = task.totmem / task.totcore;
    }
    
    // 决定使用 memory 还是 maxcore
    // 对于 Gaussian，通常使用 memory
    // 对于 ORCA 或其他程序，根据实际情况决定
    if (programType == "gaussian") {
        ss << "memory: " << memory << "\n";
    } else if (programType == "orca") {
        ss << "maxcore: " << maxcore << "\n";
    } else {
        // 对于 other 程序，根据配置决定
        // 如果 other_task 文件中指定了 memory，使用 memory；否则使用 maxcore
        if (hasOtherTaskFile && otherTaskParams.find("memory") != otherTaskParams.end()) {
            ss << "memory: " << memory << "\n";
        } else {
            ss << "maxcore: " << maxcore << "\n";
        }
    }
    
    ss << "---\n";
    
    return ss.str();
}

std::string WorkflowProcesser::replaceVariables(
    const std::string& templateStr,
    const std::string& inputFile,
    const std::string& outputFile,
    const std::string& cores) {
    
    std::string result = templateStr;
    
    // 替换 ${ACTUAL_INPUT_FILE}
    result = std::regex_replace(result, std::regex(R"(\$\{ACTUAL_INPUT_FILE\})"), inputFile);
    
    // 替换 ${ACTUAL_OUTPUT_FILE}
    result = std::regex_replace(result, std::regex(R"(\$\{ACTUAL_OUTPUT_FILE\})"), outputFile);
    
    // 替换 ${CORES}
    result = std::regex_replace(result, std::regex(R"(\$\{CORES\})"), cores);
    
    return result;
}

bool WorkflowProcesser::readOtherTaskParams(const std::string& taskDir, std::map<std::string, std::string>& params) {
    std::string otherTaskPath = PathUtils::joinPath(taskDir, ".other_task");
    
    if (!PathUtils::fileExists(otherTaskPath)) {
        return false;
    }
    
    std::string content;
    if (!PathUtils::readFileToString(otherTaskPath, content)) {
        return false;
    }
    
    // 解析所有参数
    std::vector<std::string> lines = StringUtils::split(content, '\n');
    for (const auto& line : lines) {
        std::string stripped = StringUtils::strip(line);
        if (stripped.empty()) {
            continue;
        }
        
        // 查找等号
        size_t pos = stripped.find('=');
        if (pos != std::string::npos) {
            std::string key = StringUtils::strip(stripped.substr(0, pos));
            std::string value = StringUtils::strip(stripped.substr(pos + 1));
            
            // 映射到标准名称
            if (key == "PROGRAM") {
                params["prog"] = value;
            } else if (key == "NPROC") {
                params["nprocs"] = value;
            } else if (key == "MEM") {
                params["memory"] = value;
            } else if (key == "MAXCORE") {
                params["maxcore"] = value;
            }
        }
    }
    
    return !params.empty();
}

std::map<std::string, int> WorkflowProcesser::getDefaultResources(const std::map<std::string, std::string>& confConfig) {
    std::map<std::string, int> defaults;
    
    // 默认值
    int defaultCores = 32;
    int defaultMemory = 96000;
    int defaultMaxcore = 3000;
    
    // 从配置文件读取默认值
    if (confConfig.find("CONF_CORES") != confConfig.end()) {
        try {
            defaultCores = std::stoi(confConfig.at("CONF_CORES"));
        } catch (const std::exception& e) {
            // 使用默认值
        }
    }
    
    if (confConfig.find("CONF_MEMORY") != confConfig.end()) {
        try {
            defaultMemory = std::stoi(confConfig.at("CONF_MEMORY"));
            // 计算 maxcore = CONF_MEMORY / CONF_CORES
            defaultMaxcore = defaultMemory / defaultCores;
        } catch (const std::exception& e) {
            // 使用默认值
        }
    }
    
    defaults["cores"] = defaultCores;
    defaults["memory"] = defaultMemory;
    defaults["maxcore"] = defaultMaxcore;
    
    return defaults;
}

