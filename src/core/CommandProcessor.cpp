#include "core/CommandProcessor.h"
#include "core/WorkflowProcesser.h"
#include "Logger.h"
#include "utils/StringUtils.h"
#include "utils/PathUtils.h"
#include "utils/ConfigUtils.h"
#include "utils/EnvUtils.h"
#include <fstream>
#include <sstream>
#include <sys/stat.h> // For chmod
#include <algorithm>  // For transform and tolower

CommandProcessor::CommandProcessor(std::string scriptsPath, std::string wfnExamplesPath, std::string externalScriptsPath)
    : scriptsPath_(std::move(scriptsPath)),
      wfnExamplesPath_(std::move(wfnExamplesPath)),
      externalScriptsPath_(std::move(externalScriptsPath))
{
    // Initialize the command dispatch table
    // Using lambdas to capture 'this' if member variables are needed inside parsers,
    // or bind if they are static/free functions. Here, parsers mostly just need paths.
    commandDispatch_["scripts"] = [this](const std::string& c){ return parseScripts(c); };
    commandDispatch_["multiwfn"] = [this](const std::string& c){ return parseMultiwfn(c); };
    commandDispatch_["Multiwfn"] = [this](const std::string& c){ return parseMultiwfn(c); };
    commandDispatch_["copy"] = [this](const std::string& c){ return parseCopy(c); };
    commandDispatch_["banewfn"] = [this](const std::string& c){ return parseBanewfn(c); };
    commandDispatch_["analysis"] = [this](const std::string& c){ return parseAnalysis(c); };
    commandDispatch_["results"] = [this](const std::string& c){ return parseResult(c); };
    commandDispatch_["result"] = [this](const std::string& c){ return parseResult(c); };
    commandDispatch_["benv"] = [this](const std::string& c){ return parseBenv(c); };
    // defaultHandler is called when no key matches
}

std::string CommandProcessor::substitutePlaceholders(const std::string& command,
                                                   const std::string& taskName,
                                                   const std::string& rootName,
                                                   const std::string& originName) {
    return substitutePlaceholdersStatic(command, taskName, rootName, originName);
}

std::string CommandProcessor::substitutePlaceholdersStatic(const std::string& text,
                                                          const std::string& taskName,
                                                          const std::string& rootName,
                                                          const std::string& originName) {
    std::string result = text;
    // Derive inputname from taskName and originName
    std::string inputName = taskName + "_" + originName;

    result = StringUtils::replace(result, "[rootname]", rootName);
    result = StringUtils::replace(result, "[taskname]", taskName);
    result = StringUtils::replace(result, "[inputname]", inputName);
    result = StringUtils::replace(result, "[originname]", originName);
    return result;
}

std::vector<std::string> CommandProcessor::handleCommand(const std::string& command,
                                                       const std::string& taskName,
                                                       const std::string& rootName,
                                                       const std::string& originName) {
    std::string processedCommand = StringUtils::strip(command);
    
    // 如果命令为空，返回空列表
    if (processedCommand.empty()) {
        return {};
    }
    
    // 查找第一个空白字符位置，分离key和content
    size_t firstSpacePos = processedCommand.find_first_of(" \t");
    
    // 如果存在空格（格式为"key content"）
    if (firstSpacePos != std::string::npos) {
        std::string key = StringUtils::strip(processedCommand.substr(0, firstSpacePos));
        std::string content = StringUtils::strip(processedCommand.substr(firstSpacePos + 1));
        
        auto it = commandDispatch_.find(key);
        if (it != commandDispatch_.end()) {
            // 找到特定处理程序，用content调用它
            std::vector<std::string> generatedCmds = it->second(content);
            // 替换生成命令中的占位符
            for (auto& cmd : generatedCmds) {
                cmd = substitutePlaceholders(cmd, taskName, rootName, originName);
            }
            return generatedCmds;
        } else {
            std::vector<std::string> defaultCmds = defaultHandler(processedCommand);
            // 替换默认命令中的占位符
            for (auto& cmd : defaultCmds) {
                cmd = substitutePlaceholders(cmd, taskName, rootName, originName);
            }
            return defaultCmds;
        }
    } else {
        // 没有空格，可能是单个命令
        auto it = commandDispatch_.find(processedCommand);
        if (it != commandDispatch_.end()) {
            // 找到特定处理程序，用空内容调用它
            std::vector<std::string> generatedCmds = it->second("");
            // 替换生成命令中的占位符
            for (auto& cmd : generatedCmds) {
                cmd = substitutePlaceholders(cmd, taskName, rootName, originName);
            }
            return generatedCmds;
        }
    }

    // 如果没有找到特定处理程序，使用默认处理程序
    std::vector<std::string> defaultCmds = defaultHandler(processedCommand);
    // 替换默认命令中的占位符
    for (auto& cmd : defaultCmds) {
        cmd = substitutePlaceholders(cmd, taskName, rootName, originName);
    }
    return defaultCmds;
}

void CommandProcessor::parseAndWriteCommands(const std::vector<std::string>& preCommands,
                                           const std::vector<std::string>& postCommands,
                                           const std::string& outputDir,
                                           const std::string& taskName,
                                           const std::string& rootName,
                                           const std::string& originName,
                                           bool hasArchive,
                                           const std::vector<std::string>& archiveProperties,
                                           const std::map<std::string, std::string>& headerVariables)
{
     if (!PathUtils::directoryExists(outputDir)) {
        if (!PathUtils::createDirectory(outputDir, true)) {
             Logger::getInstance().error("Failed to create output directory for command scripts: " + outputDir);
             return;
         }
     }

    std::vector<std::string> processedPreCmds;
    for (const auto& rawCmd : preCommands) {
        auto cmds = handleCommand(rawCmd, taskName, rootName, originName);
        processedPreCmds.insert(processedPreCmds.end(), cmds.begin(), cmds.end());
    }

    std::vector<std::string> processedPostCmds;
    for (const auto& rawCmd : postCommands) {
        auto cmds = handleCommand(rawCmd, taskName, rootName, originName);
        processedPostCmds.insert(processedPostCmds.end(), cmds.begin(), cmds.end());
    }
    
    // 检查归档属性，决定添加什么样的归档命令
    if (hasArchive && !archiveProperties.empty()) {
        // 检查是否包含soc属性
        bool hasSoc = false;
        bool hasOtherArchive = false;
        for (const auto& prop : archiveProperties) {
            if (prop == "soc") {
                hasSoc = true;
            } else {
                hasOtherArchive = true;
            }
        }
        
        // 如果有soc属性，添加soc命令
        if (hasSoc) {
            std::string inputName = taskName + "_" + originName;
            processedPostCmds.push_back("# 执行SOC归档");
            std::string socCmd = "banejs --soc \"" + inputName + ".log\"";
            processedPostCmds.push_back(socCmd);
        }
        
        // 如果有其他归档属性，添加常规归档命令
        if (hasOtherArchive) {
            processedPostCmds.push_back("# 创建归档目录");
            processedPostCmds.push_back("mkdir -p ../Results/Archive");
            
            // 构建归档命令，替换占位符
            std::string archiveCmd = "banejs --archive " + taskName + "_archive.json -p ../Results/Archive " + taskName + "_" + originName + ".json --shortcut";
            processedPostCmds.push_back("# 执行归档");
            processedPostCmds.push_back(archiveCmd);
        }
    }
    
    // 检查autorun配置
    auto autorunIt = headerVariables.find("autorun");
    if (autorunIt != headerVariables.end()) {
        std::string autorunValue = StringUtils::strip(autorunIt->second);
        std::transform(autorunValue.begin(), autorunValue.end(), autorunValue.begin(),
                     [](unsigned char c){ return std::tolower(c); });
        
        if (autorunValue == "true") {
            // 构建运行脚本命令
            std::string runScriptPath = PathUtils::joinPath(scriptsPath_, "run.sh");
            
            // 检查run.sh文件是否存在
            if (PathUtils::fileExists(runScriptPath)) {
                processedPostCmds.push_back("# 执行autorun脚本");
                std::string autorunCmd = "bash " + runScriptPath + " --path ..";
                processedPostCmds.push_back(autorunCmd);
                Logger::getInstance().debug("添加autorun命令: " + autorunCmd);
            } else {
                Logger::getInstance().warning("autorun=true但run.sh文件不存在: " + runScriptPath);
            }
        }
    }

    if (!processedPreCmds.empty()) {
        std::string preCmdPath = PathUtils::joinPath(outputDir, "pre_comd");
        if(!writeScriptFile(processedPreCmds, preCmdPath, "Pre-command", taskName, rootName, originName)){
             Logger::getInstance().error("Error writing pre-command script: " + preCmdPath);
        } else {
            Logger::getInstance().info("Pre-commands written to: " + preCmdPath);
            // Make executable (Linux/macOS) - consider cross-platform solution later
            #ifndef _WIN32
             chmod(preCmdPath.c_str(), 0755); // rwxr-xr-x
            #endif
        }
    }

    if (!processedPostCmds.empty()) {
        std::string postCmdPath = PathUtils::joinPath(outputDir, "comd");
         if(!writeScriptFile(processedPostCmds, postCmdPath, "Post-command", taskName, rootName, originName)){
              Logger::getInstance().error("Error writing post-command script: " + postCmdPath);
         } else {
             Logger::getInstance().info("Post-commands written to: " + postCmdPath);
             // Make executable (Linux/macOS)
            #ifndef _WIN32
             chmod(postCmdPath.c_str(), 0755); // rwxr-xr-x
            #endif
         }
    }
}

bool CommandProcessor::writeScriptFile(const std::vector<std::string>& commands,
                                      const std::string& outputFilePath,
                                      const std::string& scriptType,
                                      const std::string& taskName,
                                      const std::string& rootName,
                                      const std::string& originName)
{
    std::ofstream outfile(outputFilePath);
    if (!outfile.is_open()) {
        return false;
    }

    outfile << "#!/bin/bash\n"; // Shebang for bash script
    outfile << "# " << scriptType << " script generated by BaneTask\n\n";

    // Write environment variables
    outfile << "export tasker_scripts=\"" << scriptsPath_ << "\"\n";
    outfile << "export wfn_examples=\"" << wfnExamplesPath_ << "\"\n";
    
    // source external目录下的env.sh
    outfile << "# 加载外部程序环境变量\n";
    outfile << "source \"" << externalScriptsPath_ << "/env.sh\"\n";
    
    // 添加任务相关的环境变量（适用于Pre-command和Post-command）
    if (!taskName.empty()) {
        std::string inputName = taskName + "_" + originName;
        outfile << "\n# 任务相关环境变量\n";
        outfile << "export BANETASK_TASKNAME=\"" << taskName << "\"\n";
        outfile << "export BANETASK_ORIGINNAME=\"" << originName << "\"\n";
        outfile << "export BANETASK_INPUTNAME=\"" << inputName << "\"\n";
    }
    
    outfile << "\n";

    // Write processed commands
    for (const auto& line : commands) {
        outfile << line << "\n";
    }

    outfile.close();
    return true;
}

// --- Individual Command Parsers Implementation ---

std::vector<std::string> CommandProcessor::parseScripts(const std::string& content) {
    std::vector<std::string> commands;
    
    // 处理单个脚本名称或带参数的脚本
    std::vector<std::string> parts = StringUtils::split(content, ' ');
    std::string scriptName = StringUtils::strip(parts[0]);
    if (scriptName.empty()) return commands;
    
    std::string command = "bash \"$tasker_scripts/" + scriptName + ".sh\""; // 使用变量

    if (parts.size() > 1) {
        command += " ";
        for (size_t i = 1; i < parts.size(); ++i) {
            command += StringUtils::strip(parts[i]) + (i == parts.size() - 1 ? "" : " ");
        }
    }
    commands.push_back(command);
    
    return commands;
}

std::vector<std::string> CommandProcessor::parseMultiwfn(const std::string& content) {
    std::vector<std::string> commands;
    
    // 处理单个multiwfn命令
    std::string trimmedContent = StringUtils::strip(content);
    if (trimmedContent.empty()) return commands;
    
    // 使用空格分割参数
    std::vector<std::string> parts = StringUtils::split(trimmedContent, ' ');
    if (parts.size() < 2) {
        Logger::getInstance().warning("无效的multiwfn格式（需要至少两个参数）: " + trimmedContent);
        return commands;
    }
    
    // 提取输入文件和模板名称
    std::string inputFile = StringUtils::strip(parts[0]);
    std::string templateName = StringUtils::strip(parts[1]);
    
    // 提取额外参数（如果有）
    std::vector<std::string> extraArgs;
    for (size_t i = 2; i < parts.size(); ++i) {
        extraArgs.push_back(StringUtils::strip(parts[i]));
    }
    
    if (templateName.empty() || inputFile.empty()) {
        Logger::getInstance().warning("无效的multiwfn格式（模板或输入为空）: " + content);
        return commands;
    }
    
    // 1. 复制模板
    commands.push_back("cp \"$wfn_examples/" + templateName + ".txt\" \"./" + templateName + ".txt\"");
    
    // 2. 构建Multiwfn命令
    std::string multiwfnCmd = "Multiwfn \"./" + inputFile + "\" < \"" + templateName + ".txt\"";
    
    // 添加额外参数
    if (!extraArgs.empty()) {
        multiwfnCmd += " ";
        for (size_t i = 0; i < extraArgs.size(); ++i) {
            multiwfnCmd += extraArgs[i] + (i == extraArgs.size() - 1 ? "" : " ");
        }
    }
    
    // 添加输出重定向
    multiwfnCmd += " > \"mw_" + templateName + "_out.txt\"";
    commands.push_back(multiwfnCmd);
    
    return commands;
}

std::vector<std::string> CommandProcessor::parseCopy(const std::string& content) {
    std::vector<std::string> commands;
    
    // 处理复制命令，支持通配符模式
    std::string trimmedContent = StringUtils::strip(content);
    if (trimmedContent.empty()) return commands;
    
    // 使用空格分割参数
    std::vector<std::string> parts = StringUtils::split(trimmedContent, ' ');
    if (parts.size() < 2) {
        Logger::getInstance().warning("无效的复制格式（需要source target）: " + content);
        return commands;
    }
    
    std::string source = StringUtils::strip(parts[0]);
    std::string target = StringUtils::strip(parts[1]);

    // 如果source不包含通配符，添加*前缀
    if (source.find('*') == std::string::npos && source.find('?') == std::string::npos) {
        source = "*." + source;
    }

    // 使用cp -r处理文件和目录
    commands.push_back("cp -r " + source + " \"" + target + "\"");
    
    return commands;
}

std::vector<std::string> CommandProcessor::parseBanewfn(const std::string& content) {
    std::vector<std::string> commands;
    
    // 处理banewfn命令，需要两个参数
    std::string trimmedContent = StringUtils::strip(content);
    if (trimmedContent.empty()) return commands;
    
    std::vector<std::string> parts = StringUtils::split(trimmedContent, ' ');
    if (parts.size() != 2) {
        Logger::getInstance().warning("banewfn command needs two parameters FILE FCHKFILE, skip: " + content);
        return commands;
    }
    
    std::string file = StringUtils::strip(parts[0]);
    std::string fchkFile = StringUtils::strip(parts[1]);
    
    if (file.empty() || fchkFile.empty()) {
        Logger::getInstance().warning("banewfn command parameters cannot be empty, skip: " + content);
        return commands;
    }
    
    // 生成bash逻辑：检查文件是否在当前目录
    commands.push_back("if [ -f \"" + file + "\" ]; then");
    commands.push_back("    banewfn \"" + file + "\" \"" + fchkFile + "\" -c ${CORES} -n -e \"-set ${MULTIWFN_PATH}/settings.ini\"");
    commands.push_back("else");
    commands.push_back("    banewfn \"$BANETASK_BANEWFN_PATH/" + file + "\" \"" + fchkFile + "\" -c ${CORES} -n -e \"-set ${MULTIWFN_PATH}/settings.ini\"");
    commands.push_back("fi");
    
    return commands;
}

std::vector<std::string> CommandProcessor::parseAnalysis(const std::string& content) {
    std::vector<std::string> commands;
    
    // 处理单个分析命令
    std::string trimmedContent = StringUtils::strip(content);
    if (trimmedContent.empty()) return commands;
    
    std::vector<std::string> parts = StringUtils::split(trimmedContent, ' ');
    std::string analysisType = StringUtils::strip(parts[0]);
    
    if (analysisType == "td") {
        std::string cmd = "banedata -td";
        if (parts.size() > 1) {
            std::string arg = StringUtils::strip(parts[1]);
            if (arg == "2" || arg == "3") {
                cmd += " " + arg;
            }
        }
        commands.push_back(cmd);
    } else if (analysisType == "nimag") {
        commands.push_back("nimag_val=$(banedata -i)"); // 存储结果到变量
        commands.push_back("if [ \"$nimag_val\" -ne 1 ]; then"); // 检查变量
        commands.push_back("    echo '########################################'");
        commands.push_back("    echo \"警告: 检测到虚频！(数量: $nimag_val)\"");
        commands.push_back("    echo '########################################'");
        commands.push_back("    banedata -x freq");
        commands.push_back("fi");
    } else if (analysisType == "geom") {
        commands.push_back("log_file=$(ls -t *.log | head -1)"); // 查找最新的日志文件
        commands.push_back("if [ -z \"$log_file\" ]; then echo '错误: 未找到用于几何分析的日志文件。'; exit 1; fi");
        commands.push_back("banedata -x \"$log_file\""); // 提取几何
        commands.push_back("temp_cm=$(banedata -cm \"$log_file\")"); // 获取电荷/自旋多重度
        commands.push_back("awk -v cm=\"$temp_cm\" 'NR==2{$0=cm} {print}' \"${log_file%.log}.gjf\" > tmp_gjf && mv tmp_gjf \"${log_file%.log}.gjf\"");
    } else if (analysisType == "soc") {
        commands.push_back("soc soc.log"); // 假设soc.log是标准名称
    } else if (analysisType == "scan") {
        commands.push_back("baneplot -sc");
    } else if (analysisType == "irc") {
        commands.push_back("baneplot -i");
    } else {
        Logger::getInstance().warning("未知的分析类型: " + analysisType);
    }
    
    return commands;
}

std::vector<std::string> CommandProcessor::parseResult(const std::string& content) {
    std::vector<std::string> commands;

    std::string trimmedContent = StringUtils::strip(content);
    if (trimmedContent.empty()) {
        Logger::getInstance().warning("result命令需要至少一个参数用于复制。");
        return commands;
    }

    commands.push_back("mkdir -p ../Results/[inputname]");

    std::vector<std::string> parts = StringUtils::split(trimmedContent, ' ');
    for (const auto& part : parts) {
        std::string source = StringUtils::strip(part);
        if (source.empty()) {
            continue;
        }
        commands.push_back("cp -r " + source + " \"../Results/[inputname]/\"");
    }

    return commands;
}

std::vector<std::string> CommandProcessor::parseBenv(const std::string& content) {
    std::vector<std::string> commands;
    
    std::string trimmedContent = StringUtils::strip(content);
    if (trimmedContent.empty()) {
        Logger::getInstance().warning("benv命令需要指定环境配置文件名称");
        return commands;
    }
    
    // 第一个参数是环境配置文件名称
    std::vector<std::string> parts = StringUtils::split(trimmedContent, ' ');
    std::string envName = StringUtils::strip(parts[0]);
    
    // 获取环境配置文件路径
    std::map<std::string, std::string> config = ConfigUtils::readConfigFile("banetask.conf");
    std::string envConfPath = ConfigUtils::getConfigValue("BANETASK_ENVCONF_PATH", config);
    
    // 如果路径包含波浪号，需要展开
    if (!envConfPath.empty() && envConfPath[0] == '~') {
        std::string homeDir = EnvUtils::getHomeDir();
        if (!homeDir.empty()) {
            envConfPath = PathUtils::joinPath(homeDir, envConfPath.substr(1));
        }
    }
    
    // 构建配置文件路径
    std::string configFile = PathUtils::joinPath(envConfPath, envName + ".conf");
    
    Logger::getInstance().debug("查找环境配置文件: " + configFile);
    
    // 使用 WorkflowProcesser::parseConfFile 解析配置文件（支持多行值）
    std::map<std::string, std::string> envConfig = WorkflowProcesser::parseConfFile(configFile);
    
    // 获取ENV_SETUP的内容
    if (envConfig.count("ENV_SETUP") == 0) {
        Logger::getInstance().warning("环境配置文件中未找到ENV_SETUP设置: " + configFile);
        return commands;
    }
    
    std::string envSetup = envConfig.at("ENV_SETUP");
    
    // 去掉首尾的单引号或双引号
    if ((envSetup.front() == '\'' && envSetup.back() == '\'') ||
        (envSetup.front() == '"' && envSetup.back() == '"')) {
        envSetup = envSetup.substr(1, envSetup.length() - 2);
    }
    
    // 将ENV_SETUP的内容添加到命令列表
    std::vector<std::string> envLines = StringUtils::split(envSetup, ';');
    for (const auto& line : envLines) {
        std::string trimmedLine = StringUtils::strip(line);
        if (!trimmedLine.empty()) {
            commands.push_back(trimmedLine);
        }
    }
    
    return commands;
}

std::vector<std::string> CommandProcessor::defaultHandler(const std::string& command) {
     std::string trimmedCommand = StringUtils::strip(command);
     // Handle quoted commands (remove surrounding quotes)
     if ((trimmedCommand.front() == '"' && trimmedCommand.back() == '"') ||
         (trimmedCommand.front() == '\'' && trimmedCommand.back() == '\'')) {
         return {trimmedCommand.substr(1, trimmedCommand.length() - 2)};
     }
     // Otherwise, return the command as is (potentially for direct execution)
     return {trimmedCommand};
 }
