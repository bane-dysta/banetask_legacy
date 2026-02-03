#include "utils/TaskUtils.h"
#include "utils/PathUtils.h"
#include "utils/StringUtils.h"
#include "Logger.h"
#include <iostream>
#include <fstream>
#include <regex>
#include <algorithm>
#include <sstream>
#include <cstdlib>
#include <unistd.h>
#include <sys/wait.h>
#include <experimental/filesystem>
#include <map>
#include <set>

namespace fs = std::experimental::filesystem;

std::string TaskUtils::findUniqueBtFile(const std::string& directory) {
    std::vector<std::string> files = PathUtils::listFiles(directory, "*.bt");
    
    if (files.empty()) {
        return "";
    } else if (files.size() == 1) {
        return PathUtils::joinPath(directory, files[0]);
    } else {
        // 多个bt文件，返回空字符串表示不唯一
        return "";
    }
}

bool TaskUtils::isProjectTemplateBt(const std::string& btFilePath) {
    if (!PathUtils::fileExists(btFilePath)) {
        return false;
    }
    
    std::string dir = PathUtils::getDirname(btFilePath);
    std::string baseName = PathUtils::getBasename(btFilePath);
    std::string nameWithoutExt = StringUtils::replace(baseName, PathUtils::getExtension(baseName), "");
    
    // 检查是否存在同名的xyz、com、gjf文件
    std::vector<std::string> exts = {".xyz", ".com", ".gjf"};
    for (const auto& ext : exts) {
        std::string testFile = PathUtils::joinPath(dir, nameWithoutExt + ext);
        if (PathUtils::fileExists(testFile)) {
            return false;
        }
    }
    
    return true;
}

std::vector<std::string> TaskUtils::parseTaskBlocks(const std::string& btFilePath) {
    std::vector<std::string> taskBlocks;
    
    std::string content;
    if (!PathUtils::readFileToString(btFilePath, content)) {
        return taskBlocks;
    }
    
    std::vector<std::string> lines = StringUtils::split(content, '\n');
    
    for (const auto& line : lines) {
        std::string trimmed = StringUtils::trim(line);
        if (trimmed.empty() || trimmed[0] == '#') {
            continue;
        }
        
        if (trimmed[0] == '$') {
            // 提取任务块名称，去掉$和可能的引号
            std::string taskName = trimmed.substr(1);
            taskName = StringUtils::trim(taskName);
            
            // 去掉引号（如果有的话）
            if (taskName.size() >= 2 && taskName[0] == '"' && taskName.back() == '"') {
                taskName = taskName.substr(1, taskName.size() - 2);
            }
            
            if (!taskName.empty()) {
                taskBlocks.push_back(taskName);
            }
        }
    }
    
    return taskBlocks;
}

std::vector<std::string> TaskUtils::findMatchingDirectories(const std::string& projectDir, 
                                                           const std::vector<std::string>& selectedBlocks) {
    std::vector<std::string> matchingDirs;
    
    if (!PathUtils::directoryExists(projectDir)) {
        return matchingDirs;
    }
    
    // 获取项目目录下的所有子目录（任务目录）
    std::vector<std::string> taskDirs = PathUtils::listFiles(projectDir);
    
    for (const auto& taskDir : taskDirs) {
        std::string taskDirPath = PathUtils::joinPath(projectDir, taskDir);
        
        // 跳过非目录项
        if (!PathUtils::directoryExists(taskDirPath)) {
            continue;
        }
        
        // 检查任务目录中是否包含任何.bt文件
        std::vector<std::string> btFiles = PathUtils::listFiles(taskDirPath, "*.bt");
            
        // 如果任务目录包含.bt文件，则添加到结果列表
        if (!btFiles.empty()) {
            matchingDirs.push_back(taskDirPath);
        }
    }
    
    return matchingDirs;
}

bool TaskUtils::clearTaskQuotes(const std::string& btFilePath, const std::vector<std::string>& taskBlocks) {
    std::string content;
    if (!PathUtils::readFileToString(btFilePath, content)) {
        return false;
    }
    
    for (const auto& taskName : taskBlocks) {
        // 创建带引号的任务标题模式
        std::string quotedPattern = "$\"" + taskName + "\"";
        std::string unquotedPattern = "$" + taskName;
        
        // 替换带引号的任务标题为不带引号的
        content = StringUtils::replace(content, quotedPattern, unquotedPattern);
    }
    
    return PathUtils::writeStringToFile(btFilePath, content);
}

bool TaskUtils::executeCommand(const std::string& directory, const std::string& command) {
    // 保存当前目录
    std::string currentDir = PathUtils::getCurrentDirectory();
    
    // 切换到目标目录
    if (chdir(directory.c_str()) != 0) {
        return false;
    }
    
    // 执行命令
    int result = system(command.c_str());
    
    // 恢复原目录
    chdir(currentDir.c_str());
    
    // 检查命令执行结果
    return WEXITSTATUS(result) == 0;
}

std::vector<int> TaskUtils::getUserSelection(const std::string& prompt, int maxIndex) {
    std::vector<int> selection;
    
    std::cout << prompt << std::endl;
    std::cout << "Input index (e.g. 1 2 3 or 1,2,3): ";
    
    std::string input;
    std::getline(std::cin, input);
    
    if (input.empty()) {
        return selection;
    }
    
    // 将逗号替换为空格
    input = StringUtils::replace(input, ",", " ");
    
    // 分割输入
    std::vector<std::string> tokens = StringUtils::split(input, ' ');
    
    for (const auto& token : tokens) {
        std::string trimmed = StringUtils::trim(token);
        if (trimmed.empty()) {
            continue;
        }
        
        try {
            int index = std::stoi(trimmed);
            if (index >= 1 && index <= maxIndex) {
                selection.push_back(index - 1); // 转换为0-based索引
            }
        } catch (...) {
            // 忽略无效输入
        }
    }
    
    // 去重并排序
    std::sort(selection.begin(), selection.end());
    selection.erase(std::unique(selection.begin(), selection.end()), selection.end());
    
    return selection;
}

std::vector<std::string> TaskUtils::listScripts(const std::string& scriptsDir) {
    std::vector<std::string> scripts;
    
    if (!PathUtils::directoryExists(scriptsDir)) {
        return scripts;
    }
    
    // 查找可执行脚本文件
    std::vector<std::string> files = PathUtils::listFiles(scriptsDir);
    for (const auto& file : files) {
        std::string filePath = PathUtils::joinPath(scriptsDir, file);
        if (PathUtils::fileExists(filePath)) {
            scripts.push_back(file);
        }
    }
    
    return scripts;
}

void TaskUtils::redoTaskFile(const std::string& filePath) {
    std::string content;
    if (!PathUtils::readFileToString(filePath, content)) {
        std::cerr << "无法读取文件: " << filePath << std::endl;
        return;
    }
    
    // 使用正则表达式匹配并替换带引号的任务名
    std::regex pattern(R"(\$\"([^\"]+)\")");
    content = std::regex_replace(content, pattern, R"($\1)", std::regex_constants::format_sed);
    
    if (!PathUtils::writeStringToFile(filePath, content)) {
        std::cerr << "无法写入文件: " << filePath << std::endl;
        return;
    }
    
    std::cout << "已重置文件: " << filePath << std::endl;
}

void TaskUtils::redoAllTasks() {
    try {
        int deletedCount = 0;
        
        // 递归搜索所有 bt.status 文件
        for (const auto& entry : fs::recursive_directory_iterator(".")) {
            if (entry.path().filename() == "bt.status") {
                try {
                    fs::remove(entry.path());
                    std::cout << "已删除: " << entry.path().string() << std::endl;
                    deletedCount++;
                } catch (const fs::filesystem_error& e) {
                    std::cerr << "无法删除: " << entry.path().string() << " - " << e.what() << std::endl;
                }
            }
        }
        
        if (deletedCount == 0) {
            std::cout << "未找到任何 bt.status 文件" << std::endl;
        } else {
            std::cout << "\n共删除 " << deletedCount << " 个 bt.status 文件" << std::endl;
        }
    } catch (const fs::filesystem_error& e) {
        std::cerr << "文件系统错误: " << e.what() << std::endl;
    }
}

std::string TaskUtils::selectTaskFile(const std::string& directory) {
    std::vector<std::string> taskFiles;
    
    try {
        for (const auto& entry : fs::directory_iterator(directory)) {
            if (entry.path().extension() == ".bt") {
                taskFiles.push_back(entry.path().string());
            }
        }
    } catch (const fs::filesystem_error& e) {
        std::cerr << "文件系统错误: " << e.what() << std::endl;
        return "";
    }
    
    if (taskFiles.empty()) {
        std::cerr << "错误：未找到.bt文件" << std::endl;
        return "";
    }
    
    if (taskFiles.size() == 1) {
        return taskFiles[0];
    }
    
    // 多个task文件时，让用户选择
    std::cout << "\n找到多个bt文件:" << std::endl;
    for (size_t i = 0; i < taskFiles.size(); ++i) {
        std::cout << (i + 1) << ". " << fs::path(taskFiles[i]).filename().string() << std::endl;
    }
    
    while (true) {
        std::cout << "\n请选择要使用的bt文件 (输入序号): ";
        std::string input;
        std::getline(std::cin, input);
        
        try {
            int choice = std::stoi(input);
            if (choice >= 1 && choice <= static_cast<int>(taskFiles.size())) {
                return taskFiles[choice - 1];
            }
        } catch (...) {}
        
        std::cout << "无效的选择，请重试" << std::endl;
    }
}

std::vector<std::string> TaskUtils::collectGeometryFiles(const std::string& directory) {
    std::vector<std::string> geomFiles;
    std::vector<std::string> extensions = {".xyz", ".gjf", ".com", ".log"};
    
    try {
        for (const auto& entry : fs::directory_iterator(directory)) {
            std::string ext = entry.path().extension().string();
            if (std::find(extensions.begin(), extensions.end(), ext) != extensions.end()) {
                geomFiles.push_back(entry.path().string());
            }
        }
    } catch (const fs::filesystem_error& e) {
        std::cerr << "文件系统错误: " << e.what() << std::endl;
        return geomFiles;
    }
    
    if (geomFiles.empty()) {
        std::cerr << "错误：未找到几何文件(.xyz, .gjf, .com, .log)" << std::endl;
    }
    
    return geomFiles;
}

void TaskUtils::createTaskDirectory(const std::string& projectPath, const std::string& geomFile, const std::string& mainBtFile) {
    fs::path geomPath(geomFile);
    std::string baseName = geomPath.stem().string();
    fs::path taskDir = fs::path(projectPath) / baseName;
    
    try {
        if (fs::exists(taskDir)) {
            std::cout << "警告：目录已存在 " << taskDir.string() << std::endl;
            return;
        }
        
        // 创建目录
        fs::create_directories(taskDir);
        
        // 复制几何文件
        fs::copy(geomFile, taskDir / geomPath.filename());
        
        // 创建指向.projbt文件的符号链接
        fs::path mainBtPath(mainBtFile);
        fs::path btFilePath = taskDir / (baseName + ".bt");
        
        try {
            // 计算从任务目录到.projbt文件的相对路径
            fs::path relativePath = "../" + mainBtPath.filename().string();
            
            // 创建符号链接
            fs::create_symlink(relativePath, btFilePath);
            std::cout << "已创建任务：" << baseName << " (符号链接到.projbt)" << std::endl;
        } catch (const fs::filesystem_error& e) {
            std::cerr << "错误：创建符号链接失败: " << e.what() << std::endl;
        }
        
    } catch (const fs::filesystem_error& e) {
        std::cerr << "错误：创建任务 " << baseName << " 失败 - " << e.what() << std::endl;
    }
}

// === 新增的.projbt相关函数实现 ===

bool TaskUtils::isProjectDirectory(const std::string& directory) {
    if (!PathUtils::directoryExists(directory)) {
        return false;
    }
    
    // 查找.projbt文件
    std::vector<std::string> files = PathUtils::listFiles(directory);
    for (const auto& file : files) {
        if (file.find(".projbt") != std::string::npos) {
            return true;
        }
    }
    
    return false;
}

std::string TaskUtils::findProjbtFile(const std::string& projectDir) {
    if (!PathUtils::directoryExists(projectDir)) {
        return "";
    }
    
    std::vector<std::string> files = PathUtils::listFiles(projectDir);
    for (const auto& file : files) {
        if (file.find(".projbt") != std::string::npos) {
            return PathUtils::joinPath(projectDir, file);
        }
    }
    
    return "";
}

std::vector<std::string> TaskUtils::findTaskDirectories(const std::string& projectDir) {
    std::vector<std::string> taskDirs;
    
    if (!PathUtils::directoryExists(projectDir)) {
        return taskDirs;
    }
    
    std::vector<std::string> items = PathUtils::listFiles(projectDir);
    for (const auto& item : items) {
        std::string itemPath = PathUtils::joinPath(projectDir, item);
        
        // 检查是否为目录且不是隐藏文件
        if (PathUtils::directoryExists(itemPath) && item[0] != '.') {
            // 检查目录中是否包含bt文件
            std::vector<std::string> dirFiles = PathUtils::listFiles(itemPath);
            for (const auto& dirFile : dirFiles) {
                if (PathUtils::getExtension(dirFile) == ".bt") {
                    taskDirs.push_back(itemPath);
                    break;
                }
            }
        }
    }
    
    return taskDirs;
}

bool TaskUtils::applyTaskBlocksFromProjbt(const std::string& projbtFile, 
                                         const std::vector<std::string>& taskBlocks,
                                         const std::string& targetBtFile) {
    // 读取.projbt文件内容
    std::string projbtContent;
    if (!PathUtils::readFileToString(projbtFile, projbtContent)) {
        std::cerr << "错误：无法读取.projbt文件: " << projbtFile << std::endl;
        return false;
    }
    
    // 读取目标bt文件内容
    std::string targetContent;
    if (!PathUtils::readFileToString(targetBtFile, targetContent)) {
        std::cerr << "错误：无法读取目标bt文件: " << targetBtFile << std::endl;
        return false;
    }
    
    // 解析.projbt文件中的任务块
    std::map<std::string, std::string> projbtBlocks;
    std::vector<std::string> lines = StringUtils::split(projbtContent, '\n');
    
    std::string currentBlockName;
    std::vector<std::string> currentBlockLines;
    
    for (const auto& line : lines) {
        if (line.empty() || line[0] == '#') {
            if (!currentBlockName.empty()) {
                currentBlockLines.push_back(line);
            }
            continue;
        }
        
        if (line[0] == '$') {
            // 保存之前的块
            if (!currentBlockName.empty()) {
                projbtBlocks[currentBlockName] = StringUtils::join(currentBlockLines, "\n");
            }
            
            // 开始新的块
            currentBlockName = StringUtils::trim(line.substr(1));
            // 去掉可能的引号
            if (currentBlockName.size() >= 2 && currentBlockName[0] == '"' && currentBlockName.back() == '"') {
                currentBlockName = currentBlockName.substr(1, currentBlockName.size() - 2);
            }
            currentBlockLines.clear();
            currentBlockLines.push_back(line);
        } else if (!currentBlockName.empty()) {
            currentBlockLines.push_back(line);
        }
    }
    
    // 保存最后一个块
    if (!currentBlockName.empty()) {
        projbtBlocks[currentBlockName] = StringUtils::join(currentBlockLines, "\n");
    }
    
    // 解析目标bt文件中的任务块
    std::map<std::string, std::string> targetBlocks;
    std::vector<std::string> targetLines = StringUtils::split(targetContent, '\n');
    
    currentBlockName = "";
    currentBlockLines.clear();
    std::vector<std::string> headerLines; // 保存文件开头的非任务块内容
    bool inTaskBlock = false;
    std::vector<std::string> originalBlockOrder; // 保存原始任务块顺序
    
    for (const auto& line : targetLines) {
        if (line.empty() || line[0] == '#') {
            if (inTaskBlock && !currentBlockName.empty()) {
                currentBlockLines.push_back(line);
            } else if (!inTaskBlock) {
                headerLines.push_back(line);
            }
            continue;
        }
        
        if (line[0] == '$') {
            // 保存之前的块
            if (!currentBlockName.empty()) {
                targetBlocks[currentBlockName] = StringUtils::join(currentBlockLines, "\n");
            }
            
            // 开始新的块
            std::string blockName = StringUtils::trim(line.substr(1));
            // 去掉可能的引号
            if (blockName.size() >= 2 && blockName[0] == '"' && blockName.back() == '"') {
                blockName = blockName.substr(1, blockName.size() - 2);
            }
            currentBlockName = blockName;
            originalBlockOrder.push_back(blockName);
            currentBlockLines.clear();
            currentBlockLines.push_back(line);
            inTaskBlock = true;
        } else if (inTaskBlock && !currentBlockName.empty()) {
            currentBlockLines.push_back(line);
        } else if (!inTaskBlock) {
            headerLines.push_back(line);
        }
    }
    
    // 保存最后一个块
    if (!currentBlockName.empty()) {
        targetBlocks[currentBlockName] = StringUtils::join(currentBlockLines, "\n");
    }
    
    // 用.projbt中的任务块替换或添加到目标文件中
    for (const auto& taskBlock : taskBlocks) {
        if (projbtBlocks.find(taskBlock) != projbtBlocks.end()) {
            targetBlocks[taskBlock] = projbtBlocks[taskBlock];
            
            // 如果是新的任务块，添加到原始顺序列表中
            if (std::find(originalBlockOrder.begin(), originalBlockOrder.end(), taskBlock) == originalBlockOrder.end()) {
                originalBlockOrder.push_back(taskBlock);
            }
        }
    }
    
    // 重新构建目标文件内容
    std::vector<std::string> newContent;
    
    // 添加文件头部内容
    for (const auto& line : headerLines) {
        newContent.push_back(line);
    }
    
    // 按原始顺序添加任务块
    for (const auto& blockName : originalBlockOrder) {
        if (targetBlocks.find(blockName) != targetBlocks.end()) {
            if (!newContent.empty() && !newContent.back().empty()) {
                newContent.push_back(""); // 添加空行分隔
            }
            newContent.push_back(targetBlocks[blockName]);
        }
    }
    
    // 写入目标文件
    std::string finalContent = StringUtils::join(newContent, "\n");
    if (!PathUtils::writeStringToFile(targetBtFile, finalContent)) {
        std::cerr << "错误：无法写入目标bt文件: " << targetBtFile << std::endl;
        return false;
    }
    
    return true;
}

bool TaskUtils::updateProjectTaskFiles(const std::string& projectDir,
                                      const std::string& projbtFile,
                                      const std::vector<std::string>& taskBlocks) {
    // 查找所有任务目录
    std::vector<std::string> taskDirs = findTaskDirectories(projectDir);
    
    if (taskDirs.empty()) {
        std::cout << "项目中没有找到任务目录" << std::endl;
        return false;
    }
    
    int successCount = 0;
    for (const auto& taskDir : taskDirs) {
        // 查找任务目录中的bt文件
        std::vector<std::string> btFiles = PathUtils::listFiles(taskDir, "*.bt");
        
        if (btFiles.empty()) {
            std::cout << "警告：任务目录 " << taskDir << " 中没有找到bt文件" << std::endl;
            continue;
        }
        
        // 通常每个任务目录只有一个bt文件
        std::string btFile = PathUtils::joinPath(taskDir, btFiles[0]);
        
        std::cout << "更新任务文件: " << btFile << std::endl;
        
        if (applyTaskBlocksFromProjbt(projbtFile, taskBlocks, btFile)) {
            successCount++;
        } else {
            std::cerr << "警告：更新任务文件失败: " << btFile << std::endl;
        }
    }
    
    std::cout << "完成！成功更新 " << successCount << "/" << taskDirs.size() << " 个任务文件" << std::endl;
    
    return successCount > 0;
} 

bool TaskUtils::checkNormalTermination(const std::string& logFilePath, bool checkLastLineOnly) {
    if (!PathUtils::fileExists(logFilePath)) {
        return false;
    }

    // Gaussian 的正常结束标志也在文件尾部，使用 tail 读取避免整文件扫描
    if (checkLastLineOnly) {
        size_t tailLines = 3;
        std::vector<std::string> tail;
        if (!PathUtils::readLastLines(logFilePath, tailLines, tail) || tail.empty()) {
            return false;
        }

        for (auto it = tail.rbegin(); it != tail.rend(); ++it) {
            if (it->find("Normal termination") != std::string::npos) {
                return true;
            }
        }
        return false;
    } else {
        // 当配置 IF_WAIT_FREQ = FALSE 时，扫描整个文件查找 "Normal termination"
        std::string content;
        if (!PathUtils::readFileToString(logFilePath, content)) {
            return false;
        }
        return content.find("Normal termination") != std::string::npos;
    }
}


bool TaskUtils::isOrcaTaskCompleted(const std::string& logFilePath) {
    auto& logger = Logger::getInstance();

    if (!PathUtils::fileExists(logFilePath)) {
        return false;
    }

    // 只读取文件尾部（避免整文件I/O）
    std::vector<std::string> tail;
    if (!PathUtils::readLastLines(logFilePath, 100, tail) || tail.empty()) {
        logger.warning("Log file is empty or unreadable: " + logFilePath);
        return false;
    }

    const std::string orcaTerminationFlag = "****ORCA TERMINATED NORMALLY****";
    for (auto it = tail.rbegin(); it != tail.rend(); ++it) {
        if (it->find(orcaTerminationFlag) != std::string::npos) {
            logger.debug("Found ORCA termination flag in log: " + logFilePath);
            return true;
        }
    }

    return false;
}


bool TaskUtils::checkTaskCompletion(const std::string& logFilePath, bool checkLastLineOnly) {
    if (!PathUtils::fileExists(logFilePath)) {
        return false;
    }

    if (checkLastLineOnly) {
        size_t tailLines = 3;
        std::vector<std::string> tail;
        if (!PathUtils::readLastLines(logFilePath, tailLines, tail) || tail.empty()) {
            return false;
        }

        // 统一在文件尾部检查 ORCA / Gaussian 的正常结束标志
        for (auto it = tail.rbegin(); it != tail.rend(); ++it) {
            const std::string& line = *it;
            if (line.find("****ORCA TERMINATED NORMALLY****") != std::string::npos) {
                return true;
            }
            if (line.find("Normal termination") != std::string::npos) {
                return true;
            }
        }
        return false;
    } else {
        // 当 IF_WAIT_FREQ = FALSE 时，扫描整个文件查找完成标志（避免尾部截断带来的漏检）
        std::string content;
        if (!PathUtils::readFileToString(logFilePath, content)) {
            return false;
        }

        if (content.find("****ORCA TERMINATED NORMALLY****") != std::string::npos) {
            return true;
        }
        if (content.find("Normal termination") != std::string::npos) {
            return true;
        }
        return false;
    }
}


bool TaskUtils::markTaskAsCompleted(const std::string& btFilePath, const std::string& taskName) {
    // 获取bt文件所在目录
    std::string btDir = PathUtils::getDirname(btFilePath);

    // bt.status文件路径
    std::string statusFilePath = PathUtils::joinPath(btDir, "bt.status");

    // 低成本写入：直接追加一行（避免读全文件 + 重写）
    std::ofstream out(statusFilePath, std::ios::out | std::ios::app);
    if (!out.is_open()) {
        return false;
    }
    out << taskName << "\n";
    return !out.fail();
}


bool TaskUtils::isTaskCompleted(const std::string& btFilePath, const std::string& taskName) {
    // 获取bt文件所在目录
    std::string btDir = PathUtils::getDirname(btFilePath);
    
    // bt.status文件路径
    std::string statusFilePath = PathUtils::joinPath(btDir, "bt.status");
    
    // 检查文件是否存在
    if (!PathUtils::fileExists(statusFilePath)) {
        return false;
    }
    
    // 读取文件内容
    std::string content;
    if (!PathUtils::readFileToString(statusFilePath, content)) {
        return false;
    }
    
    // 检查任务名是否在文件中
    std::vector<std::string> lines = StringUtils::split(content, '\n');
    for (const auto& line : lines) {
        if (StringUtils::trim(line) == taskName) {
            return true;
        }
    }
    
    return false;
}

bool TaskUtils::clearTaskStatus(const std::string& taskDir, const std::vector<std::string>& taskBlocks) {
    // bt.status文件路径
    std::string statusFilePath = PathUtils::joinPath(taskDir, "bt.status");
    
    // 检查文件是否存在
    if (!PathUtils::fileExists(statusFilePath)) {
        // 文件不存在，没有需要清除的内容
        return true;
    }
    
    // 读取文件内容
    std::string content;
    if (!PathUtils::readFileToString(statusFilePath, content)) {
        return false;
    }
    
    // 分割成行
    std::vector<std::string> lines = StringUtils::split(content, '\n');
    
    // 创建一个set用于快速查找要清除的任务块
    std::set<std::string> blocksToClear;
    for (const auto& block : taskBlocks) {
        blocksToClear.insert(block);
    }
    
    // 过滤掉要清除的任务块
    std::vector<std::string> newLines;
    for (const auto& line : lines) {
        std::string trimmed = StringUtils::trim(line);
        if (trimmed.empty()) {
            continue;
        }
        
        // 如果这个任务块不在要清除的列表中，保留它
        if (blocksToClear.find(trimmed) == blocksToClear.end()) {
            newLines.push_back(line);
        }
    }
    
    // 如果没有剩余内容，删除文件
    if (newLines.empty()) {
        try {
            fs::remove(statusFilePath);
            return true;
        } catch (const fs::filesystem_error& e) {
            return false;
        }
    }
    
    // 写回修改后的内容
    std::string newContent = StringUtils::join(newLines, "\n");
    if (!newContent.empty() && newContent.back() != '\n') {
        newContent += "\n";
    }
    
    return PathUtils::writeStringToFile(statusFilePath, newContent);
} 