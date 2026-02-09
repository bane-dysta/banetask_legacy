#include "input/GaussianInputGenerator.h"
#include "input/BaseInputGenerator.h"
#include "core/CommandProcessor.h"
#include "utils/PathUtils.h"
#include "utils/StringUtils.h"
#include "Logger.h"
#include <fstream>
#include <sstream>
#include <regex>
#include <iomanip>  // 添加 iomanip 头文件

bool GaussianInputGenerator::createGjf(const TaskInfo& taskInfo,
                                     const GeometryData& geomData,
                                     const std::string& outputDir,
                                     const std::string& sourceBasename,
                                     bool useGuess,
                                     const std::string& guessTaskName) {
    auto& logger = Logger::getInstance();
    
    if (!geomData.valid) {
        logger.error("Invalid GeometryData provided for task '" + taskInfo.blockName + "'.");
        return false;
    }

    // 确保输出目录存在
    if (!PathUtils::directoryExists(outputDir)) {
        if (!PathUtils::createDirectory(outputDir, true)) { // true for recursive creation
            logger.error("Failed to create output directory: " + outputDir);
            return false;
        }
    }

    // 展开关键词
    std::vector<std::string> expandedKeywords = expandKeywordSets(taskInfo.keywords);
    std::vector<std::string> identifiers = getKeywordIdentifiers(taskInfo.keywords, expandedKeywords);

    bool success = false; // 跟踪是否至少成功生成了一个文件

    // 为每个展开的关键词生成一个 .gjf 文件
    for (size_t i = 0; i < expandedKeywords.size(); ++i) {
        const std::string& currentKeyword = expandedKeywords[i];
        std::string keywordIdentifier = identifiers.empty() ? "" : (identifiers[i] + "_");

        // 构建输出文件名
        std::string outputBasename = keywordIdentifier + taskInfo.blockName + "_" + sourceBasename;
        std::string outputGjfPath = PathUtils::joinPath(outputDir, outputBasename + ".gjf");
        std::string chkPath = PathUtils::joinPath(outputDir, outputBasename + ".chk"); // Chk 文件路径

        std::ofstream gjfFile(outputGjfPath);
        if (!gjfFile.is_open()) {
            logger.error("Failed to open GJF file for writing: " + outputGjfPath);
            continue; // 继续尝试下一个关键词
        }

        try {
            std::stringstream content;

            // 1. 如果指定了%control，在最开头写入%nproc和%mem
            if (taskInfo.hasControl && taskInfo.totcore > 0) {
                content << "%nproc=" << taskInfo.totcore << "\n";
            }
            if (taskInfo.hasControl && taskInfo.totmem > 0) {
                content << "%mem=" << taskInfo.totmem << "MB\n";
            }

            // 2. 指定检查点文件
            content << "%chk=" << PathUtils::getBasename(chkPath) << "\n"; // 只写入文件名

            // 如果使用波函数初猜，添加%oldchk行
            if (useGuess && !guessTaskName.empty()) {
                // 构建上一级目录中的checkpoint文件路径
                std::string oldChkPath = "../" + guessTaskName + "/" + guessTaskName + "_" + sourceBasename + ".chk";
                content << "%oldchk=" << oldChkPath << "\n";
            }

            // 3. 写入计算关键词 (处理 [taskname] 占位符)
            std::string processedKeyword = StringUtils::replace(currentKeyword, "[taskname]", taskInfo.blockName);

            // 如果使用波函数初猜，添加guess=read关键词
            if (useGuess && processedKeyword.find("guess=read") == std::string::npos) {
                // 检查现有关键词中是否已包含guess关键词
                if (processedKeyword.find("guess=") == std::string::npos) {
                    // 没有找到任何guess关键词，添加guess=read
                    processedKeyword += " guess=read";
                }
            }

            // 根据 %control 中的 verbosity 决定路由行前缀 (#p / #t / #)
            std::string routePrefix = "#";
            if (taskInfo.hasControl) {
                if (!taskInfo.gaussianVerbosity.empty()) {
                    routePrefix += taskInfo.gaussianVerbosity;
                }
            }
            routePrefix += " ";
            content << routePrefix << processedKeyword << "\n\n"; // Gaussian 输入需要 # 开头

            // 4. 写入任务标题 (Block Name)
            content << taskInfo.blockName << "\n\n";

            // 5. 写入电荷和自旋多重度
            int charge, spinMultiplicity;
            taskInfo.applyModValuesAndLog(
                geomData.charge,
                geomData.spinMultiplicity,
                charge,
                spinMultiplicity
            );
            content << charge << " " << spinMultiplicity << "\n";

            // 6. 写入几何坐标
            for (const auto& coordLine : geomData.coordinates) {
                std::stringstream ss(coordLine);
                std::string atomSymbolOrNumber;
                double x, y, z;

                if (ss >> atomSymbolOrNumber >> x >> y >> z) {
                    bool isNumber = true;
                    for (char c : atomSymbolOrNumber) {
                        if (!std::isdigit(c)) {
                            isNumber = false;
                            break;
                        }
                    }

                    if (isNumber) {
                        content << atomSymbolOrNumber << " "
                                << std::fixed << std::setprecision(8) << x << " "
                                << std::fixed << std::setprecision(8) << y << " "
                                << std::fixed << std::setprecision(8) << z << "\n";
                    } else {
                        content << atomSymbolOrNumber << " "
                                << std::fixed << std::setprecision(8) << x << " "
                                << std::fixed << std::setprecision(8) << y << " "
                                << std::fixed << std::setprecision(8) << z << "\n";
                    }
                } else {
                    logger.warning("Could not parse coordinate line: " + coordLine);
                }
            }

            // 6. 写入额外关键词 (如果存在)
            if (!taskInfo.extraKeywords.empty()) {
                 std::string processedExtraKeyword = taskInfo.extraKeywords;
                 content << "\n" << processedExtraKeyword; // 额外关键词前通常需要一个空行
            }

            // 7. 文件末尾需要至少两个空行
            content << "\n\n\n";

            // 在写入文件之前，应用 CommandProcessor 的占位符替换（按每个输入文件上下文）
            std::string rootName = PathUtils::getBasename(PathUtils::getDirname(outputDir));
            std::string finalText = CommandProcessor::substitutePlaceholdersStatic(content.str(),
                                                                                  taskInfo.blockName,
                                                                                  rootName,
                                                                                  sourceBasename);

            gjfFile << finalText;
            gjfFile.close();
            logger.info("Generated Gaussian input file: " + outputGjfPath);
            success = true; // 标记成功

        } catch (const std::exception& e) {
            logger.error("Error writing to GJF file " + outputGjfPath + ": " + e.what());
            gjfFile.close(); // 确保关闭文件
            std::remove(outputGjfPath.c_str()); // 删除不完整的文件
        }
    }

    return success;
}


// --- Private Helper Methods ---

std::vector<std::string> GaussianInputGenerator::expandKeywordSets(const std::string& keywords) {
    std::vector<std::string> results;
    std::regex pattern(R"(\{([^}]+)\})"); // 匹配 {content}
    std::smatch match;
    std::string baseKeywords = keywords;
    std::vector<std::vector<std::string>> optionsList;

    // 查找所有的 {content} 块
    std::string::const_iterator searchStart(keywords.cbegin());
    while (std::regex_search(searchStart, keywords.cend(), match, pattern)) {
        std::string content = match[1].str();
        std::vector<std::string> options = StringUtils::split(content, ',');
        for (auto& opt : options) {
            opt = StringUtils::strip(opt); // 去除选项两边的空格
        }
        optionsList.push_back(options);

        // 用占位符替换找到的块，以便后续格式化
        size_t pos = baseKeywords.find(match[0].str());
        if (pos != std::string::npos) {
            baseKeywords.replace(pos, match[0].length(), "{}");
        }
         searchStart = match.suffix().first;
    }

    if (optionsList.empty()) {
        // 没有找到扩展集，直接返回原始关键词
        return {keywords};
    }

    // 使用笛卡尔积生成所有组合
    std::vector<std::string> currentCombinations = {""}; // 初始组合

    for (const auto& options : optionsList) {
        std::vector<std::string> nextCombinations;
        for (const auto& current : currentCombinations) {
            for (const auto& option : options) {
                 // 简单拼接，后续用 sscanf 或类似方法格式化 baseKeywords
                 nextCombinations.push_back(current + (!current.empty() ? "|" : "") + option);
            }
        }
        currentCombinations = nextCombinations;
    }

     // 使用生成的组合填充 baseKeywords 中的 {}
     for(const std::string& combination : currentCombinations) {
         std::string tempBase = baseKeywords;
         std::vector<std::string> parts = StringUtils::split(combination, '|');
         size_t placeholderPos = tempBase.find("{}");
         size_t partIndex = 0;
         while (placeholderPos != std::string::npos && partIndex < parts.size()) {
             tempBase.replace(placeholderPos, 2, parts[partIndex]);
             placeholderPos = tempBase.find("{}", placeholderPos + parts[partIndex].length());
             partIndex++;
         }
         // 确保所有占位符都被替换
         if (tempBase.find("{}") == std::string::npos) {
            results.push_back(tempBase);
         } else {
             Logger::getInstance().warning("Mismatch between placeholders and options in keyword expansion for: " + keywords);
         }
     }


    return results;
}


std::vector<std::string> GaussianInputGenerator::getKeywordIdentifiers(const std::string& originalKeywords, const std::vector<std::string>& expandedKeywords) {
     std::vector<std::string> identifiers;
     std::regex pattern(R"(\{([^}]+)\})");
     std::smatch match;
     std::string base = originalKeywords;
     std::vector<std::vector<std::string>> optionsList;

     // 提取所有选项组
     std::string::const_iterator searchStart(originalKeywords.cbegin());
     while (std::regex_search(searchStart, originalKeywords.cend(), match, pattern)) {
         std::string content = match[1].str();
         std::vector<std::string> options = StringUtils::split(content, ',');
         for(auto& opt : options) opt = StringUtils::strip(opt);
         optionsList.push_back(options);
         searchStart = match.suffix().first;
     }

     if (optionsList.empty()) {
         return {}; // 没有 {}，不需要标识符
     }

     // 计算每个展开关键词对应的选项索引组合
     std::vector<size_t> indices(optionsList.size(), 0);
     for (size_t i = 0; i < expandedKeywords.size(); ++i) {
         std::string currentIdentifier;
         // 根据索引组合生成标识符
         for (size_t j = 0; j < optionsList.size(); ++j) {
              if (j > 0) currentIdentifier += "_"; // 用下划线分隔多个选项
              currentIdentifier += optionsList[j][indices[j]];
         }
         identifiers.push_back(currentIdentifier);

         // 更新索引组合以准备下一个标识符
         int k = optionsList.size() - 1;
         while (k >= 0) {
             indices[k]++;
             if (indices[k] < optionsList[k].size()) {
                 break; // 当前索引有效，停止更新
             }
             indices[k] = 0; // 重置当前索引并进位
             k--;
         }
     }

     // 验证生成的标识符数量是否与展开的关键词数量匹配
     if (identifiers.size() != expandedKeywords.size()) {
           Logger::getInstance().warning("Mismatch in identifier generation for keywords: " + originalKeywords);
          // 可以选择返回空，或尝试返回部分结果
          return {};
     }

     return identifiers;
 }
