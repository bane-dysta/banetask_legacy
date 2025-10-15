#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <regex>
#include <filesystem>
#include "utils/StringUtils.h"
#include "utils/PathUtils.h"
#include "utils/EnvUtils.h"
#include "Logger.h"

namespace fs = std::filesystem;

// 自定义函数：更改文件扩展名
std::string changeFileExtension(const std::string& filePath, const std::string& newExtension) {
    size_t dotPos = filePath.find_last_of('.');
    if (dotPos != std::string::npos) {
        return filePath.substr(0, dotPos) + newExtension;
    }
    return filePath + newExtension;
}

// 处理旧格式中的命令行，转换为新格式的命令
std::vector<std::string> parseOldCommands(const std::string& oldCommandLine) {
    std::vector<std::string> processCommands;
    std::vector<std::string> preprocessCommands;
    
    // 移除!前缀
    std::string line = oldCommandLine;
    if (line.length() > 0 && line[0] == '!') {
        line = StringUtils::trim(line.substr(1));
    }
    
    // 使用正则表达式匹配所有的函数调用
    // 格式为：函数名=(参数1|参数2|...) 或 函数名=(参数1>目标|参数2>目标|...)
    std::regex functionPattern(R"((\w+)=\(([^)]+)\))");
    
    auto begin = std::sregex_iterator(line.begin(), line.end(), functionPattern);
    auto end = std::sregex_iterator();
    
    for (std::sregex_iterator i = begin; i != end; ++i) {
        std::smatch match = *i;
        std::string funcName = match[1].str();
        std::string params = match[2].str();
        
        // 检查是否为预处理命令
        bool isPreprocess = false;
        if (funcName.substr(0, 4) == "pre_") {
            isPreprocess = true;
            funcName = funcName.substr(4);
        }
        
        // 处理命令参数，将由|分隔的参数拆分
        std::vector<std::string> paramList = StringUtils::split(params, '|');
        
        for (const auto& param : paramList) {
            // 处理特殊情况：copy=(*.fchk>../FCclasses)
            if (funcName == "copy" && param.find('>') != std::string::npos) {
                size_t arrowPos = param.find('>');
                std::string source = StringUtils::trim(param.substr(0, arrowPos));
                std::string target = StringUtils::trim(param.substr(arrowPos + 1));
                
                // 替换*为[inputname]
                source = StringUtils::replace(source, "*", "[inputname]");
                
                // 生成新的命令格式
                std::string newCommand = funcName + " " + source + "," + target;
                
                if (isPreprocess) {
                    preprocessCommands.push_back(newCommand);
                } else {
                    processCommands.push_back(newCommand);
                }
            }
            // 处理特殊情况：multiwfn=(hole123>*.fchk|fmo>*.fchk)
            else if (funcName == "multiwfn" && param.find('>') != std::string::npos) {
                size_t arrowPos = param.find('>');
                std::string template_name = StringUtils::trim(param.substr(0, arrowPos));
                std::string input_file = StringUtils::trim(param.substr(arrowPos + 1));
                
                // 替换*为[inputname]
                input_file = StringUtils::replace(input_file, "*", "[inputname]");
                
                // multiwfn命令参数顺序在新格式中是反的：先文件名，后模板名
                std::string newCommand = funcName + " " + input_file + "," + template_name;
                
                if (isPreprocess) {
                    preprocessCommands.push_back(newCommand);
                } else {
                    processCommands.push_back(newCommand);
                }
            }
            // 处理简单的函数调用：scripts=(fchk)
            else {
                std::string paramValue = StringUtils::trim(param);
                
                // 替换*为[inputname]
                paramValue = StringUtils::replace(paramValue, "*", "[inputname]");
                
                // 生成新的命令格式
                std::string newCommand = funcName + " " + paramValue;
                
                if (isPreprocess) {
                    preprocessCommands.push_back(newCommand);
                } else {
                    processCommands.push_back(newCommand);
                }
            }
        }
    }
    
    // 先返回预处理命令，再返回处理命令
    std::vector<std::string> allCommands = preprocessCommands;
    allCommands.insert(allCommands.end(), processCommands.begin(), processCommands.end());
    
    return allCommands;
}

// 将旧格式的.task文件转换为新格式的.bt文件
bool convertTaskToBt(const std::string& inputPath, const std::string& outputPath) {
    auto& logger = Logger::getInstance();
    
    std::ifstream inputFile(inputPath);
    if (!inputFile.is_open()) {
        logger.error("无法打开输入文件: " + inputPath);
        return false;
    }
    
    std::ofstream outputFile(outputPath);
    if (!outputFile.is_open()) {
        logger.error("无法创建输出文件: " + outputPath);
        return false;
    }
    
    logger.info("正在将 " + inputPath + " 转换为 " + outputPath);
    
    std::string line;
    std::string currentBlock;
    std::string currentSource;
    std::vector<std::string> processCommands;
    std::vector<std::string> preprocessCommands;
    std::string keywords;
    
    // 解析状态机状态
    enum ParseState {
        OUTSIDE_BLOCK,
        INSIDE_BLOCK
    };
    
    ParseState state = OUTSIDE_BLOCK;
    bool isFirstBlock = true;  // 添加标志，跟踪是否是第一个块
    
    // 读取输入文件的每一行
    while (std::getline(inputFile, line)) {
        line = StringUtils::trim(line);
        
        // 跳过空行
        if (line.empty()) {
            continue;
        }
        
        if (state == OUTSIDE_BLOCK) {
            // 检查是否是块开始行
            if (line[0] == '$') {
                currentBlock = line;
                state = INSIDE_BLOCK;
                
                // 如果不是第一个块，先添加一个空行
                if (!isFirstBlock) {
                    outputFile << std::endl;
                } else {
                    isFirstBlock = false;
                }
                
                // 将块标题写入输出文件
                outputFile << currentBlock << std::endl;
            } else {
                // 不在块内的其他行直接复制
                outputFile << line << std::endl;
            }
        } else {
            // 在块内的处理
            
            // 检查是否是新的块开始
            if (line[0] == '$') {
                // 处理上一个块的数据
                if (!preprocessCommands.empty()) {
                    outputFile << "    %preprocess" << std::endl;
                    for (const auto& cmd : preprocessCommands) {
                        outputFile << "        " << cmd << std::endl;
                    }
                }
                
                if (!processCommands.empty()) {
                    outputFile << "    %process" << std::endl;
                    for (const auto& cmd : processCommands) {
                        outputFile << "        " << cmd << std::endl;
                    }
                }
                
                // 重置状态
                currentBlock = line;
                currentSource = "";
                keywords = "";
                preprocessCommands.clear();
                processCommands.clear();
                
                // 在块之间添加空行
                outputFile << std::endl;
                
                // 写入新块的标题
                outputFile << currentBlock << std::endl;
            }
            // 检查是否是源行
            else if (line[0] == '%') {
                currentSource = line.substr(1);
                
                // 写入转换后的源行
                outputFile << "    %source " << currentSource << std::endl;
            }
            // 检查是否是命令行
            else if (line[0] == '!') {
                auto commands = parseOldCommands(line);
                
                // 分离预处理命令和处理命令
                for (const auto& cmd : commands) {
                    // 简单地通过前缀判断是预处理还是处理命令
                    // 这里可能不是很准确，应根据实际情况调整
                    if (cmd.find("pre_") == 0) {
                        preprocessCommands.push_back(cmd.substr(4)); // 去除pre_前缀
                    } else {
                        processCommands.push_back(cmd);
                    }
                }
            }
            // 检查是否是关键词行
            else if (line[0] == '#') {
                keywords = StringUtils::trim(line.substr(1));
                
                // 写入转换后的关键词行
                outputFile << "    %keywords \"" << keywords << "\"" << std::endl;
            }
            // 检查是否是下一个块的开始
            else if (line[0] == '$') {
                // 处理当前块的剩余数据
                if (!preprocessCommands.empty()) {
                    outputFile << "    %preprocess" << std::endl;
                    for (const auto& cmd : preprocessCommands) {
                        outputFile << "        " << cmd << std::endl;
                    }
                }
                
                if (!processCommands.empty()) {
                    outputFile << "    %process" << std::endl;
                    for (const auto& cmd : processCommands) {
                        outputFile << "        " << cmd << std::endl;
                    }
                }
                
                // 重置状态，开始新块
                state = OUTSIDE_BLOCK;
                currentBlock = line;
                currentSource = "";
                keywords = "";
                preprocessCommands.clear();
                processCommands.clear();
                
                // 在新块前添加空行
                outputFile << std::endl;
                
                // 写入新块的标题
                outputFile << currentBlock << std::endl;
                state = INSIDE_BLOCK;
            }
            // 其他行直接复制
            else {
                outputFile << "    " << line << std::endl;
            }
        }
    }
    
    // 处理文件结尾时最后一个块的剩余数据
    if (state == INSIDE_BLOCK) {
        if (!preprocessCommands.empty()) {
            outputFile << "    %preprocess" << std::endl;
            for (const auto& cmd : preprocessCommands) {
                outputFile << "        " << cmd << std::endl;
            }
        }
        
        if (!processCommands.empty()) {
            outputFile << "    %process" << std::endl;
            for (const auto& cmd : processCommands) {
                outputFile << "        " << cmd << std::endl;
            }
        }
    }
    
    inputFile.close();
    outputFile.close();
    
    logger.info("转换完成: " + outputPath);
    return true;
}

// 批量转换目录下的所有.task文件
void batchConvert(const std::string& directory) {
    auto& logger = Logger::getInstance();
    std::vector<std::string> taskFiles;
    
    try {
        for (const auto& entry : fs::recursive_directory_iterator(directory)) {
            if (entry.is_regular_file() && entry.path().extension() == ".task") {
                taskFiles.push_back(entry.path().string());
            }
        }
    } catch (const fs::filesystem_error& e) {
        logger.error("遍历目录失败: " + std::string(e.what()));
        return;
    }
    
    if (taskFiles.empty()) {
        logger.info("未找到.task文件");
        return;
    }
    
    logger.info("找到 " + std::to_string(taskFiles.size()) + " 个.task文件");
    
    int successCount = 0;
    for (const auto& taskFile : taskFiles) {
        std::string outputPath = changeFileExtension(taskFile, ".bt");
        
        if (convertTaskToBt(taskFile, outputPath)) {
            successCount++;
        }
    }
    
    logger.info("成功转换 " + std::to_string(successCount) + " 个文件");
}

void printUsage(const std::string& programName) {
    std::cout << "用法: " << programName << " [选项] [文件或目录路径]" << std::endl;
    std::cout << "选项:" << std::endl;
    std::cout << "  -h, --help    显示帮助信息" << std::endl;
    std::cout << "  -d, --debug   启用调试日志" << std::endl;
    std::cout << "  -b, --batch   批量模式，转换指定目录下所有.task文件" << std::endl;
    std::cout << "示例:" << std::endl;
    std::cout << "  " << programName << " input.task            # 转换单个文件为input.bt" << std::endl;
    std::cout << "  " << programName << " -b path/to/directory  # 转换目录下所有.task文件" << std::endl;
}

int main(int argc, char* argv[]) {
    // 初始化日志
    Logger::getInstance().init("banetrans.log", Logger::LogLevel::INFO, Logger::LogLevel::WARNING);
    
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }
    
    bool batchMode = false;
    bool debugMode = false;
    std::string inputPath;
    
    // 解析命令行参数
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        } else if (arg == "-d" || arg == "--debug") {
            debugMode = true;
            // 重新初始化日志系统，设置为DEBUG级别
            Logger::getInstance().init("banetrans.log", Logger::LogLevel::DEBUG, Logger::LogLevel::WARNING);
        } else if (arg == "-b" || arg == "--batch") {
            batchMode = true;
        } else if (arg[0] != '-') {
            inputPath = arg;
        } else {
            std::cerr << "未知选项: " << arg << std::endl;
            printUsage(argv[0]);
            return 1;
        }
    }
    
    if (inputPath.empty()) {
        std::cerr << "错误: 未指定输入路径" << std::endl;
        printUsage(argv[0]);
        return 1;
    }
    
    if (batchMode) {
        if (!fs::is_directory(inputPath)) {
            std::cerr << "错误: 批量模式下需要指定一个目录" << std::endl;
            return 1;
        }
        
        batchConvert(inputPath);
    } else {
        if (!fs::is_regular_file(inputPath)) {
            std::cerr << "错误: 指定的文件不存在" << std::endl;
            return 1;
        }
        
        if (PathUtils::getExtension(inputPath) != ".task") {
            std::cerr << "警告: 输入文件不是.task文件" << std::endl;
        }
        
        std::string outputPath = changeFileExtension(inputPath, ".bt");
        
        if (!convertTaskToBt(inputPath, outputPath)) {
            std::cerr << "转换失败" << std::endl;
            return 1;
        }
        
        std::cout << "成功将 " << inputPath << " 转换为 " << outputPath << std::endl;
    }
    
    // 关闭日志
    Logger::getInstance().close();
    Logger::reset();
    
    return 0;
} 