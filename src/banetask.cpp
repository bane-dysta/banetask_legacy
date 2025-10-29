#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <unistd.h>
#include <linux/limits.h>
#include "core/TaskParser.h"
#include "core/TaskInfo.h"
#include "input/GaussianInputGenerator.h"
#include "input/OrcaInputGenerator.h"
#include "input/OtherInputGenerator.h"
#include "input/ScriptInputGenerator.h"
#include "core/CommandProcessor.h"
#include "core/GeometryProcessor.h"
#include "core/WorkflowProcesser.h"
#include "utils/StringUtils.h"
#include "utils/PathUtils.h"
#include "utils/EnvUtils.h"
#include "Logger.h"
#include "Archive.h"
#include "utils/TaskUtils.h"
#include "utils/ConfigUtils.h"
#include "version.h"

// 配置项列表：
// BANETASK_SCRIPTS_PATH - 脚本路径
// BANETASK_WFN_EXAMPLES_PATH - WFN示例路径  
// BANETASK_EXTERNAL_SCRIPTS_PATH - 外部脚本路径
// BANETASK_TASK_PATH - 任务搜索路径
// BANETASK_LOG_PATH - 日志输出路径（如未设置则使用BANETASK_TASK_PATH
// 使用ConfigUtils统一处理配置文件读取

void printUsage(const std::string& programName) {
    auto& logger = Logger::getInstance();
    
    // 读取配置文件
    std::map<std::string, std::string> config = ConfigUtils::readConfigFile("banetask.conf");
    std::string configFilePath = ConfigUtils::getConfigFilePath("banetask.conf");
    // 使用ConfigUtils统一获取配置值（优先级：环境变量 > 配置文件 > 默认值）
    std::string scriptsPath = ConfigUtils::getConfigValue("BANETASK_SCRIPTS_PATH", config);
    std::string wfnExamplesPath = ConfigUtils::getConfigValue("BANETASK_WFN_EXAMPLES_PATH", config);
    std::string externalScriptsPath = ConfigUtils::getConfigValue("BANETASK_EXTERNAL_SCRIPTS_PATH", config);
    std::string taskPath = ConfigUtils::getConfigValue("BANETASK_TASK_PATH", config);
    std::string logPath = ConfigUtils::getConfigValue("BANETASK_LOG_PATH", config);
    std::string templatePath = ConfigUtils::getConfigValue("BANETASK_TEMPLATE_PATH", config);
    std::string otherTemplatesPath = ConfigUtils::getConfigValue("BANETASK_OTHER_TEMPLATES_PATH", config);
    std::string baneWfnPath = ConfigUtils::getConfigValue("BANETASK_BANEWFN_PATH", config);
    std::string envConfPath = ConfigUtils::getConfigValue("BANETASK_ENVCONF_PATH", config);
    
    logger.display(BANETASK_ASCII_ART_1, Logger::ConsoleColor::CYAN);
    logger.display(BANETASK_ASCII_ART_2, Logger::ConsoleColor::CYAN);
    logger.display(BANETASK_ASCII_ART_3, Logger::ConsoleColor::CYAN);
    // logger.display(BANETASK_ASCII_ART_4, Logger::ConsoleColor::CYAN);
    // logger.display(BANETASK_ASCII_ART_5, Logger::ConsoleColor::CYAN);
    logger.display("banetask v" + std::string(BANETASK_VERSION) + ": " + BANETASK_TITLE, Logger::ConsoleColor::GREEN);
    logger.display("Author: " + std::string(BANETASK_AUTHOR), Logger::ConsoleColor::GREEN);
    logger.display("Feedback: " + std::string(BANETASK_FEEDBACK_URL), Logger::ConsoleColor::GREEN);
    logger.display("If you would like to cite banetask, you can use:", Logger::ConsoleColor::GREEN);
    logger.display(std::string(BANETASK_CITATION_AUTHOR) + ", banetask, Version " + BANETASK_CITATION_VERSION + ", " + BANETASK_FEEDBACK_URL + " (accessed on 日 月 年)", Logger::ConsoleColor::GREEN);
    logger.display("");
    logger.display("Usage: " + programName + " [options] [task file path]");
    logger.display("options:");
    logger.display("  -h, --help       show this help information");
    logger.display("  -v, --version    show version information");
    logger.display("  -l, --log        specify log file path");
    logger.display("  -d, --debug      enable debug log");
    logger.display("If no task file path is specified, the program will search for .bt files in the task search path and its subdirectories.");
    logger.display("");
    logger.display("search path: current directory > banetask directory > ~/.banetask > /etc/banetask");
    if (!configFilePath.empty()) {
        logger.display("  using configuration file: " + configFilePath);
    } else {
        logger.display("  configuration file: not found");
    }
    logger.display("");
    logger.display("environment variables (priority: environment variable > configuration file > default value):");
    logger.display("  $VARIABLES                      explain                   current value", Logger::ConsoleColor::GREEN);
    logger.display("  BANETASK_TASK_PATH              default task search path  " + taskPath + "");
    logger.display("  BANETASK_LOG_PATH               log output path           " + logPath + "");
    logger.display("  BANETASK_TEMPLATE_PATH          .bt file template path    " + templatePath + "");
    logger.display("  BANETASK_OTHER_TEMPLATES_PATH   other prog template path  " + otherTemplatesPath + "");
    logger.display("  BANETASK_WFN_EXAMPLES_PATH      Multiwfn example path     " + wfnExamplesPath + "");
    logger.display("  BANETASK_BANEWFN_PATH           BaneWFN script path       " + baneWfnPath + "");
    logger.display("  BANETASK_SCRIPTS_PATH           command script path       " + scriptsPath + "");
    logger.display("  BANETASK_EXTERNAL_SCRIPTS_PATH  external program path     " + externalScriptsPath + "");
    logger.display("  BANETASK_ENVCONF_PATH           environment config path   " + envConfPath + "");
    logger.display("");
}

void printVersion() {
    auto& logger = Logger::getInstance();
    logger.display(BANETASK_ASCII_ART_VERSION_1);
    logger.display(BANETASK_ASCII_ART_VERSION_2);
    logger.display(BANETASK_ASCII_ART_VERSION_3);
    logger.display(BANETASK_ASCII_ART_VERSION_4);
    logger.display(BANETASK_ASCII_ART_VERSION_5);
    logger.display(BANETASK_ASCII_ART_VERSION_6);
    logger.display("Banetask v" + std::string(BANETASK_VERSION) + ": " + BANETASK_TITLE);
    logger.display("Author: " + std::string(BANETASK_AUTHOR));
    logger.display("Feedback: " + std::string(BANETASK_FEEDBACK_URL));
    logger.display("If you would like to cite banetask, you can use:");
    logger.display(std::string(BANETASK_CITATION_AUTHOR) + ", banetask, Version " + BANETASK_CITATION_VERSION + ", " + BANETASK_FEEDBACK_URL + " (accessed on 日 月 年)");
}

// 查找所有任务文件
std::vector<std::string> findTaskFiles(const std::string& searchDir) {
    std::vector<std::string> taskFiles;
    auto& logger = Logger::getInstance();
    
    try {
        // 使用PathUtils递归搜索.bt文件
        PathUtils::findFiles(searchDir, ".bt", taskFiles, true);
    } catch (const std::exception& e) {
        logger.displayError("Bane encountered an error when searching for task files: " + std::string(e.what()));
    }
    
    return taskFiles;
}

// 查找与任务文件相关的几何输入文件
std::string findInputFile(const std::string& taskDir, const std::string& taskBaseName) {
    std::vector<std::string> possibleExts = {".xyz", ".gjf", ".com", ".log"};
    auto& logger = Logger::getInstance();
    
    logger.debug("查找输入文件：目录=" + taskDir + ", 文件名基础=" + taskBaseName);
    logger.debug("当前工作目录: " + PathUtils::getCurrentDirectory());
    
    // 检查目录是否存在
    if (!PathUtils::directoryExists(taskDir)) {
        logger.warning("Bane could not find task directory " + taskDir + ".");
    }
    
    // 尝试查找带各种扩展名的文件
    for (const auto& ext : possibleExts) {
        std::string fileName = taskBaseName + ext;
        std::string potentialFile = PathUtils::joinPath(taskDir, fileName);
        logger.debug("尝试查找文件: " + potentialFile);
        
        bool exists = PathUtils::fileExists(potentialFile);
        if (exists) {
            logger.debug("找到匹配文件: " + potentialFile);
            return potentialFile;
        } else {
            logger.debug("文件不存在: " + potentialFile);
        }
    }
    
    // 如果没有在任务目录中找到，尝试在当前目录中查找
    logger.debug("在任务目录中未找到匹配文件，尝试当前目录...");
    std::string currentDir = PathUtils::getCurrentDirectory();
    
    // 列出当前目录内容
    std::vector<std::string> currentDirFiles = PathUtils::listFiles(currentDir);
    logger.debug("当前目录 '" + currentDir + "' 内容:");
    for (const auto& file : currentDirFiles) {
        logger.debug(" - " + file);
    }
    
    for (const auto& ext : possibleExts) {
        std::string fileName = taskBaseName + ext;
        std::string potentialFile = PathUtils::joinPath(currentDir, fileName);
        logger.debug("尝试查找文件: " + fileName + " (完整路径: " + potentialFile + ")");
        
        bool exists = PathUtils::fileExists(potentialFile);
        if (exists) {
            logger.debug("找到匹配文件: " + potentialFile);
            return potentialFile;
        } else {
            logger.debug("文件不存在: " + potentialFile);
        }
    }
    
    // 尝试从任务名称解析可能的文件名
    // 例如："opt_b3lyp_methane" 尝试查找 "methane.gjf"
    std::vector<std::string> nameParts = StringUtils::split(taskBaseName, '_');
    if (nameParts.size() > 1) {
        std::string possibleBaseName = nameParts.back();
        logger.debug("从任务名提取的可能文件名: " + possibleBaseName);
        
        for (const auto& ext : possibleExts) {
            // 检查任务目录
            std::string fileName = possibleBaseName + ext;
            std::string potentialFile = PathUtils::joinPath(taskDir, fileName);
            logger.debug("尝试查找可能的文件: " + potentialFile);
            
            bool exists = PathUtils::fileExists(potentialFile);
            if (exists) {
                logger.debug("找到匹配文件: " + potentialFile);
                return potentialFile;
            }
            
            // 检查当前目录
            potentialFile = PathUtils::joinPath(currentDir, fileName);
            logger.debug("尝试查找可能的文件: " + fileName + " (完整路径: " + potentialFile + ")");
            
            exists = PathUtils::fileExists(potentialFile);
            if (exists) {
                logger.debug("找到匹配文件: " + potentialFile);
                return potentialFile;
            }
        }
    }
    
    logger.debug("未找到任何匹配的输入文件");
    return ""; // 如果没有找到匹配的文件，返回空字符串
}


// 检查依赖任务是否完成
bool checkDependencyComplete(const std::string& taskDir, 
                             const TaskInfo& task, 
                             const std::string& originalFileName,
                             const std::map<std::string, std::string>& config,
                             std::string& infoMessage) {
    auto& logger = Logger::getInstance();
    
    logger.debug("检查任务 '" + task.blockName + "' 的依赖");
    logger.debug("task.source: '" + task.source + "'");
    logger.debug("task.dependencies.size(): " + std::to_string(task.dependencies.size()));
    
    for (size_t i = 0; i < task.dependencies.size(); ++i) {
        logger.debug("dependency[" + std::to_string(i) + "]: '" + task.dependencies[i] + "'");
    }
    
    if (task.source.empty() || task.source == "origin") {
        logger.debug("没有依赖或使用原始输入，返回 true");
        return true; // 没有依赖或使用原始输入
    }
    
    if (task.source == "restart") {
        logger.debug("restart任务，返回 true");
        return true; // restart检查由各任务自行处理
    }
    
    if (task.source.find("xyz=") == 0) {
        logger.debug("xyz=格式任务，返回 true");
        return true; // xyz=格式不需要依赖检查
    }
    
    // 读取IF_WAIT_FREQ配置，决定检查方式
    bool checkLastLineOnly = true; // 默认只检查最后一行
    std::string ifWaitFreq = EnvUtils::get("IF_WAIT_FREQ", 
                            config.count("IF_WAIT_FREQ") ? config.at("IF_WAIT_FREQ") : "");
    
    if (!ifWaitFreq.empty()) {
        checkLastLineOnly = true;  // 如果设置了IF_WAIT_FREQ，只检查最后一行
        logger.debug("IF_WAIT_FREQ已设置为: '" + ifWaitFreq + "'，只检查最后一行");
    } else {
        checkLastLineOnly = false; // 如果未设置，检查整个文件
        logger.debug("IF_WAIT_FREQ未设置，检查整个文件");
    }
    
    // 检查所有依赖任务是否完成
    for (const auto& taskName : task.dependencies) {
        logger.debug("检查依赖任务: '" + taskName + "'");
        
        std::string sourceDir = PathUtils::joinPath(taskDir, taskName);
        std::string prevTaskLog = PathUtils::joinPath(sourceDir, 
            taskName + "_" + originalFileName + ".log");
        
        logger.debug("预期日志文件路径: " + prevTaskLog);
        
        if (!PathUtils::fileExists(prevTaskLog)) {
            infoMessage = "依赖任务 '" + taskName + "' 的日志文件不存在: " + prevTaskLog;
            logger.debug(infoMessage);
            return false;
        }
        
        // 使用TaskUtils统一检查任务完成状态（自动识别Gaussian或ORCA）
        bool foundTermination = TaskUtils::checkTaskCompletion(prevTaskLog, checkLastLineOnly);
        
        if (checkLastLineOnly) {
            logger.debug("检查最后一行是否包含任务完成标志");
        } else {
            logger.debug("检查整个文件是否包含任务完成标志");
        }
        
        if (!foundTermination) {
            infoMessage = "依赖任务 '" + taskName + "' 未正常完成计算";
            logger.debug(infoMessage);
            return false;
        }
        
        logger.debug("依赖任务 '" + taskName + "' 检查通过");
    }
    
    logger.debug("所有依赖任务检查完成，返回 true");
    return true;
}

// 处理单个任务
void processTask(TaskInfo& task, 
                 TaskFileData& taskFileData,
                 const std::string& taskDir, 
                 const std::string& inputFile, 
                 const std::string& originalFileName,
                 CommandProcessor& cmdProcessor,
                 const std::map<std::string, std::string>& config) {
    
    std::string taskOutputDir = PathUtils::joinPath(taskDir, task.blockName);
    auto& logger = Logger::getInstance();
    
    // 如果是ORCA任务
    if (task.isOrcaTask()) {
        logger.info("处理ORCA任务: " + task.blockName);
        
        // 检查依赖任务（如果有source但不是origin）
        std::string infoMessage;
        if (!checkDependencyComplete(taskDir, task, originalFileName, config, infoMessage)) {
            logger.info(infoMessage);
            return;
        }
        
        // 如果不需要生成输入文件，只需处理命令
        if (!task.needsInput()) {
            logger.info("ORCA任务 " + task.blockName + " 不需要生成输入文件。");
            
            // 只处理命令
            if (!task.processCommands.empty() || !task.preProcessCommands.empty() || !task.archiveProperties.empty() || !task.strucId.empty()) {
                logger.info("处理ORCA任务 " + task.blockName + " 的命令...");
                cmdProcessor.parseAndWriteCommands(
                    task.preProcessCommands,
                    task.processCommands,
                    taskOutputDir,
                    task.blockName,
                    PathUtils::getBasename(taskDir),
                    originalFileName,
                    !task.archiveProperties.empty() || !task.strucId.empty(),
                    task.archiveProperties,
                    taskFileData.metadata
                );
            }
            
            // 生成 workflow 文件
            logger.info("为ORCA任务 " + task.blockName + " 生成workflow文件...");
            if (WorkflowProcesser::generateWorkflow(task, taskOutputDir, taskFileData.defines, config)) {
                logger.info("Workflow文件生成成功");
            } else {
                logger.warning("Workflow文件生成失败");
            }
            
            // 标记任务为已完成
            TaskUtils::markTaskAsCompleted(taskFileData.filePath, task.blockName);
            
            // 添加归档处理逻辑
            if (!task.archiveProperties.empty() || !task.strucId.empty()) {
                logger.info("为任务 " + task.blockName + " 准备归档传递文件...");
                
                // 创建Archive对象
                Archive archive(task, taskFileData);
                
                // 生成归档JSON文件
                if (archive.execute(taskOutputDir, originalFileName)) {
                    logger.info("任务 " + task.blockName + " 的归档传递文件已准备就绪，将在计算完成后由banejs处理。");
                } else {
                    logger.warning("Bane could not prepare archive file for task " + task.blockName + ".");
                }
            }
            
            return;
        }
        
        // 获取几何数据
        GeometryData geomData = GeometryProcessor::getGeometryData(task, taskDir, originalFileName, inputFile);
        
        // 检查几何数据是否有效
        if (!geomData.valid) {
            logger.warning("Bane could not get geometry data for task " + task.blockName + "for now.");
            return;
        }
        
        // 生成ORCA输入文件
        logger.info("为ORCA任务 " + task.blockName + " 生成输入文件...");
        
        bool success = OrcaInputGenerator::createInput(
            task,
            geomData,
            taskOutputDir,
            originalFileName
        );
        
        if (!success) {
            logger.error("为ORCA任务 " + task.blockName + " 生成输入文件失败。");
            return;
        }
        
        // 处理命令
        if (!task.processCommands.empty() || !task.preProcessCommands.empty() || !task.archiveProperties.empty() || !task.strucId.empty()) {
            logger.info("处理ORCA任务 " + task.blockName + " 的命令...");
            cmdProcessor.parseAndWriteCommands(
                task.preProcessCommands,
                task.processCommands,
                taskOutputDir,
                task.blockName,
                PathUtils::getBasename(taskDir),
                originalFileName,
                !task.archiveProperties.empty() || !task.strucId.empty(),
                task.archiveProperties
            );
        }
        
        // 生成 workflow 文件
        logger.info("为ORCA任务 " + task.blockName + " 生成workflow文件...");
        if (WorkflowProcesser::generateWorkflow(task, taskOutputDir, taskFileData.defines, config)) {
            logger.info("Workflow文件生成成功");
        } else {
            logger.warning("Workflow文件生成失败");
        }
        
        // 标记任务为已完成
        TaskUtils::markTaskAsCompleted(taskFileData.filePath, task.blockName);
        
        // 添加归档处理逻辑
        if (!task.archiveProperties.empty() || !task.strucId.empty()) {
            logger.info("为任务 " + task.blockName + " 准备归档数据文件...");
            
            // 创建Archive对象
            Archive archive(task, taskFileData);
            
            // 生成归档JSON文件
            if (archive.execute(taskOutputDir, originalFileName)) {
                logger.info("任务 " + task.blockName + " 的归档数据文件已准备就绪，将在计算完成后由banejs处理。");
            } else {
                logger.warning("Bane could not prepare archive data file for task " + task.blockName + ".");
            }
        }
        
        logger.info("ORCA任务 " + task.blockName + " 处理完成。");
        logger.display("Bane: Task " + task.blockName + " done.");
        return;
    }
    
    // 如果是Script任务
    if (task.isScriptTask()) {
        logger.info("处理脚本任务: " + task.blockName);
        
        // 检查依赖任务（如果有source但不是origin）
        std::string infoMessage;
        if (!checkDependencyComplete(taskDir, task, originalFileName, config, infoMessage)) {
            logger.info(infoMessage);
            return;
        }
        
        // 如果不需要生成输入文件，只需处理命令
        if (!task.needsInput()) {
            logger.info("脚本任务 " + task.blockName + " 不需要生成输入文件。");
            
            // 只处理命令
            if (!task.processCommands.empty() || !task.preProcessCommands.empty() || !task.archiveProperties.empty() || !task.strucId.empty()) {
                logger.info("处理脚本任务 " + task.blockName + " 的命令...");
                cmdProcessor.parseAndWriteCommands(
                    task.preProcessCommands,
                    task.processCommands,
                    taskOutputDir,
                    task.blockName,
                    PathUtils::getBasename(taskDir),
                    originalFileName,
                    !task.archiveProperties.empty() || !task.strucId.empty(),
                    task.archiveProperties,
                    taskFileData.metadata
                );
            }
            
            // 生成 workflow 文件
            logger.info("为脚本任务 " + task.blockName + " 生成workflow文件...");
            if (WorkflowProcesser::generateWorkflow(task, taskOutputDir, taskFileData.defines, config)) {
                logger.info("Workflow文件生成成功");
            } else {
                logger.warning("Workflow文件生成失败");
            }
            
            // 标记任务为已完成
            TaskUtils::markTaskAsCompleted(taskFileData.filePath, task.blockName);
            
            // 添加归档处理逻辑
            if (!task.archiveProperties.empty() || !task.strucId.empty()) {
                logger.info("为任务 " + task.blockName + " 准备归档传递文件...");
                
                // 创建Archive对象
                Archive archive(task, taskFileData);
                
                // 生成归档JSON文件
                if (archive.execute(taskOutputDir, originalFileName)) {
                    logger.info("任务 " + task.blockName + " 的归档传递文件已准备就绪，将在计算完成后由banejs处理。");
                } else {
                    logger.warning("Bane could not prepare archive file for task " + task.blockName + ".");
                }
            }
            
            return;
        }
        
        // 获取几何数据
        GeometryData geomData = GeometryProcessor::getGeometryData(task, taskDir, originalFileName, inputFile);
        
        // 检查几何数据是否有效
        if (!geomData.valid) {
            logger.warning("Bane could not get geometry data for task " + task.blockName + "for now.");
            return;
        }
        
        // 生成脚本文件
        logger.info("为脚本任务 " + task.blockName + " 生成脚本文件...");
        
        bool success = ScriptInputGenerator::createScript(
            task,
            geomData,
            taskOutputDir,
            originalFileName,
            taskFileData.originName,  // 传递源文件名用于占位符替换
            taskFileData.defines,  // 传递define变量映射
            config  // 传递配置映射
        );
        
        if (!success) {
            logger.error("为脚本任务 " + task.blockName + " 生成脚本文件失败。");
            return;
        }
        
        // 处理命令
        if (!task.processCommands.empty() || !task.preProcessCommands.empty() || !task.archiveProperties.empty() || !task.strucId.empty()) {
            logger.info("处理脚本任务 " + task.blockName + " 的命令...");
            cmdProcessor.parseAndWriteCommands(
                task.preProcessCommands,
                task.processCommands,
                taskOutputDir,
                task.blockName,
                PathUtils::getBasename(taskDir),
                originalFileName,
                !task.archiveProperties.empty() || !task.strucId.empty(),
                task.archiveProperties,
                taskFileData.metadata
            );
        }
        
        // 生成 workflow 文件
        logger.info("为脚本任务 " + task.blockName + " 生成workflow文件...");
        if (WorkflowProcesser::generateWorkflow(task, taskOutputDir, taskFileData.defines, config)) {
            logger.info("Workflow文件生成成功");
        } else {
            logger.warning("Workflow文件生成失败");
        }
        
        // 标记任务为已完成
        TaskUtils::markTaskAsCompleted(taskFileData.filePath, task.blockName);
        
        // 添加归档处理逻辑
        if (!task.archiveProperties.empty() || !task.strucId.empty()) {
            logger.info("为任务 " + task.blockName + " 准备归档数据文件...");
            
            // 创建Archive对象
            Archive archive(task, taskFileData);
            
            // 生成归档JSON文件
            if (archive.execute(taskOutputDir, originalFileName)) {
                logger.info("任务 " + task.blockName + " 的归档数据文件已准备就绪，将在计算完成后由banejs处理。");
            } else {
                logger.warning("Bane could not prepare archive data file for task " + task.blockName + ".");
            }
        }
        
        logger.info("脚本任务 " + task.blockName + " 处理完成。");
        logger.display("Bane: Task " + task.blockName + " done.");
        return;
    }
    
    // 如果是Other任务
    if (task.isOtherTask()) {
        logger.info("处理其他程序任务: " + task.blockName);
        
        // 检查依赖任务（如果有source但不是origin）
        std::string infoMessage;
        if (!checkDependencyComplete(taskDir, task, originalFileName, config, infoMessage)) {
            logger.info(infoMessage);
            return;
        }
        
        // 如果不需要生成输入文件，只需处理命令
        if (!task.needsInput()) {
            logger.info("其他程序任务 " + task.blockName + " 不需要生成输入文件。");
            
            // 只处理命令
            if (!task.processCommands.empty() || !task.preProcessCommands.empty() || !task.archiveProperties.empty() || !task.strucId.empty()) {
                logger.info("处理其他程序任务 " + task.blockName + " 的命令...");
                cmdProcessor.parseAndWriteCommands(
                    task.preProcessCommands,
                    task.processCommands,
                    taskOutputDir,
                    task.blockName,
                    PathUtils::getBasename(taskDir),
                    originalFileName,
                    !task.archiveProperties.empty() || !task.strucId.empty(),
                    task.archiveProperties,
                    taskFileData.metadata
                );
            }
            
            // 生成 workflow 文件
            logger.info("为其他程序任务 " + task.blockName + " 生成workflow文件...");
            if (WorkflowProcesser::generateWorkflow(task, taskOutputDir, taskFileData.defines, config)) {
                logger.info("Workflow文件生成成功");
            } else {
                logger.warning("Workflow文件生成失败");
            }
            
            // 标记任务为已完成
            TaskUtils::markTaskAsCompleted(taskFileData.filePath, task.blockName);
            
            // 添加归档处理逻辑
            if (!task.archiveProperties.empty() || !task.strucId.empty()) {
                logger.info("为任务 " + task.blockName + " 准备归档传递文件...");
                
                // 创建Archive对象
                Archive archive(task, taskFileData);
                
                // 生成归档JSON文件
                if (archive.execute(taskOutputDir, originalFileName)) {
                    logger.info("任务 " + task.blockName + " 的归档传递文件已准备就绪，将在计算完成后由banejs处理。");
                } else {
                    logger.warning("Bane could not prepare archive file for task " + task.blockName + ".");
                }
            }
            
            return;
        }
        
        // 获取几何数据
        GeometryData geomData = GeometryProcessor::getGeometryData(task, taskDir, originalFileName, inputFile);
        
        // 检查几何数据是否有效
        if (!geomData.valid) {
            logger.warning("Bane could not get geometry data for task " + task.blockName + "for now.");
            return;
        }
        
        // 生成其他程序输入文件
        logger.info("为其他程序任务 " + task.blockName + " 生成输入文件...");
        
        // 获取其他程序模板路径，优先使用环境变量，然后使用配置文件，最后使用默认值
        std::string otherTemplatesPath = ConfigUtils::getConfigValue("BANETASK_OTHER_TEMPLATES_PATH", config);
        
        bool success = OtherInputGenerator::createInput(
            task,
            geomData,
            taskOutputDir,
            originalFileName,
            otherTemplatesPath,
            taskFileData.defines,  // 传递define变量映射
            config  // 传递配置映射
        );
        
        if (!success) {
            logger.error("为其他程序任务 " + task.blockName + " 生成输入文件失败。");
            return;
        }
        
        // 处理命令
        if (!task.processCommands.empty() || !task.preProcessCommands.empty() || !task.archiveProperties.empty() || !task.strucId.empty()) {
            logger.info("处理其他程序任务 " + task.blockName + " 的命令...");
            cmdProcessor.parseAndWriteCommands(
                task.preProcessCommands,
                task.processCommands,
                taskOutputDir,
                task.blockName,
                PathUtils::getBasename(taskDir),
                originalFileName,
                !task.archiveProperties.empty() || !task.strucId.empty(),
                task.archiveProperties
            );
        }
        
        // 生成 workflow 文件
        logger.info("为其他程序任务 " + task.blockName + " 生成workflow文件...");
        if (WorkflowProcesser::generateWorkflow(task, taskOutputDir, taskFileData.defines, config)) {
            logger.info("Workflow文件生成成功");
        } else {
            logger.warning("Workflow文件生成失败");
        }
        
        // 标记任务为已完成
        TaskUtils::markTaskAsCompleted(taskFileData.filePath, task.blockName);
        
        // 添加归档处理逻辑
        if (!task.archiveProperties.empty() || !task.strucId.empty()) {
            logger.info("为任务 " + task.blockName + " 准备归档数据文件...");
            
            // 创建Archive对象
            Archive archive(task, taskFileData);
            
            // 生成归档JSON文件
            if (archive.execute(taskOutputDir, originalFileName)) {
                logger.info("任务 " + task.blockName + " 的归档数据文件已准备就绪，将在计算完成后由banejs处理。");
            } else {
                logger.warning("Bane could not prepare archive data file for task " + task.blockName + ".");
            }
        }
        
        logger.display("Bane: Task " + task.blockName + " done.");
        return;
    }
    
    // 检查依赖任务（如果有source但不是origin）
    std::string infoMessage;
    if (!checkDependencyComplete(taskDir, task, originalFileName, config, infoMessage)) {
        logger.info(infoMessage);
        return;
    }
    
    // 如果不需要生成输入文件，只需处理命令
    if (!task.needsInput()) {
        logger.info("任务 " + task.blockName + " 不需要生成输入文件。");
        
        // 但仍然需要检查依赖（如果有的话）
        std::string infoMessage;
        if (!checkDependencyComplete(taskDir, task, originalFileName, config, infoMessage)) {
            logger.info(infoMessage);
            return;
        }
        
        // 只处理命令
        if (!task.processCommands.empty() || !task.preProcessCommands.empty() || !task.archiveProperties.empty() || !task.strucId.empty()) {
            logger.info("处理任务 " + task.blockName + " 的命令...");
            cmdProcessor.parseAndWriteCommands(
                task.preProcessCommands,
                task.processCommands,
                taskOutputDir,
                task.blockName,
                PathUtils::getBasename(taskDir),
                originalFileName,
                !task.archiveProperties.empty() || !task.strucId.empty(),
                task.archiveProperties
            );
        }
        
        // 生成 workflow 文件
        logger.info("为任务 " + task.blockName + " 生成workflow文件...");
        if (WorkflowProcesser::generateWorkflow(task, taskOutputDir, taskFileData.defines, config)) {
            logger.info("Workflow文件生成成功");
        } else {
            logger.warning("Workflow文件生成失败");
        }
        
        // 标记任务为已完成
        TaskUtils::markTaskAsCompleted(taskFileData.filePath, task.blockName);
        
        // 添加归档处理逻辑
        if (!task.archiveProperties.empty() || !task.strucId.empty()) {
            logger.info("为任务 " + task.blockName + " 准备归档数据文件...");
            
            // 创建Archive对象
            Archive archive(task, taskFileData);
            
            // 生成归档JSON文件
            if (archive.execute(taskOutputDir, originalFileName)) {
                logger.info("任务 " + task.blockName + " 的归档数据文件已准备就绪，将在计算完成后由banejs处理。");
            } else {
                logger.warning("Bane could not prepare archive data file for task " + task.blockName + ".");
            }
        }
        
        return;
    }
    
    // 获取几何数据
    GeometryData geomData = GeometryProcessor::getGeometryData(task, taskDir, originalFileName, inputFile);
    
    // 检查几何数据是否有效
    if (!geomData.valid) {
        logger.warning("Bane could not get geometry data for task " + task.blockName + "for now.");
        return;
    }
    
    // 生成高斯输入文件
    logger.info("为任务 " + task.blockName + " 生成高斯输入文件...");
    
    // 准备guess相关信息
    std::string guessTaskName = "";
    bool shouldUseGuess = task.useGuess && 
                         !task.source.empty() && 
                         task.source != "origin" && 
                         task.source != "restart";
    
    logger.debug("task.useGuess: " + std::string(task.useGuess ? "true" : "false"));
    logger.debug("task.source: '" + task.source + "'");
    logger.debug("shouldUseGuess: " + std::string(shouldUseGuess ? "true" : "false"));
    
    if (shouldUseGuess) {
        // For multiple dependencies (e.g., "opt,N+1,N-1"), use the first dependency for guess
        if (!task.dependencies.empty()) {
            guessTaskName = task.dependencies[0];
        } else {
            guessTaskName = task.source;
        }
        logger.info("使用波函数初猜，来源任务: " + guessTaskName);
    }
    
    bool success = GaussianInputGenerator::createGjf(
        task,
        geomData,
        taskOutputDir,
        originalFileName,
        shouldUseGuess,
        guessTaskName
    );
    
    if (!success) {
        logger.error("为任务 " + task.blockName + " 生成输入文件失败。"); // 保持ERROR级别，因为如果有几何数据但生成失败是真正的错误
        return;
    }
    
    // 处理命令
    if (!task.processCommands.empty() || !task.preProcessCommands.empty() || !task.archiveProperties.empty() || !task.strucId.empty()) {
        logger.info("处理任务 " + task.blockName + " 的命令...");
        cmdProcessor.parseAndWriteCommands(
            task.preProcessCommands,
            task.processCommands,
            taskOutputDir,
            task.blockName,
            PathUtils::getBasename(taskDir),
            originalFileName,
            !task.archiveProperties.empty() || !task.strucId.empty(),
            task.archiveProperties,
            taskFileData.metadata
        );
    }
    
    // 生成 workflow 文件
    logger.info("为任务 " + task.blockName + " 生成workflow文件...");
    if (WorkflowProcesser::generateWorkflow(task, taskOutputDir, taskFileData.defines, config)) {
        logger.info("Workflow文件生成成功");
    } else {
        logger.warning("Workflow文件生成失败");
    }
    
    // 标记任务为已完成
    TaskUtils::markTaskAsCompleted(taskFileData.filePath, task.blockName);
    
    // 添加归档处理逻辑
    if (!task.archiveProperties.empty() || !task.strucId.empty()) {
        logger.info("为任务 " + task.blockName + " 准备归档数据文件...");
        
        // 创建Archive对象
        Archive archive(task, taskFileData);
        
        // 生成归档JSON文件
        if (archive.execute(taskOutputDir, originalFileName)) {
            logger.info("任务 " + task.blockName + " 的归档数据文件已准备就绪，将在计算完成后由banejs处理。");
        } else {
            logger.warning("Bane could not prepare archive data file for task " + task.blockName + ".");
        }
    }
    
    logger.skip("任务 " + task.blockName + " 处理完成。");
    logger.display("Bane: Task " + task.blockName + " done.");
}

// 处理单个任务文件夹
void processTaskFolder(const std::string& taskFilePath, 
                       CommandProcessor& cmdProcessor) {
    auto& logger = Logger::getInstance();
    logger.info("开始处理任务文件: " + taskFilePath);
    
    // 读取配置文件
    std::map<std::string, std::string> config = ConfigUtils::readConfigFile("banetask.conf");
    
    std::string taskDir = PathUtils::getDirname(taskFilePath);
    std::string taskFileName = PathUtils::getBasename(taskFilePath);
    // 正确删除扩展名：getExtension返回带点的扩展名(例如".bt")
    std::string taskExt = PathUtils::getExtension(taskFileName);
    std::string taskBaseName = StringUtils::replace(taskFileName, taskExt, "");
    
    logger.debug("任务目录: " + taskDir);
    logger.debug("任务文件名: " + taskFileName);
    logger.debug("任务文件扩展名: " + taskExt);
    logger.debug("任务基本名称(无扩展名): " + taskBaseName);
    logger.debug("当前工作目录: " + PathUtils::getCurrentDirectory());
    
    // 解析任务文件
    TaskParser parser;
    TaskFileData taskFileData;
    
    try {
        taskFileData = parser.parseFile(taskFilePath);
        logger.debug("成功解析任务文件，包含 " + std::to_string(taskFileData.tasks.size()) + " 个任务");
    } catch (const std::exception& e) {
        logger.error("解析任务文件失败: " + std::string(e.what()));
        return;
    }
    
    // 查找输入文件
    std::string inputFile = findInputFile(taskDir, taskBaseName);
    if (inputFile.empty()) {
        logger.info("找不到匹配的输入文件 (.com, .gjf, .xyz, .log)，跳过任务文件: " + taskFilePath);
        logger.debug("查找的任务基本名称: " + taskBaseName);
        logger.debug("在目录中查找: " + taskDir);
        
        // 列出目录中的所有文件进行调试
        std::vector<std::string> dirFiles = PathUtils::listFiles(taskDir);
        logger.debug("目录 '" + taskDir + "' 中的文件:");
        for (const auto& file : dirFiles) {
            logger.debug(" - " + file);
        }
        
        return;
    }
    
    logger.debug("找到输入文件: " + inputFile);
    logger.display("Bane: Processing task " + taskFilePath, Logger::ConsoleColor::GREEN);

    // 获取原始文件名（不含路径和扩展名）
    std::string originalFileName = PathUtils::getBasename(inputFile);
    std::string originalFileExt = PathUtils::getExtension(originalFileName);
    originalFileName = StringUtils::replace(originalFileName, originalFileExt, "");
    logger.debug("原始文件名(无扩展名): " + originalFileName);
    
    // 在处理任务前，先过滤掉已完成的任务（避免不必要的处理）
    std::vector<TaskInfo> tasksToProcess;
    for (auto& task : taskFileData.tasks) {
        if (TaskUtils::isTaskCompleted(taskFileData.filePath, task.blockName)) {
            logger.info("任务 " + task.blockName + " 已处理，跳过。");
        } else {
            tasksToProcess.push_back(task);
        }
    }
    
    // 只处理未完成的任务
    for (auto& task : tasksToProcess) {
        processTask(task, taskFileData, taskDir, inputFile, originalFileName, cmdProcessor, config);
    }
    
    logger.info("任务文件处理完成: " + taskFilePath);
    // logger.display("任务文件处理完成: " + taskFilePath, Logger::ConsoleColor::GREEN);
}

// 主程序
int main(int argc, char* argv[]) {
    // 解析命令行参数
    // 读取配置文件
    std::map<std::string, std::string> config = ConfigUtils::readConfigFile("banetask.conf");
    auto& logger = Logger::getInstance();
    std::string searchPath = EnvUtils::get("BANETASK_TASK_PATH", 
                            config.count("BANETASK_TASK_PATH") ? config["BANETASK_TASK_PATH"] : ".");

    // 获取日志路径
    std::string logPath = EnvUtils::get("BANETASK_LOG_PATH", 
                         config.count("BANETASK_LOG_PATH") ? config["BANETASK_LOG_PATH"] : searchPath);
    std::string logFileName = "banetask.log";
    std::string logFilePath = PathUtils::joinPath(logPath, logFileName);
    bool debugMode = false;
    
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        } else if (arg == "-v" || arg == "--version") {
            printVersion();
            return 0;
        } else if (arg == "-l" || arg == "--log") {
            if (i + 1 < argc) {
                logFilePath = argv[++i];  // 用户指定的日志路径优先级最高
            } else {
                logger.displayError("Bane needs a parameter for -l/--log.");
                return 1;
            }
        } else if (arg == "-d" || arg == "--debug") {
            debugMode = true;
        } else if (arg[0] != '-') {
            // 假定是路径
            searchPath = arg;
            
            // 检查路径是否存在
            if (!PathUtils::directoryExists(searchPath) && !PathUtils::fileExists(searchPath)) {
                logger.displayError("Bane could not reach " + searchPath);
                return 1;
            }
        } else {
            logger.displayError("Bane does not know what " + arg + " means.");
            printUsage(argv[0]);
            return 1;
        }
    }
    
    // 初始化日志系统
    Logger::LogLevel fileLogLevel = debugMode ? Logger::LogLevel::DEBUG : Logger::LogLevel::INFO;
    Logger::LogLevel consoleLogLevel = Logger::LogLevel::WARNING;
    
    // 如果是debug模式，同时输出到当前目录的banetask_debug.log
    if (debugMode) {
        std::string debugLogPath = PathUtils::joinPath(PathUtils::getCurrentDirectory(), "banetask_debug.log");
        logger.init(debugLogPath, fileLogLevel, consoleLogLevel);
    } else {
        logger.init(logFilePath, fileLogLevel, consoleLogLevel);
    }
    logger.info("BaneTask 启动");
    
    // 使用ConfigUtils统一获取配置值（优先级：环境变量 > 配置文件 > 默认值）
    std::string scriptsPath = ConfigUtils::getConfigValue("BANETASK_SCRIPTS_PATH", config);
    std::string wfnExamplesPath = ConfigUtils::getConfigValue("BANETASK_WFN_EXAMPLES_PATH", config);
    std::string externalScriptsPath = ConfigUtils::getConfigValue("BANETASK_EXTERNAL_SCRIPTS_PATH", config);
    std::string templatePath = ConfigUtils::getConfigValue("BANETASK_TEMPLATE_PATH", config);
    
    // 创建命令处理器
    CommandProcessor cmdProcessor(scriptsPath, wfnExamplesPath, externalScriptsPath);
    
    std::vector<std::string> taskFiles;
    
    // 检查是否是直接指定的任务文件
    if (PathUtils::fileExists(searchPath) && PathUtils::getExtension(searchPath) == ".bt") {
        taskFiles.push_back(searchPath);
    } else {
        // 搜索任务文件
        logger.info("在 " + searchPath + " 搜索任务文件...");
        logger.display("Bane is now searching for task in " + searchPath);
        taskFiles = findTaskFiles(searchPath);
    }
    
    if (taskFiles.empty()) {
        logger.warning("No task files found.");
        logger.display("Yippee! Bane is going to slack off.", Logger::ConsoleColor::GREEN);
    } else {
        logger.info("找到 " + std::to_string(taskFiles.size()) + " 个任务文件。");
        logger.display("Bane has found " + std::to_string(taskFiles.size()) + " task files.", Logger::ConsoleColor::GREEN);
        
        // 处理每个任务文件
        for (const auto& taskFile : taskFiles) {
            processTaskFolder(taskFile, cmdProcessor);
        }
    }
    
    // 关闭日志
    logger.info("BaneTask 结束");
    logger.close();
    Logger::reset();
    
    return 0;
} 