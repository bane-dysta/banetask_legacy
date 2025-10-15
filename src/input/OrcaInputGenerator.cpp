#include "input/OrcaInputGenerator.h"
#include "utils/StringUtils.h"
#include "utils/PathUtils.h"
#include "utils/EnvUtils.h"
#include "Logger.h"
#include <fstream>
#include <sstream>
#include <regex>
#include <cstdlib>

bool OrcaInputGenerator::createInput(
    const TaskInfo& task,
    const GeometryData& geomData,
    const std::string& outputDir,
    const std::string& originalFileName,
    const std::string& templatesDir
) {
    auto& logger = Logger::getInstance();
    logger.debug("开始生成ORCA输入文件...");
    
    try {
        // 确保输出目录存在
        PathUtils::createDirectory(outputDir, true);
        
        // 解析关键词，获取任务类型和其他参数
        std::map<std::string, std::string> params = BaseInputGenerator::parseKeywords(task.keywords);
        
        // 确保关键参数存在
        if (params.find("job") == params.end()) {
            logger.error("ORCA任务缺少job参数 (例如: job=sp)");
            return false;
        }
        
        // 使用传入的模板目录
        logger.debug("使用ORCA模板目录: " + templatesDir);
        
        // 加载模板和默认值
        std::string templateContent;
        std::map<std::string, std::string> defaultParams;
        if (!BaseInputGenerator::loadTemplate(params["job"], templatesDir, templateContent, defaultParams)) {
            logger.error("无法加载ORCA模板文件: " + params["job"]);
            return false;
        }
        
        // 将默认参数合并到用户参数中（只添加用户未指定的参数）
        for (const auto& [key, value] : defaultParams) {
            if (params.find(key) == params.end()) {
                logger.debug("使用默认参数: " + key + "=" + value);
                params[key] = value;
            }
        }
        
        // 创建XYZ文件
        std::string baseName = task.blockName + "_" + originalFileName;
        std::string xyzFile = BaseInputGenerator::createXyzFile(geomData, outputDir, baseName, 
            "charge=" + std::to_string(geomData.charge) + " spin=" + std::to_string(geomData.spinMultiplicity));
        
        // 替换模板中的参数
        std::string inputContent = BaseInputGenerator::replaceParameters(
            templateContent, 
            params, 
            xyzFile, 
            geomData.charge, 
            geomData.spinMultiplicity
        );
        
        // 写入ORCA输入文件
        std::string inputFilePath = PathUtils::joinPath(outputDir, baseName + ".inp");
        std::ofstream inputFile(inputFilePath);
        if (!inputFile.is_open()) {
            logger.error("无法创建ORCA输入文件: " + inputFilePath);
            return false;
        }
        
        inputFile << inputContent;
        inputFile.close();
        
        logger.info("生成ORCA输入文件: " + inputFilePath);
        
        // 记录ORCA任务路径
        recordOrcaTaskPath(outputDir, params);
        
        return true;
    } catch (const std::exception& e) {
        logger.error("生成ORCA输入文件时发生异常: " + std::string(e.what()));
        return false;
    }
}


void OrcaInputGenerator::recordOrcaTaskPath(const std::string& taskPath, const std::map<std::string, std::string>& params) {
    auto& logger = Logger::getInstance();
    
    try {
        std::string recordFile = PathUtils::joinPath(taskPath, ".other_task");
        std::ofstream file(recordFile);
        if (file.is_open()) {
            // ORCA固定写入PROGRAM=orca
            file << "PROGRAM=orca" << std::endl;
            
            // 有哪个参数写哪个，不固定格式
            if (params.find("nprocs") != params.end()) {
                file << "NPROC=" << params.at("nprocs") << std::endl;
            }
            if (params.find("memory") != params.end()) {
                file << "MEM=" << params.at("memory") << std::endl;
            }
            if (params.find("maxcore") != params.end()) {
                file << "MAXCORE=" << params.at("maxcore") << std::endl;
            }
            
            file.close();
            logger.debug("已记录ORCA任务信息到: " + recordFile);
        }
    } catch (const std::exception& e) {
        logger.warning("无法记录ORCA任务信息: " + std::string(e.what()));
    }
} 