#include "core/TaskParser.h"
#include "utils/StringUtils.h"
#include "utils/PathUtils.h"
#include "Logger.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <regex>
#include <stdexcept>
#ifndef __has_include
#  define __has_include(x) 0
#endif

#if __has_include(<filesystem>)
#  include <filesystem>
namespace banefs = std::filesystem;
#elif __has_include(<experimental/filesystem>)
#  include <experimental/filesystem>
namespace banefs = std::experimental::filesystem;
#else
#  error "No filesystem support: need <filesystem> or <experimental/filesystem>"
#endif
#include <cctype>

// TaskFileData 方法实现
TaskInfo* TaskFileData::getTaskByName(const std::string& name) {
    for (auto& task : tasks) {
        if (task.blockName == name) {
            return &task;
        }
    }
    return nullptr;
}

bool TaskFileData::isValidTask(const TaskInfo& task) const {
    // 检查任务是否有必要的字段，如源和关键词
    return !task.blockName.empty();
}

GeometryData TaskFileData::getGeometryDataForTask(const std::string& taskName, const std::string& baseDir) {
    // 检查缓存
    auto cacheIt = geometryCache.find(taskName);
    if (cacheIt != geometryCache.end()) {
        return cacheIt->second;
    }

    // 任务不在缓存中，获取任务信息
    TaskInfo* task = getTaskByName(taskName);
    if (!task) {
        Logger::getInstance().error("Error: Task '" + taskName + "' not found for geometry extraction.");
        return GeometryData(); // 返回无效数据
    }

    std::string geomFilePath;
    std::string source = task->source; // *** 使用 TaskInfo 中的 source ***

    // 当前只处理 source 是文件名的情况
    if (!source.empty() && source != "origin") {
        // 假设 source 是相对于 baseDir 的文件名
        geomFilePath = PathUtils::joinPath(baseDir, source);
        if (!PathUtils::fileExists(geomFilePath)) {
            Logger::getInstance().warning("Error: Source file '" + source + "' specified in task '" + taskName + "' not found at path: " + geomFilePath);
        }
    } else {
        // source 为空或其他未处理情况
        Logger::getInstance().error("Error: Invalid or empty source specified for task '" + taskName + "'.");
        return GeometryData();
    }


    // 调用 GeometryProcessor 解析文件
    GeometryData geomData = GeometryProcessor::extractGeometryData(geomFilePath);

    // 缓存结果
    geometryCache[taskName] = geomData;
    return geomData;
}

// TaskParser 方法实现
TaskParser::TaskParser() {
}

TaskParser::~TaskParser() {
}

TaskFileData TaskParser::parseFile(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        throw std::runtime_error("无法打开文件: " + filePath);
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();
    
    TaskFileData data = parseContent(buffer.str(), filePath);
    data.filePath = filePath;
    
    // 设置原始文件名（不含路径和扩展名）
    banefs::path path(filePath);
    data.originName = path.stem().string();
    
    return data;
}

TaskFileData TaskParser::parseContent(const std::string& content, const std::string& filePath) {
    std::map<std::string, std::string> emptyDefines;
    return parseContentInternal(content, filePath, emptyDefines);
}

TaskFileData TaskParser::parseContentInternal(
    const std::string& content,
    const std::string& filePath,
    const std::map<std::string, std::string>& inheritedDefines) {
    TaskFileData data;
    data.filePath = filePath;
    data.defines = inheritedDefines;
    
    // 设置原始文件名（不含路径和扩展名）
    if (!filePath.empty()) {
        banefs::path path(filePath);
        data.originName = path.stem().string();
    }
    
    std::string baseDir;
    std::string absFilePath;
    if (!filePath.empty()) {
        baseDir = PathUtils::getDirname(filePath);
        absFilePath = PathUtils::getAbsolutePath(filePath);
    }
    
    // 默认引入同目录 extra.yaml，作为低优先级的元数据/define 来源
    if (!baseDir.empty()) {
        std::string defaultYamlPath = PathUtils::joinPath(baseDir, "extra.yaml");
        if (PathUtils::fileExists(defaultYamlPath)) {
            auto [defaultMetadata, defaultDefines] = parseIncludedYamlFile(defaultYamlPath, baseDir);
            data.metadata = defaultMetadata;  // 主文件中的头部会覆盖这些默认值
            
            for (const auto& [key, value] : defaultDefines) {
                if (data.defines.find(key) == data.defines.end()) {
                    data.defines[key] = value;
                }
            }
        }
    }
    
    // 将内容拆分为行
    std::vector<std::string> lines;
    std::stringstream ss(content);
    std::string line;
    
    while (std::getline(ss, line)) {
        lines.push_back(line);
    }
    
    // 处理文件
    size_t currentLine = 0;
    
    // 解析YAML头部，同时收集从包含文件中获取的defines
    std::map<std::string, std::string> includedDefines;
    std::map<std::string, std::string> headerMetadata = parseHeader(lines, currentLine, currentLine, filePath, &includedDefines);
    
    // 主文件头部信息覆盖默认 extra.yaml 中的值
    for (const auto& [key, value] : headerMetadata) {
        data.metadata[key] = value;
    }
    
    // 先合并从包含文件中收集的defines（主文件的defines会覆盖它们）
    for (const auto& [key, value] : includedDefines) {
        if (data.defines.find(key) == data.defines.end()) {
            data.defines[key] = value;
        }
    }
    
    // 解析define部分（如果有）
    size_t nextLine = currentLine;
    size_t defineSearchStart = currentLine;
    bool foundDefineSection = false;
    for (; nextLine < lines.size(); ++nextLine) {
        std::string processedLine = processLine(lines[nextLine]);
        if (processedLine.find("define:") == 0) {
            std::map<std::string, std::string> localDefines = parseDefines(lines, nextLine + 1, nextLine);
            // 合并本地defines（本地defines优先，覆盖包含文件的defines）
            for (const auto& [key, value] : localDefines) {
                data.defines[key] = value;
            }
            foundDefineSection = true;
            break;
        }
    }
    
    // 如果没有找到define部分，重置到头部之后
    if (!foundDefineSection) {
        nextLine = defineSearchStart;
    }
    
    // 默认引入同目录 extra.bt，将其任务视为附加任务块
    if (!baseDir.empty()) {
        std::string defaultBtPath = PathUtils::joinPath(baseDir, "extra.bt");
        if (PathUtils::fileExists(defaultBtPath)) {
            std::string absDefaultBt = PathUtils::getAbsolutePath(defaultBtPath);
            if (absFilePath.empty() || absDefaultBt != absFilePath) {
                appendIncludedTasks(defaultBtPath, "", data);
            }
        }
    }
    
    // 解析任务块
    for (currentLine = nextLine; currentLine < lines.size(); ) {
        std::string processedLine = processLine(lines[currentLine]);
        std::string includePath;
        if (isAmpIncludeDirective(processedLine, includePath)) {
            appendIncludedTasks(includePath, filePath, data);
            currentLine++;
            continue;
        }
        std::string taskName = isTaskBlockStart(processedLine);
        
        if (!taskName.empty()) {
            size_t blockEndLine = currentLine;
            TaskInfo task = parseTaskBlock(lines, currentLine, blockEndLine, data.defines);
            
            // 基于 runifdef 统一判断是否跳过此任务块
            if (task.shouldSkipByRunIfDef()) {
                currentLine = blockEndLine;
                continue;
            }
            
            data.tasks.push_back(task);
            currentLine = blockEndLine;
        } else {
            currentLine++;
        }
    }
    
    // 进行统一的二次处理，确保所有任务块的字段处于规范化状态
    for (auto& task : data.tasks) {
        finalizeParsedTask(task, data.defines);
    }
    
    return data;
}

std::map<std::string, std::string> TaskParser::parseHeader(
    const std::vector<std::string>& lines, 
    size_t startLine, 
    size_t& endLine,
    const std::string& filePath,
    std::map<std::string, std::string>* includedDefines) {
    
    std::map<std::string, std::string> metadata;
    endLine = startLine;
    
    // 获取基础目录（用于解析相对路径的#INCLUDE）
    std::string baseDir;
    if (!filePath.empty()) {
        baseDir = PathUtils::getDirname(filePath);
    }
    
    for (; endLine < lines.size(); ++endLine) {
        std::string originalLine = lines[endLine];
        std::string processedLine = processLine(originalLine);
        
        // 检查是否是#INCLUDE指令（必须在processLine之前检查，因为processLine会移除注释）
        std::string trimmedOriginal = StringUtils::strip(originalLine);
        if (trimmedOriginal.find("#INCLUDE") == 0) {
            // 提取文件路径（去除#INCLUDE前缀和空格）
            std::string includePath = trimmedOriginal.substr(8); // 跳过"#INCLUDE"
            includePath = StringUtils::strip(includePath);
            
            if (!includePath.empty()) {
                // 解析被包含的YAML文件（同时获取metadata和defines）
                auto [includedMetadata, includedDefs] = parseIncludedYamlFile(includePath, baseDir);
                
                // 合并metadata（主文件的值优先，不覆盖已存在的键）
                for (const auto& [key, value] : includedMetadata) {
                    if (metadata.find(key) == metadata.end()) {
                        metadata[key] = value;
                    }
                }
                
                // 收集defines（如果有输出参数）
                if (includedDefines != nullptr) {
                    for (const auto& [key, value] : includedDefs) {
                        // 如果键已存在，不覆盖（主文件的defines优先）
                        if (includedDefines->find(key) == includedDefines->end()) {
                            (*includedDefines)[key] = value;
                        }
                    }
                }
            }
            continue; // 跳过当前行，继续处理下一行
        }
        
        // 如果是define:或$开头的任务块，就结束头部解析
        if (processedLine.find("define:") == 0 || isTaskBlockStart(processedLine) != "") {
            break;
        }
        
        // 解析YAML键值对
        auto [key, value] = parseYamlLine(processedLine);
        if (!key.empty()) {
            metadata[key] = value;
        }
    }
    
    return metadata;
}

std::pair<std::map<std::string, std::string>, std::map<std::string, std::string>> TaskParser::parseIncludedYamlFile(
    const std::string& includePath,
    const std::string& baseDir) {
    
    std::map<std::string, std::string> includedMetadata;
    std::map<std::string, std::string> includedDefines;
    
    // 构建完整路径 — 使用 resolveIncludePath 以避免当 includePath 已包含目录时重复拼接 baseDir
    std::string fullPath = resolveIncludePath(includePath, baseDir);
    
    // 检查文件是否存在
    if (!PathUtils::fileExists(fullPath)) {
        Logger::getInstance().warning("Warning: Included YAML file not found: " + fullPath);
        return {includedMetadata, includedDefines};
    }
    
    // 读取文件内容
    std::ifstream file(fullPath);
    if (!file.is_open()) {
        Logger::getInstance().warning("Warning: Cannot open included YAML file: " + fullPath);
        return {includedMetadata, includedDefines};
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();
    
    std::string content = buffer.str();
    
    // 将内容拆分为行
    std::vector<std::string> lines;
    std::stringstream ss(content);
    std::string line;
    
    while (std::getline(ss, line)) {
        lines.push_back(line);
    }
    
    // 解析YAML头部（递归支持#INCLUDE）
    size_t currentLine = 0;
    std::map<std::string, std::string> nestedDefines;
    includedMetadata = parseHeader(lines, currentLine, currentLine, fullPath, &nestedDefines);
    
    // 合并嵌套的defines
    for (const auto& [key, value] : nestedDefines) {
        includedDefines[key] = value;
    }
    
    // 解析define部分（如果有）
    size_t nextLine = currentLine;
    for (; nextLine < lines.size(); ++nextLine) {
        std::string processedLine = processLine(lines[nextLine]);
        if (processedLine.find("define:") == 0) {
            size_t defineEndLine = nextLine;
            std::map<std::string, std::string> defines = parseDefines(lines, nextLine + 1, defineEndLine);
            // 合并defines（主文件的defines优先）
            for (const auto& [key, value] : defines) {
                if (includedDefines.find(key) == includedDefines.end()) {
                    includedDefines[key] = value;
                }
            }
            break;
        }
        // 如果遇到任务块，停止搜索
        if (isTaskBlockStart(processedLine) != "") {
            break;
        }
    }
    
    return {includedMetadata, includedDefines};
}

std::map<std::string, std::string> TaskParser::parseDefines(
    const std::vector<std::string>& lines, 
    size_t startLine, 
    size_t& endLine) {
    
    std::map<std::string, std::string> defines;
    endLine = startLine;
    
    for (; endLine < lines.size(); ++endLine) {
        std::string originalLine = lines[endLine];
        std::string processedLine = processLine(originalLine);
        
        // 如果是空行或$开头的任务块，就结束define解析
        if (processedLine.empty() || isTaskBlockStart(processedLine) != "") {
            break;
        }
        
        // 检查原始行是否是define下的子项（应该有两个空格缩进）
        // 支持 "  key: value" 格式（标准YAML格式）
        // 注意：需要检查原始行来保留前导空格，因为processLine会去除前后空格
        std::string lineWithoutComment = originalLine;
        size_t commentPos = lineWithoutComment.find('#');
        if (commentPos != std::string::npos) {
            lineWithoutComment = lineWithoutComment.substr(0, commentPos);
        }
        
        // 检查是否有两个空格的前导缩进
        if (lineWithoutComment.size() >= 2 && 
            lineWithoutComment[0] == ' ' && lineWithoutComment[1] == ' ') {
            // 去除前两个空格的缩进，然后处理剩余内容
            std::string yamlLine = StringUtils::strip(lineWithoutComment.substr(2));
            auto [key, value] = parseYamlLine(yamlLine);
            if (!key.empty()) {
                defines[key] = value;
            }
        }
    }
    
    return defines;
}

TaskInfo TaskParser::parseTaskBlock(
    const std::vector<std::string>& lines, 
    size_t startLine, 
    size_t& endLine,
    const std::map<std::string, std::string>& defines) {
    
    std::string processedLine = processLine(lines[startLine]);
    std::string originalLine = lines[startLine];
    std::string taskName = isTaskBlockStart(processedLine);
    
    // 检查任务名是否带引号（即已处理标记）
    bool isQuoted = false;
    if (originalLine.find("$\"") != std::string::npos && originalLine.find("\"", originalLine.find("$\"") + 2) != std::string::npos) {
        isQuoted = true;
    }
    
    // 替换任务名中可能存在的变量
    taskName = TaskInfo::replaceVariables(taskName, defines);
    
    TaskInfo task(taskName);
    task.source = "origin";  // 默认源
    task.quoted = isQuoted;  // 设置quoted属性
    
    endLine = startLine + 1;
    for (; endLine < lines.size(); ++endLine) {
        processedLine = processLine(lines[endLine]);
        
        // 如果遇到下一个任务块，就结束当前块解析
        if (isTaskBlockStart(processedLine) != "") {
            break;
        }
        
        // 处理任务指令
        std::string directive = isTaskDirective(processedLine);
        if (!directive.empty()) {
            // 去除%前缀并获取指令内容
            size_t colonPos = directive.find(' ');
            std::string directiveType = colonPos != std::string::npos ? 
                                      directive.substr(0, colonPos) : directive;
            std::string directiveContent = colonPos != std::string::npos ? 
                                         directive.substr(colonPos + 1) : "";
            
            directiveContent = StringUtils::strip(directiveContent);
            
            if (directiveType == "source") {
                handleSourceDirective(directiveContent, task);
            } else if (directiveType == "program") {
                task.programType = directiveContent;
            } else if (directiveType == "control") {
                handleControlDirective(lines, endLine, task);
            } else if (directiveType == "keywords") {
                task.keywords = directiveContent;
            } else if (directiveType == "extrakeywords") {
                handleExtraKeywordsDirective(lines, endLine, directiveContent, task);
            } else if (directiveType == "preprocess") {
                handlePreprocessDirective(lines, endLine, task);
            } else if (directiveType == "process") {
                handleProcessDirective(lines, endLine, task);
            } else if (directiveType == "mod") {
                handleModDirective(lines, endLine, task);
            } else if (directiveType == "archive") {
                handleArchiveDirective(lines, endLine, task);
            }
        }
    }
    
    // 应用全局变量替换
    task.applyVariables(defines);
    
    return task;
}

std::string TaskParser::processLine(const std::string& line) {
    // 删除注释（#后面的内容）
    size_t commentPos = line.find('#');
    std::string result = commentPos != std::string::npos ? line.substr(0, commentPos) : line;
    
    // 删除前后空格
    return StringUtils::strip(result);
}

std::pair<std::string, std::string> TaskParser::parseYamlLine(const std::string& line) {
    size_t colonPos = line.find(':');
    if (colonPos == std::string::npos) {
        return {"", ""};
    }
    
    std::string key = StringUtils::strip(line.substr(0, colonPos));
    std::string value = colonPos + 1 < line.size() ? 
                         StringUtils::strip(line.substr(colonPos + 1)) : "";
    
    // 自动去除value中的引号（双引号或单引号）
    if (value.size() >= 2) {
        if ((value.front() == '"' && value.back() == '"') ||
            (value.front() == '\'' && value.back() == '\'')) {
            value = value.substr(1, value.size() - 2);
        }
    }
    
    return {key, value};
}

std::string TaskParser::parseYamlListItem(const std::string& line) {
    // 检查是否是"- key: value"格式
    if (line.size() > 2 && line[0] == '-' && (line[1] == ' ' || line[1] == '\t')) {
        return StringUtils::strip(line.substr(1));
    }
    return "";
}

std::string TaskParser::isTaskBlockStart(const std::string& line) {
    // 检查是否以$开头
    if (!line.empty() && line[0] == '$') {
        std::string taskName = line.substr(1);  // 获取$后面的内容
        
        // 检查任务名是否带引号
        bool hasQuotes = false;
        if (taskName.size() >= 2 && taskName.front() == '"' && taskName.back() == '"') {
            // 移除引号
            taskName = taskName.substr(1, taskName.size() - 2);
            hasQuotes = true;
        }
        
        // 创建TaskInfo对象并设置quoted属性
        TaskInfo task(taskName);
        task.quoted = hasQuotes;
        
        return taskName;  // 返回去除引号后的任务名
    }
    return "";
}

std::string TaskParser::isTaskDirective(const std::string& line) {
    // 检查是否以%开头
    if (!line.empty() && line[0] == '%') {
        return line.substr(1);  // 返回指令（不含%）
    }
    return "";
}

void TaskParser::handleSourceDirective(const std::string& directiveContent, TaskInfo& task) {
    // 检查是否包含 guess 标志
    std::string sourceContent = directiveContent;
    bool useGuess = false;

    // 查找 guess 关键字
    size_t guessPos = sourceContent.find(" guess");
    if (guessPos != std::string::npos) {
        useGuess = true;
        // 移除 guess 关键字
        sourceContent = StringUtils::strip(sourceContent.substr(0, guessPos));
    }

    task.source = sourceContent;
    task.useGuess = useGuess;  // 设置 useGuess 标志

    // 解析依赖任务列表（按逗号分割）
    task.dependencies.clear();
    // 检查是否是xyz=xxx格式，如果是则不解析为依赖任务
    if (!sourceContent.empty() &&
        sourceContent != "origin" &&
        sourceContent != "restart" &&
        sourceContent.find("xyz=") != 0) {  // 不是xyz=格式才解析依赖
        std::vector<std::string> deps = StringUtils::split(sourceContent, ',');
        for (const auto& dep : deps) {
            std::string trimmedDep = StringUtils::strip(dep);
            if (!trimmedDep.empty()) {
                task.dependencies.push_back(trimmedDep);
            }
        }
    }
}

void TaskParser::handleExtraKeywordsDirective(const std::vector<std::string>& lines,
                                              size_t& endLine,
                                              const std::string& directiveContent,
                                              TaskInfo& task) {
    // 处理额外关键词，可能有多行，直到遇到end exkwd或下一个任务块
    std::stringstream extraKeywords;
    bool isFirstLine = true;
    size_t extraLine = endLine + 1;

    // 如果directiveContent不为空，先添加它
    if (!directiveContent.empty()) {
        extraKeywords << directiveContent;
        isFirstLine = false;
    }

    for (; extraLine < lines.size(); ++extraLine) {
        std::string extraProcessedLine = lines[extraLine];  // 不使用processLine，保留空格和注释
        std::string stripped = processLine(extraProcessedLine);

        // 检查是否遇到end exkwd终止符
        if (stripped == "end exkwd") {
            break;
        }

        // 检查是否遇到新的任务块（在extrakeywords块内禁用%指令检查）
        if (!stripped.empty() && isTaskBlockStart(stripped) != "") {
            Logger::getInstance().warning("Warning: extrakeywords block in task '" + task.blockName +
                                       "' was not terminated with 'end exkwd'. Found new task block instead.");
            break;
        }

        // 添加当前行，保持原始格式
        if (!isFirstLine) {
            extraKeywords << "\n";
        }
        extraKeywords << extraProcessedLine;
        isFirstLine = false;
    }

    task.extraKeywords = extraKeywords.str();
    endLine = extraLine;  // 调整循环索引（包含end exkwd行）
}

void TaskParser::handlePreprocessDirective(const std::vector<std::string>& lines,
                                           size_t& endLine,
                                           TaskInfo& task) {
    // 处理预处理命令，可能有多行，直到遇到下一个指令或任务块
    size_t cmdLine = endLine + 1;
    for (; cmdLine < lines.size(); ++cmdLine) {
        std::string cmdProcessedLine = processLine(lines[cmdLine]);

        if (cmdProcessedLine.empty() ||
            isTaskDirective(cmdProcessedLine) != "" ||
            isTaskBlockStart(cmdProcessedLine) != "") {
            break;
        }

        task.addPreProcessCommand(cmdProcessedLine);
    }
    endLine = cmdLine - 1;  // 调整循环索引
}

void TaskParser::handleProcessDirective(const std::vector<std::string>& lines,
                                        size_t& endLine,
                                        TaskInfo& task) {
    // 处理处理命令，可能有多行，直到遇到下一个指令或任务块
    size_t cmdLine = endLine + 1;
    for (; cmdLine < lines.size(); ++cmdLine) {
        std::string cmdProcessedLine = processLine(lines[cmdLine]);

        if (cmdProcessedLine.empty() ||
            isTaskDirective(cmdProcessedLine) != "" ||
            isTaskBlockStart(cmdProcessedLine) != "") {
            break;
        }

        task.addProcessCommand(cmdProcessedLine);
    }
    endLine = cmdLine - 1;  // 调整循环索引
}

void TaskParser::handleModDirective(const std::vector<std::string>& lines,
                                    size_t& endLine,
                                    TaskInfo& task) {
    // 处理变量修改，可能有多行，直到遇到下一个指令或任务块
    size_t modLine = endLine + 1;
    for (; modLine < lines.size(); ++modLine) {
        std::string modProcessedLine = processLine(lines[modLine]);

        if (modProcessedLine.empty() ||
            isTaskDirective(modProcessedLine) != "" ||
            isTaskBlockStart(modProcessedLine) != "") {
            break;
        }

        // 使用专门的mod解析函数
        auto [key, value] = parseModLine(modProcessedLine);
        if (!key.empty()) {
            task.addModValue(key, value);
        }
    }
    endLine = modLine - 1;  // 调整循环索引
}

void TaskParser::handleArchiveDirective(const std::vector<std::string>& lines,
                                        size_t& endLine,
                                        TaskInfo& task) {
    // 处理归档信息，可能有多行，直到遇到下一个指令或任务块
    size_t archiveLine = endLine + 1;
    for (; archiveLine < lines.size(); ++archiveLine) {
        std::string archiveProcessedLine = processLine(lines[archiveLine]);

        if (archiveProcessedLine.empty() ||
            isTaskDirective(archiveProcessedLine) != "" ||
            isTaskBlockStart(archiveProcessedLine) != "") {
            break;
        }

        // 处理strucid
        if (archiveProcessedLine.find("strucid") == 0) {
            auto parts = StringUtils::split(archiveProcessedLine, ' ');
            if (parts.size() > 1) {
                task.strucId = parts[1];
            }
        }
        // 处理properties列表
        else if (archiveProcessedLine.find("properties") == 0) {
            // 提取{geom,sp,logfile}格式的属性列表
            std::string propList = archiveProcessedLine.substr(10);
            propList = StringUtils::strip(propList);

            if (propList.size() >= 2 && propList.front() == '{' && propList.back() == '}') {
                // 去除{}并分割
                propList = propList.substr(1, propList.size() - 2);
                auto props = StringUtils::split(propList, ',');

                for (const auto& prop : props) {
                    task.addArchiveProperty(StringUtils::strip(prop));
                }
            }
        }
    }
    endLine = archiveLine - 1;  // 调整循环索引
}

void TaskParser::handleControlDirective(const std::vector<std::string>& lines,
                                        size_t& endLine,
                                        TaskInfo& task) {
    // 处理控制字段，解析 totcore、totmem 和 runifdef
    size_t controlLine = endLine + 1;
    for (; controlLine < lines.size(); ++controlLine) {
        std::string controlProcessedLine = processLine(lines[controlLine]);

        if (controlProcessedLine.empty() ||
            isTaskDirective(controlProcessedLine) != "" ||
            isTaskBlockStart(controlProcessedLine) != "") {
            break;
        }

        // 解析 totcore
        if (controlProcessedLine.find("totcore") == 0) {
            auto parts = StringUtils::split(controlProcessedLine, ' ');
            if (parts.size() > 1) {
                try {
                    task.totcore = std::stoi(parts[1]);
                    task.hasControl = true;
                } catch (const std::exception& e) {
                    // 忽略转换错误
                }
            }
        }
        // 解析 totmem
        else if (controlProcessedLine.find("totmem") == 0) {
            auto parts = StringUtils::split(controlProcessedLine, ' ');
            if (parts.size() > 1) {
                try {
                    task.totmem = std::stoi(parts[1]);
                    task.hasControl = true;
                } catch (const std::exception& e) {
                    // 忽略转换错误
                }
            }
        }
        // 解析 runifdef
        else if (controlProcessedLine.find("runifdef") == 0) {
            auto parts = StringUtils::split(controlProcessedLine, ' ');
            if (parts.size() > 1) {
                task.runifdef = parts[1];
                task.hasControl = true;
            }
        }
        // 解析 verbosity（p/t/空）
        else if (controlProcessedLine.find("verbosity") == 0) {
            auto parts = StringUtils::split(controlProcessedLine, ' ');
            if (parts.size() > 1) {
                std::string v = parts[1];
                // 仅接受单字符 p 或 t，否则视为空
                if (v == "p" || v == "t") {
                    task.gaussianVerbosity = v;
                } else {
                    task.gaussianVerbosity = "";
                }
                task.hasControl = true;
            } else {
                // 没有参数，表示显式要求空 verbosity（只写 #）
                task.gaussianVerbosity = "";
                task.hasControl = true;
            }
        }
    }
    endLine = controlLine - 1;  // 调整循环索引
}

void TaskParser::finalizeParsedTask(TaskInfo& task,
                                    const std::map<std::string, std::string>& defines) {
    // 替换source字段中的变量引用
    task.source = TaskInfo::replaceVariables(task.source, defines);

    // 如果关键词包含引号，去除它们
    if (task.keywords.size() >= 2 &&
        task.keywords.front() == '"' &&
        task.keywords.back() == '"') {
        task.keywords = task.keywords.substr(1, task.keywords.size() - 2);
    }
}

std::pair<std::string, std::string> TaskParser::parseModLine(const std::string& line) {
    // 解析简单的空格分隔的key-value对（如 "spin 1"）
    auto parts = StringUtils::split(line, ' ');
    if (parts.size() >= 2) {
        std::string key = parts[0];
        
        // 检查是否是 add 或 subtract 操作
        if (parts.size() >= 3 && (parts[1] == "add" || parts[1] == "subtract")) {
            std::string operation = parts[1];
            std::string value = parts[2];
            
            // 构造特殊格式的键值对，格式为 "key:operation:value"
            std::string specialKey = key + ":" + operation;
            return {specialKey, value};
        } else {
            // 将剩余部分重新组合为值（处理多个空格的情况）
            std::string value;
            for (size_t i = 1; i < parts.size(); ++i) {
                if (i > 1) value += " ";
                value += parts[i];
            }
            
            return {key, value};
        }
    }
    
    // 如果不是简单的空格分隔的格式，尝试YAML格式
    return parseYamlLine(line);
} 

bool TaskParser::isAmpIncludeDirective(const std::string& line, std::string& includePath) {
    includePath.clear();
    std::string trimmed = StringUtils::strip(line);
    if (trimmed.size() < 8 || trimmed[0] != '&') {
        return false;
    }

    const std::string keyword = "&INCLUDE";
    std::string directive = trimmed.substr(0, keyword.size());
    std::transform(directive.begin(), directive.end(), directive.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

    if (directive != keyword) {
        return false;
    }

    includePath = StringUtils::strip(trimmed.substr(keyword.size()));
    return !includePath.empty();
}

std::string TaskParser::resolveIncludePath(const std::string& includePath, const std::string& currentFilePath) {
    if (includePath.empty()) {
        return "";
    }

    if (PathUtils::isAbsolutePath(includePath)) {
        return includePath;
    }

    std::string baseDir;
    if (!currentFilePath.empty()) {
        baseDir = PathUtils::getDirname(currentFilePath);
    }

    if (baseDir.empty()) {
        return includePath;
    }

    return PathUtils::joinPath(baseDir, includePath);
}

void TaskParser::appendIncludedTasks(const std::string& includePath,
                                     const std::string& currentFilePath,
                                     TaskFileData& data) {
    std::string fullPath = resolveIncludePath(includePath, currentFilePath);
    if (fullPath.empty()) {
        Logger::getInstance().warning("Warning: Empty path in &INCLUDE directive.");
        return;
    }

    if (!PathUtils::fileExists(fullPath)) {
        Logger::getInstance().warning("Warning: Included task file not found: " + fullPath);
        return;
    }

    std::ifstream file(fullPath);
    if (!file.is_open()) {
        Logger::getInstance().warning("Warning: Cannot open included task file: " + fullPath);
        return;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();

    TaskFileData includedData = parseContentInternal(buffer.str(), fullPath, data.defines);

    for (auto& task : includedData.tasks) {
        data.tasks.push_back(task);
    }
}