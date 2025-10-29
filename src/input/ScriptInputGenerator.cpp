#include "input/ScriptInputGenerator.h"
#include "input/BaseInputGenerator.h"
#include "core/CommandProcessor.h"
#include "utils/StringUtils.h"
#include "utils/PathUtils.h"
#include "utils/EnvUtils.h"
#include "Logger.h"
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <sys/stat.h>

bool ScriptInputGenerator::createScript(
    const TaskInfo& task,
    const GeometryData& geomData,
    const std::string& outputDir,
    const std::string& originalFileName,
    const std::string& originName,
    const std::map<std::string, std::string>& defines,
    const std::map<std::string, std::string>& config
) {
    auto& logger = Logger::getInstance();
    logger.debug("开始生成脚本文件...");
    
    try {
        // 确保输出目录存在
        PathUtils::createDirectory(outputDir, true);
        
        // 创建脚本内容：将 %keywords 和 %extrakeywords 拼接
        std::stringstream scriptContent;
        
        // 默认添加 #!
        scriptContent << "#!";
        
        // 如果 %keywords 不为空，直接拼接
        if (!task.keywords.empty()) {
            scriptContent << task.keywords;
        } else {
            // 如果 %keywords 为空，拼接 /bin/bash
            scriptContent << "/bin/bash";
        }
        
        scriptContent << "\n";
        
        // 添加 %extrakeywords 内容
        if (!task.extraKeywords.empty()) {
            scriptContent << task.extraKeywords;
        }
        
        std::string scriptText = scriptContent.str();
        
        // 替换占位符
        std::string processedScript = BaseInputGenerator::replaceParameters(
            scriptText,
            std::map<std::string, std::string>(), // 空参数映射，因为脚本中可能包含自定义占位符
            "", // 不需要xyz文件
            0,  // 不需要电荷
            0,  // 不需要自旋多重度
            nullptr // 不需要几何数据
        );
        
        // 应用CommandProcessor的占位符替换
        std::string rootName = PathUtils::getBasename(originalFileName);
        std::string taskName = task.blockName;
        
        processedScript = CommandProcessor::substitutePlaceholdersStatic(
            processedScript, taskName, rootName, originName);
        
        // 应用变量替换
        for (const auto& [key, value] : defines) {
            std::string placeholder = "[" + key + "]";
            processedScript = StringUtils::replace(processedScript, placeholder, value);
        }
        
        // 生成脚本文件名
        std::string baseName = task.blockName + "_" + originalFileName;
        std::string scriptFileName = baseName + ".sh";
        std::string scriptFilePath = PathUtils::joinPath(outputDir, scriptFileName);
        
        // 写入脚本文件
        std::ofstream outFile(scriptFilePath);
        if (!outFile.is_open()) {
            logger.error("无法创建脚本文件: " + scriptFilePath);
            return false;
        }
        
        outFile << processedScript;
        outFile.close();
        
        // 添加可执行权限
        if (chmod(scriptFilePath.c_str(), 0755) != 0) {
            logger.warning("无法为脚本文件添加可执行权限: " + scriptFilePath);
        } else {
            logger.debug("已为脚本文件添加可执行权限: " + scriptFilePath);
        }
        
        logger.info("脚本文件已生成: " + scriptFilePath);
        
        // 记录脚本任务路径
        recordScriptTaskPath(outputDir);
        
        return true;
        
    } catch (const std::exception& e) {
        logger.error("生成脚本文件时发生异常: " + std::string(e.what()));
        return false;
    }
}

void ScriptInputGenerator::recordScriptTaskPath(const std::string& taskPath) {
    auto& logger = Logger::getInstance();
    
    try {
        std::string recordFile = PathUtils::joinPath(taskPath, ".other_task");
        std::ofstream file(recordFile);
        if (file.is_open()) {
            file << "PROGRAM=script" << std::endl;
            file.close();
            logger.debug("已记录脚本任务路径: " + recordFile);
        }
    } catch (const std::exception& e) {
        logger.warning("无法记录脚本任务路径: " + std::string(e.what()));
    }
}