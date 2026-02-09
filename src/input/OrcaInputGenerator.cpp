#include "input/OrcaInputGenerator.h"
#include "input/BaseInputGenerator.h"
#include "utils/PathUtils.h"
#include "utils/StringUtils.h"
#include "utils/ConfigUtils.h"
#include "utils/EnvUtils.h"
#include "Logger.h"
#include "core/CommandProcessor.h"
#include <fstream>
#include <sstream>
#include <regex>
#include <iomanip>

bool OrcaInputGenerator::createInput(
    const TaskInfo& taskInfo,
    const GeometryData& geomData,
    const std::string& outputDir,
    const std::string& sourceBasename,
    bool useGuess,
    const std::string& guessTaskName
) {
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

// 读取 ORCA 默认资源配置（只读一次，避免每个关键词重复 I/O）
std::map<std::string, std::string> orcaConfig = getOrcaConfig();

int defaultNprocs = 32;
int defaultMaxcore = 3000;
if (!orcaConfig.empty()) {
    if (orcaConfig.find("CONF_CORES") != orcaConfig.end()) {
        try { defaultNprocs = std::stoi(orcaConfig.at("CONF_CORES")); } catch (const std::exception&) {}
    }
    if (orcaConfig.find("CONF_MEMORY") != orcaConfig.end()) {
        try {
            int confMemory = std::stoi(orcaConfig.at("CONF_MEMORY"));
            if (defaultNprocs > 0) {
                defaultMaxcore = confMemory / defaultNprocs; // MB
            }
        } catch (const std::exception&) {}
    }
}


    bool success = false; // 跟踪是否至少成功生成了一个文件

    // 为每个展开的关键词生成一个 .inp 文件
    for (size_t i = 0; i < expandedKeywords.size(); ++i) {
        const std::string& currentKeyword = expandedKeywords[i];
        std::string keywordIdentifier = identifiers.empty() ? "" : (identifiers[i] + "_");

        // 构建输出文件名
        std::string outputBasename = keywordIdentifier + taskInfo.blockName + "_" + sourceBasename;
        std::string outputInpPath = PathUtils::joinPath(outputDir, outputBasename + ".inp");

        std::ofstream inpFile(outputInpPath);
        if (!inpFile.is_open()) {
            logger.error("Failed to open ORCA input file for writing: " + outputInpPath);
            continue; // 继续尝试下一个关键词
        }

        try {
            std::stringstream content;

            // 1. 写入关键词行 (以!开头)
            std::string processedKeyword = StringUtils::replace(currentKeyword, "[taskname]", taskInfo.blockName);
            content << "! " << processedKeyword << "\n";

            // 2. 检查并确保ORCA资源设定（默认值来自配置，只读取一次）
            int nprocs = defaultNprocs;  // 默认核数
            int maxcore = defaultMaxcore;  // 默认内存(MB)

            // 如果指定了%control，设置资源
            if (taskInfo.hasControl) {
                if (taskInfo.totcore > 0) {
                    nprocs = taskInfo.totcore;
                }
                if (taskInfo.totmem > 0) {
                    if (taskInfo.totcore > 0) {
                        maxcore = taskInfo.totmem / taskInfo.totcore;
                    } else {
                        maxcore = taskInfo.totmem;
                    }
                }
            }

            std::string processedExtraKeyword = ensureOrcaResources(taskInfo.extraKeywords, nprocs, maxcore);
            if (!processedExtraKeyword.empty()) {
                processedExtraKeyword = StringUtils::replace(processedExtraKeyword, "[taskname]", taskInfo.blockName);
                content << processedExtraKeyword << "\n";
            }

            // 3. 写入几何坐标部分
            int charge, spinMultiplicity;
            taskInfo.applyModValuesAndLog(
                geomData.charge,
                geomData.spinMultiplicity,
                charge,
                spinMultiplicity
            );

            // 写入几何坐标格式: * xyz [charge] [spin]
            content << "* xyz " << charge << " " << spinMultiplicity << "\n";

            // 写入几何坐标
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
                        content << "  " << atomSymbolOrNumber << " "
                                << std::fixed << std::setprecision(8) << x << " "
                                << std::fixed << std::setprecision(8) << y << " "
                                << std::fixed << std::setprecision(8) << z << "\n";
                    } else {
                        content << "  " << atomSymbolOrNumber << " "
                                << std::fixed << std::setprecision(8) << x << " "
                                << std::fixed << std::setprecision(8) << y << " "
                                << std::fixed << std::setprecision(8) << z << "\n";
                    }
                } else {
                    logger.warning("Could not parse coordinate line: " + coordLine);
                }
            }

            // 4. 结束几何坐标部分
            content << "*\n\n";

            // 在写入文件之前，应用 CommandProcessor 的占位符替换（按每个输入文件上下文）
            std::string rootName = PathUtils::getBasename(PathUtils::getDirname(outputDir));
            std::string finalText = CommandProcessor::substitutePlaceholdersStatic(content.str(),
                                                                                  taskInfo.blockName,
                                                                                  rootName,
                                                                                  sourceBasename);

            inpFile << finalText;
            inpFile.close();
            logger.info("Generated ORCA input file: " + outputInpPath);
            success = true; // 标记成功

        } catch (const std::exception& e) {
            logger.error("Error writing to ORCA input file " + outputInpPath + ": " + e.what());
            inpFile.close(); // 确保关闭文件
            std::remove(outputInpPath.c_str()); // 删除不完整的文件
        }
    }

    // 生成.other_task文件（只需要生成一次）
    if (success) {
        
int nprocs = defaultNprocs;
int maxcore = defaultMaxcore;

// 如果指定了%control，设置资源（与 .inp 一致）
if (taskInfo.hasControl) {
    if (taskInfo.totcore > 0) {
        nprocs = taskInfo.totcore;
    }
    if (taskInfo.totmem > 0) {
        if (taskInfo.totcore > 0) {
            maxcore = taskInfo.totmem / taskInfo.totcore;
        } else {
            maxcore = taskInfo.totmem;
        }
    }
}

createOtherTaskFile(outputDir, nprocs, maxcore);
    }

    return success;
}


// --- Private Helper Methods ---

std::vector<std::string> OrcaInputGenerator::expandKeywordSets(const std::string& keywords) {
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


std::vector<std::string> OrcaInputGenerator::getKeywordIdentifiers(const std::string& originalKeywords, const std::vector<std::string>& expandedKeywords) {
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

std::string OrcaInputGenerator::ensureOrcaResources(const std::string& extraKeywords, int& nprocs, int& maxcore) {
    auto& logger = Logger::getInstance();
    std::string result = extraKeywords;
    
    // 检查是否已经存在%maxcore设定
    std::regex maxcorePattern(R"(%maxcore\s+(\d+))", std::regex_constants::icase);
    std::smatch maxcoreMatch;
    bool hasMaxcore = std::regex_search(extraKeywords, maxcoreMatch, maxcorePattern);
    
    // 检查是否已经存在%pal nprocs设定
    std::regex palPattern(R"(%pal\s+nprocs\s+(\d+)\s+end)", std::regex_constants::icase);
    std::smatch palMatch;
    bool hasPal = std::regex_search(extraKeywords, palMatch, palPattern);
    
    // 如果找到了现有的设定，提取数值
    if (hasMaxcore) {
        try {
            maxcore = std::stoi(maxcoreMatch[1].str());
            logger.debug("Found existing %maxcore setting: " + std::to_string(maxcore));
        } catch (const std::exception& e) {
            logger.warning("Failed to parse %maxcore value: " + std::string(e.what()));
        }
    }
    
    if (hasPal) {
        try {
            nprocs = std::stoi(palMatch[1].str());
            logger.debug("Found existing %pal nprocs setting: " + std::to_string(nprocs));
        } catch (const std::exception& e) {
            logger.warning("Failed to parse %pal nprocs value: " + std::string(e.what()));
        }
    }
    
    // 如果缺少资源设定，在开头添加默认值
    if (!hasMaxcore || !hasPal) {
        std::stringstream resourceBlock;
        
        if (!hasMaxcore) {
            resourceBlock << "%maxcore " << maxcore << "\n";
            logger.info("Adding default %maxcore " + std::to_string(maxcore) + " to ORCA input");
        }
        
        if (!hasPal) {
            resourceBlock << "%pal nprocs " << nprocs << " end\n";
            logger.info("Adding default %pal nprocs " + std::to_string(nprocs) + " end to ORCA input");
        }
        
        // 将资源设定添加到开头
        result = resourceBlock.str() + result;
    }
    
    return result;
}

void OrcaInputGenerator::createOtherTaskFile(const std::string& outputDir, int nprocs, int maxcore) {
    auto& logger = Logger::getInstance();
    
    try {
        std::string recordFile = PathUtils::joinPath(outputDir, ".other_task");
        std::ofstream file(recordFile);
        if (file.is_open()) {
            file << "PROGRAM=orca\n";
            file << "NPROC=" << nprocs << "\n";
            file << "MAXCORE=" << maxcore << "\n";
            file.close();
            logger.debug("Generated .other_task file: " + recordFile);
        } else {
            logger.warning("Failed to create .other_task file: " + recordFile);
        }
    } catch (const std::exception& e) {
        logger.warning("Error creating .other_task file: " + std::string(e.what()));
    }
}

std::map<std::string, std::string> OrcaInputGenerator::getOrcaConfig() {
    // 缓存：orca.conf/banetask.conf 通常在一次运行内不会变化，避免每个任务反复读文件
    static bool loaded = false;
    static std::map<std::string, std::string> cached;

    if (loaded) {
        return cached;
    }

    auto& logger = Logger::getInstance();
    std::map<std::string, std::string> config;

    // 获取环境配置文件路径
    // 与其它模块保持一致：优先读取 banetask.conf（再由 ConfigUtils 内部处理 环境变量 > 配置文件 > 默认值）
    std::map<std::string, std::string> globalConfig = ConfigUtils::readConfigFile("banetask.conf");
    std::string envConfPath = ConfigUtils::getConfigValue("BANETASK_ENVCONF_PATH", globalConfig);

    // 如果路径包含波浪号，需要展开
    if (!envConfPath.empty() && envConfPath[0] == '~') {
        std::string homeDir = EnvUtils::getHomeDir();
        if (!homeDir.empty()) {
            envConfPath = PathUtils::joinPath(homeDir, envConfPath.substr(1));
        }
    }

    // 构建 orca.conf 文件路径
    std::string confPath = PathUtils::joinPath(envConfPath, "orca.conf");

    if (PathUtils::fileExists(confPath)) {
        logger.debug("读取 ORCA 配置文件: " + confPath);

        std::ifstream file(confPath);
        if (file.is_open()) {
            std::string line;
            while (std::getline(file, line)) {
                line = StringUtils::trim(line);
                if (line.empty() || line[0] == '#') {
                    continue;
                }

                size_t pos = line.find('=');
                if (pos != std::string::npos) {
                    std::string key = StringUtils::trim(line.substr(0, pos));
                    std::string value = StringUtils::trim(line.substr(pos + 1));
                    config[key] = value;
                }
            }
        } else {
            logger.warning("无法打开 ORCA 配置文件: " + confPath);
        }
    } else {
        logger.debug("未找到 ORCA 配置文件: " + confPath);
    }

    cached = config;
    loaded = true;
    return cached;
}
 