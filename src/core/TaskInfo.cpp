#include "core/TaskInfo.h"
#include "input/BaseInputGenerator.h"
#include "Logger.h"
#include <sstream>
#include <algorithm>
#include <regex>

TaskInfo::TaskInfo() : 
    blockName(""),
    programType("gaussian"),
    quoted(false),
    source(""),
    useGuess(false),
    keywords(""),
    extraKeywords(""),
    smiles(""),
    filePath(""),
    strucId(""),
    orcaBlock(""),
    totcore(0),
    totmem(0),
    hasControl(false),
    runifdef(""),
    gaussianVerbosity("") {
}

TaskInfo::~TaskInfo() {
}

TaskInfo::TaskInfo(const std::string& name, const std::string& program) : 
    blockName(name),
    programType(program),
    quoted(false),
    source(""),
    useGuess(false),
    keywords(""),
    extraKeywords(""),
    smiles(""),
    filePath(""),
    strucId(""),
    orcaBlock(""),
    totcore(0),
    totmem(0),
    hasControl(false),
    runifdef(""),
    gaussianVerbosity("") {
}

TaskInfo::TaskInfo(const TaskInfo& other) :
    blockName(other.blockName),
    programType(other.programType),
    quoted(other.quoted),
    source(other.source),
    dependencies(other.dependencies),
    useGuess(other.useGuess),
    keywords(other.keywords),
    extraKeywords(other.extraKeywords),
    preProcessCommands(other.preProcessCommands),
    processCommands(other.processCommands),
    modValues(other.modValues),
    smiles(other.smiles),
    filePath(other.filePath),
    strucId(other.strucId),
    archiveProperties(other.archiveProperties),
    orcaBlock(other.orcaBlock),
    totcore(other.totcore),
    totmem(other.totmem),
    hasControl(other.hasControl),
    runifdef(other.runifdef),
    gaussianVerbosity(other.gaussianVerbosity) {
}

TaskInfo& TaskInfo::operator=(const TaskInfo& other) {
    if (this != &other) {
        blockName = other.blockName;
        programType = other.programType;
        quoted = other.quoted;
        source = other.source;
        dependencies = other.dependencies;
        useGuess = other.useGuess;
        keywords = other.keywords;
        extraKeywords = other.extraKeywords;
        preProcessCommands = other.preProcessCommands;
        processCommands = other.processCommands;
        modValues = other.modValues;
        smiles = other.smiles;
        filePath = other.filePath;
        strucId = other.strucId;
        archiveProperties = other.archiveProperties;
        orcaBlock = other.orcaBlock;
        totcore = other.totcore;
        totmem = other.totmem;
        hasControl = other.hasControl;
        runifdef = other.runifdef;
        gaussianVerbosity = other.gaussianVerbosity;
    }
    return *this;
}

bool TaskInfo::isOrcaTask() const {
    return programType == "orca";
}

bool TaskInfo::isGaussianTask() const {
    return programType != "orca" && programType != "other" && programType != "script";
}

bool TaskInfo::isOtherTask() const {
    return programType == "other";
}

bool TaskInfo::isScriptTask() const {
    return programType == "script";
}

bool TaskInfo::hasKeywords() const {
    return !keywords.empty();
}

bool TaskInfo::needsInput() const {
    return (!source.empty() && hasKeywords());
}

void TaskInfo::applyVariables(const std::map<std::string, std::string>& variables) {
    // 应用变量到关键词
    if (!keywords.empty()) {
        keywords = replaceVariables(keywords, variables);
    }
    
    // 应用变量到额外关键词
    if (!extraKeywords.empty()) {
        extraKeywords = replaceVariables(extraKeywords, variables);
    }
    
    // 应用变量到所有预处理命令
    for (auto& cmd : preProcessCommands) {
        cmd = replaceVariables(cmd, variables);
    }
    
    // 应用变量到所有处理命令
    for (auto& cmd : processCommands) {
        cmd = replaceVariables(cmd, variables);
    }
    
    // 应用变量到ORCA块
    if (!orcaBlock.empty()) {
        orcaBlock = replaceVariables(orcaBlock, variables);
    }
    
    // 应用变量到runifdef
    if (!runifdef.empty()) {
        runifdef = replaceVariables(runifdef, variables);
    }
}

void TaskInfo::addProcessCommand(const std::string& command) {
    processCommands.push_back(command);
}

void TaskInfo::addPreProcessCommand(const std::string& command) {
    preProcessCommands.push_back(command);
}

void TaskInfo::addModValue(const std::string& name, const std::string& value) {
    modValues[name] = value;
}

void TaskInfo::addArchiveProperty(const std::string& property) {
    archiveProperties.push_back(property);
}

std::string TaskInfo::toString() const {
    std::ostringstream oss;
    
    // 添加基本信息
    oss << "TaskInfo: " << blockName << "\n";
    oss << "Program: " << programType << "\n";
    oss << "Quoted: " << (quoted ? "true" : "false") << "\n";
    
    // 添加任务指令
    if (!source.empty()) oss << "Source: " << source << "\n";
    if (!keywords.empty()) oss << "Keywords: " << keywords << "\n";
    if (!extraKeywords.empty()) oss << "ExtraKeywords: " << extraKeywords << "\n";
    
    // 添加预处理命令
    if (!preProcessCommands.empty()) {
        oss << "PreProcessCommands:\n";
        for (const auto& cmd : preProcessCommands) {
            oss << "  - " << cmd << "\n";
        }
    }
    
    // 添加处理命令
    if (!processCommands.empty()) {
        oss << "ProcessCommands:\n";
        for (const auto& cmd : processCommands) {
            oss << "  - " << cmd << "\n";
        }
    }
    
    // 添加变量修改
    if (!modValues.empty()) {
        oss << "ModValues:\n";
        for (const auto& pair : modValues) {
            oss << "  " << pair.first << ": " << pair.second << "\n";
        }
    }
    
    // 添加分子信息
    if (!smiles.empty()) oss << "SMILES: " << smiles << "\n";
    if (!filePath.empty()) oss << "FilePath: " << filePath << "\n";
    
    // 添加归档信息
    if (!strucId.empty()) oss << "StrucId: " << strucId << "\n";
    if (!archiveProperties.empty()) {
        oss << "ArchiveProperties:\n";
        for (const auto& prop : archiveProperties) {
            oss << "  - " << prop << "\n";
        }
    }
    
    // 添加ORCA块
    if (!orcaBlock.empty()) {
        oss << "OrcaBlock: [略]\n";
    }
    
    return oss.str();
}

TaskInfo TaskInfo::fromString(const std::string& str) {
    // 简单实现，用于从字符串创建TaskInfo对象
    // 注意：这是一个基本实现，不能处理完整的复杂字符串
    
    TaskInfo task;
    std::istringstream iss(str);
    std::string line;
    
    while (std::getline(iss, line)) {
        line.erase(0, line.find_first_not_of(" \t")); // 去除前导空格
        
        if (line.empty() || line[0] == '#') {
            continue; // 跳过空行和注释
        }
        
        if (line.substr(0, 10) == "TaskInfo: ") {
            task.blockName = line.substr(10);
        } else if (line.substr(0, 9) == "Program: ") {
            task.programType = line.substr(9);
        } else if (line.substr(0, 8) == "Quoted: ") {
            task.quoted = (line.substr(8) == "true");
        } else if (line.substr(0, 8) == "Source: ") {
            task.source = line.substr(8);
        } else if (line.substr(0, 10) == "Keywords: ") {
            task.keywords = line.substr(10);
        } else if (line.substr(0, 15) == "ExtraKeywords: ") {
            task.extraKeywords = line.substr(15);
        } else if (line.substr(0, 8) == "SMILES: ") {
            task.smiles = line.substr(8);
        } else if (line.substr(0, 10) == "FilePath: ") {
            task.filePath = line.substr(10);
        } else if (line.substr(0, 9) == "StrucId: ") {
            task.strucId = line.substr(9);
        }
        // 其他字段暂不解析
    }
    
    return task;
}

std::string TaskInfo::replaceVariables(const std::string& input, 
                                       const std::map<std::string, std::string>& variables) {
    std::string result = input;
    // 修改正则表达式以匹配字母、数字、下划线和连字符
    std::regex variablePattern("\\[([\\w\\-]+)\\]");
    
    std::smatch match;
    std::string::const_iterator searchStart(input.begin());
    
    while (std::regex_search(searchStart, input.end(), match, variablePattern)) {
        std::string varName = match[1].str();
        auto it = variables.find(varName);
        
        if (it != variables.end()) {
            // 变量存在，替换它
            std::string searchFor = "[" + varName + "]";
            size_t pos = result.find(searchFor);
            if (pos != std::string::npos) {
                result.replace(pos, searchFor.length(), it->second);
            }
        }
        
        searchStart = match.suffix().first;
    }
    
    return result;
}

bool TaskInfo::applyModValuesAndLog(int originalCharge, int originalSpin, 
                                   int& finalCharge, int& finalSpin) const {
    // 使用BaseInputGenerator的applyModValues方法
    bool modified = BaseInputGenerator::applyModValues(
        modValues, originalCharge, originalSpin, finalCharge, finalSpin);
    
    // 如果发生了修改，记录日志
    if (modified) {
        Logger& logger = Logger::getInstance();
        logger.display("taskInfo.modValues: final charge=" + std::to_string(finalCharge) + 
                      ", final spin=" + std::to_string(finalSpin), Logger::ConsoleColor::CYAN);
    }
    
    return modified;
}

bool TaskInfo::shouldSkipByRunIfDef() const {
    // 没有设置 runifdef 时，永远不跳过
    if (runifdef.empty()) {
        return false;
    }

    // 策略：如果 runifdef 中仍然包含 [ 和 ]，说明占位符尚未被替换，
    // 通常表示对应的 define 未定义，此时跳过该任务块
    return (runifdef.find('[') != std::string::npos &&
            runifdef.find(']') != std::string::npos);
}