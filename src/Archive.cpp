#include "Archive.h"
#include "utils/StringUtils.h"
#include "utils/PathUtils.h"
#include "Logger.h"
#include <fstream>
#include <sstream>
#include <regex>
#include <cstdlib>
#include <set>
#include <algorithm>  // 添加 transform 和 tolower 的支持

Archive::Archive(const TaskInfo& taskInfo, const TaskFileData& taskFileData)
    : taskInfo(taskInfo), taskFileData(taskFileData) {
    // 初始化归档数据
    archiveData.taskName = taskInfo.blockName;
    archiveData.strucId = taskInfo.strucId;
    archiveData.archiveProperties = taskInfo.archiveProperties;
    
    // 添加关键词信息
    archiveData.keywords = taskInfo.keywords;
    archiveData.extraKeywords = taskInfo.extraKeywords;
}

Archive::~Archive() {
    // 析构函数，目前不需要特殊处理
}

bool Archive::collectArchiveInfo(const std::string& outputDir, const std::string& originalFileName) {
    auto& logger = Logger::getInstance();
    
    try {
        // 设置任务路径
        archiveData.taskPath = PathUtils::getAbsolutePath(outputDir);
        
        // 设置日志文件路径 - 只记录路径，不检查文件存在性
        std::string logFileName = taskInfo.blockName + "_" + originalFileName + ".log";
        std::string logFileRelativePath = PathUtils::joinPath(outputDir, logFileName);
        // 将日志文件路径也转换为绝对路径，确保在任何环境下都能正确访问
        archiveData.logFilePath = PathUtils::getAbsolutePath(logFileRelativePath);
        
        // 读取任务文件内容
        std::string fileContent;
        if (!PathUtils::readFileToString(taskFileData.filePath, fileContent)) {
            logger.error("归档失败：无法读取任务文件: " + taskFileData.filePath);
            return false;
        }
        
        // 提取YAML变量
        archiveData.headerVariables = extractHeaderVariables(fileContent);
        
        // 根据关键词自动添加归档属性
        parseKeywordsForArchiveProperties();
        
        logger.debug("成功收集归档信息：" + taskInfo.blockName);
        return true;
    } catch (const std::exception& e) {
        logger.error("收集归档信息时发生异常: " + std::string(e.what()));
        return false;
    }
}

std::map<std::string, std::string> Archive::extractHeaderVariables(const std::string& fileContent) {
    std::map<std::string, std::string> variables;
    std::istringstream iss(fileContent);
    std::string line;
    
    // YAML变量通常位于文件的开头，以"---"开始或直接以键值对开始
    // 以"..."或第一个非注释、非空、非键值对行结束（比如$开头的任务标记）
    bool inYamlBlock = false;
    bool foundYamlStart = false;
    
    while (std::getline(iss, line)) {
        line = StringUtils::strip(line);
        
        // 跳过空行和注释
        if (line.empty() || StringUtils::startsWith(line, "#")) {
            continue;
        }
        
        // 检查YAML头部开始
        if (line == "---") {
            inYamlBlock = true;
            foundYamlStart = true;
            continue;
        }
        
        // 如果没有找到"---"标记，判断是否是键值对（这可能是直接开始的YAML）
        if (!foundYamlStart && !inYamlBlock) {
            size_t colonPos = line.find(':');
            if (colonPos != std::string::npos) {
                // 看起来是一个键值对，我们认为这是YAML块的一部分
                inYamlBlock = true;
            }
        }
        
        // 检查YAML头部结束
        if (line == "..." || StringUtils::startsWith(line, "$")) {
            break;
        }
        
        // 解析当前行是否为键值对
        size_t colonPos = line.find(':');
        if (colonPos != std::string::npos) {
            std::string key = StringUtils::strip(line.substr(0, colonPos));
            std::string value = StringUtils::strip(line.substr(colonPos + 1));
            
            // 移除行尾注释
            size_t commentPos = value.find('#');
            if (commentPos != std::string::npos) {
                value = StringUtils::strip(value.substr(0, commentPos));
            }
            
            // 跳过define部分和空键
            if (!key.empty() && key != "define") {
                variables[key] = value;
            }
        } else if (inYamlBlock) {
            // 如果在YAML块中遇到非键值对行且不是已知的分隔符，
            // 这可能表示YAML块结束
            if (!StringUtils::startsWith(line, "-")) {  // 忽略列表项
                break;
            }
        }
    }
    
    return variables;
}

std::string Archive::serializeToJson() {
    std::ostringstream json;
    
    // 开始JSON对象
    json << "{\n";
    
    // 添加任务名称
    json << "  \"taskName\": \"" << StringUtils::escapeJson(archiveData.taskName) << "\",\n";
    
    // 添加结构ID
    json << "  \"strucId\": \"" << StringUtils::escapeJson(archiveData.strucId) << "\",\n";
    
    // 添加任务路径
    json << "  \"taskPath\": \"" << StringUtils::escapeJson(archiveData.taskPath) << "\",\n";
    
    // 添加日志文件路径
    json << "  \"logFilePath\": \"" << StringUtils::escapeJson(archiveData.logFilePath) << "\",\n";
    
    // 添加计算关键词
    json << "  \"keywords\": \"" << StringUtils::escapeJson(archiveData.keywords) << "\",\n";
    
    // 添加额外关键词
    json << "  \"extraKeywords\": \"" << StringUtils::escapeJson(archiveData.extraKeywords) << "\",\n";
    
    // 添加YAML头部变量
    json << "  \"headerVariables\": {\n";
    size_t varCount = 0;
    for (const auto& [key, value] : archiveData.headerVariables) {
        json << "    \"" << StringUtils::escapeJson(key) << "\": \"" 
             << StringUtils::escapeJson(value) << "\"";
        
        if (++varCount < archiveData.headerVariables.size()) {
            json << ",";
        }
        json << "\n";
    }
    json << "  },\n";
    
    // 添加归档属性
    json << "  \"archiveProperties\": [";
    for (size_t i = 0; i < archiveData.archiveProperties.size(); ++i) {
        if (i > 0) json << ", ";
        json << "\"" << StringUtils::escapeJson(archiveData.archiveProperties[i]) << "\"";
    }
    json << "]\n";
    
    // 结束JSON对象
    json << "}";
    
    return json.str();
}

std::string Archive::generateJsonFile(const std::string& outputDir) {
    auto& logger = Logger::getInstance();
    
    try {
        // 确保输出目录存在
        PathUtils::createDirectory(outputDir, true);
        
        // 生成JSON字符串
        std::string jsonContent = serializeToJson();
        
        // 构建JSON文件路径
        std::string jsonFilePath = PathUtils::joinPath(outputDir, taskInfo.blockName + "_archive.json");
        
        // 写入JSON文件
        std::ofstream jsonFile(jsonFilePath);
        if (!jsonFile.is_open()) {
            logger.error("无法创建归档传递文件: " + jsonFilePath);
            return "";
        }
        
        jsonFile << jsonContent;
        jsonFile.close();
        
        logger.debug("已生成归档传递文件: " + jsonFilePath);
        return jsonFilePath;
    } catch (const std::exception& e) {
        logger.error("生成归档传递文件时发生异常: " + std::string(e.what()));
        return "";
    }
}

// 此方法保留在头文件中，但在此实现中不使用，保留以兼容接口
bool Archive::processBaneJS(const std::string& jsonFilePath) {
    auto& logger = Logger::getInstance();
    logger.debug("processBaneJS方法已弃用，归档数据只准备传递文件，不执行实际归档操作");
    return true;
}

bool Archive::execute(const std::string& outputDir, const std::string& originalFileName) {
    auto& logger = Logger::getInstance();
    
    // 如果没有归档属性，不需要归档
    if (archiveData.archiveProperties.empty() && archiveData.strucId.empty()) {
        logger.debug("没有归档属性，跳过归档传递准备");
        return true;
    }
    
    // 收集归档信息
    if (!collectArchiveInfo(outputDir, originalFileName)) {
        logger.error("归档传递准备失败：无法收集归档信息");
        return false;
    }
    
    // 生成JSON文件
    std::string jsonFilePath = generateJsonFile(outputDir);
    if (jsonFilePath.empty()) {
        logger.error("归档传递准备失败：无法生成数据文件");
        return false;
    }
    
    logger.info("已准备归档传递文件: " + jsonFilePath);
    // 不再调用processBaneJS，归档数据由后续过程处理
    
    return true;
}

// 新增方法：根据关键词自动添加归档属性
void Archive::parseKeywordsForArchiveProperties() {
    auto& logger = Logger::getInstance();
    
    // 将关键词转换为小写以便不区分大小写匹配
    std::string keywords = archiveData.keywords;
    
    // 转换为小写
    std::transform(keywords.begin(), keywords.end(), keywords.begin(),
                 [](unsigned char c){ return std::tolower(c); });
    
    // 存储已有归档属性，用于去重
    std::set<std::string> existingProperties;
    for (const auto& prop : archiveData.archiveProperties) {
        std::string lowerProp = prop;
        std::transform(lowerProp.begin(), lowerProp.end(), lowerProp.begin(),
                     [](unsigned char c){ return std::tolower(c); });
        existingProperties.insert(lowerProp);
    }
    
    // 检查关键词中是否包含freq
    if (keywords.find("freq") != std::string::npos) {
        if (existingProperties.find("freq") == existingProperties.end()) {
            logger.debug("检测到频率计算关键词，自动添加freq归档属性");
            archiveData.archiveProperties.push_back("freq");
        }
    }
    
    // 检查关键词中是否包含td（时间依赖计算），考虑多种形式如td、td=、td(nstates、td=(triplet等
    if (keywords.find("td") != std::string::npos) {
        // 检查是否匹配"td"单词（前后是空格或标点符号）
        std::regex tdPattern("\\btd\\b|\\btd\\s*\\=|\\btd\\s*\\(");
        if (std::regex_search(keywords, tdPattern)) {
            if (existingProperties.find("tddft") == existingProperties.end()) {
                logger.debug("检测到时间依赖计算关键词，自动添加tddft归档属性");
                archiveData.archiveProperties.push_back("tddft");
            }
        }
    }
    
    // 对高斯任务默认添加logfile和fchkfile归档属性
    // 判断是否为高斯任务（如果programType不是orca、other、mopac等则默认为高斯）
    std::string programType = taskInfo.programType;
    std::transform(programType.begin(), programType.end(), programType.begin(),
                 [](unsigned char c){ return std::tolower(c); });
    
    if (programType.empty() || (programType == "gaussian")) {
        if (existingProperties.find("log_file") == existingProperties.end()) {
            logger.debug("高斯任务，自动添加log_file归档属性");
            archiveData.archiveProperties.push_back("log_file");
        }
        
        if (existingProperties.find("fchk_file") == existingProperties.end()) {
            logger.debug("高斯任务，自动添加fchk_file归档属性");
            archiveData.archiveProperties.push_back("fchk_file");
        }
    }
} 