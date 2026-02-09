#include "orb_config_generator.h"
#include "bane/core/gaussian_file.h"
#include "bane/analysis/tddft_analysis.h"
#include "bane/analysis/orbital_analysis.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iomanip>
#include <ctime>
#include <regex>
#include <set>
#include <cmath>

#ifndef __has_include
#  define __has_include(x) 0
#endif

#if __has_include(<filesystem>)
#  include <filesystem>
namespace fs = std::filesystem;
#elif __has_include(<experimental/filesystem>)
#  include <experimental/filesystem>
namespace fs = std::experimental::filesystem;
#else
#  error "No filesystem support: need <filesystem> or <experimental/filesystem>"
#endif

OrbConfigGenerator::OrbConfigGenerator() 
    : minCoeffThreshold_(0.1),
      defaultColor1_("#0000FF"),
      defaultColor2_("#FF0000") {
}

bool OrbConfigGenerator::scanCubFiles(const std::string& directory) {
    parsedFiles_.clear();
    viewers_.clear();
    excitedStatePairs_.clear();
    
    // 扫描目录中的.cub文件
    try {
        for (const auto& entry : fs::directory_iterator(directory)) {
            if (fs::is_regular_file(entry.path()) && entry.path().extension() == ".cub") {
                std::string fileName = entry.path().filename().string();
                parsedFiles_.push_back(parseFileName(fileName));
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "扫描目录失败: " << e.what() << std::endl;
        return false;
    }
    
    if (parsedFiles_.empty()) {
        std::cerr << "未找到任何.cub文件" << std::endl;
        return false;
    }
    
    std::cout << "找到 " << parsedFiles_.size() << " 个.cub文件" << std::endl;
    sortParsedFiles();
    
    // 识别激发态配对
    identifyExcitedStatePairs();
    
    return true;
}

ParsedFileName OrbConfigGenerator::parseFileName(const std::string& fileName) {
    ParsedFileName result;
    result.fullName = fileName;
    
    // 去掉.cub后缀
    std::string nameWithoutExt = fileName;
    if (nameWithoutExt.size() > 4 && nameWithoutExt.substr(nameWithoutExt.size() - 4) == ".cub") {
        nameWithoutExt = nameWithoutExt.substr(0, nameWithoutExt.size() - 4);
    }
    
    // 用_分割
    std::stringstream ss(nameWithoutExt);
    std::string field;
    while (std::getline(ss, field, '_')) {
        if (!field.empty()) {
            result.fields.push_back(field);
        }
    }
    
    // 获取最后字段的最后3个字符
    if (!result.fields.empty()) {
        std::string lastField = result.fields.back();
        size_t len = lastField.length();
        result.lastThreeChars = lastField.substr(len > 3 ? len - 3 : 0);
    }
    
    return result;
}

void OrbConfigGenerator::determineIsoValueAndTitle(const ParsedFileName& parsed,
                                                   std::string& isoValue,
                                                   std::string& title) {
    const std::string& last3 = parsed.lastThreeChars;
    const auto& fields = parsed.fields;
    
    if (fields.size() < 1) {
        isoValue = "0.025";
        title = "等值面";
        return;
    }
    
    // 获取倒数第二个字段（如果存在）
    std::string fieldN_1 = fields.size() >= 2 ? fields[fields.size() - 2] : "";
    std::string fieldN = fields.back();
    
    // 按照规则匹配
    if (last3 == "esd" || last3 == "den") {
        isoValue = "0.001";
        title = fieldN_1 + "_" + fieldN;
    }
    else if (last3 == "elf" || last3 == "lol") {
        isoValue = "0.010";
        title = fieldN_1 + "_" + fieldN;
    }
    else if (last3 == "rdg") {
        isoValue = "0.500";
        title = fieldN_1 + "_" + fieldN;
    }
    else if (last3 == "ele" || last3 == "ole" || last3 == "ehe") {
        isoValue = "0.001";
        title = fieldN_1 + "_空穴电子分析";
    }
    else if (last3 == "orb") {
        isoValue = "0.025";
        title = fieldN_1;
    }
    else if (fieldN.length() >= 2 && fieldN.substr(0, 2) == "oH") {
        isoValue = "0.025";
        if (fieldN.length() == 2) {
            title = fieldN_1 + "_HOMO";
        } else {
            // oH后面跟数字，如oH1
            title = fieldN_1 + "_HOMO-" + fieldN.substr(2);
        }
    }
    else if (fieldN.length() >= 2 && fieldN.substr(0, 2) == "oL") {
        isoValue = "0.025";
        if (fieldN.length() == 2) {
            title = fieldN_1 + "_LUMO";
        } else {
            // oL后面跟数字，如oL1
            title = fieldN_1 + "_LUMO+" + fieldN.substr(2);
        }
    }
    else if (fieldN.length() >= 2 && fieldN.substr(0, 2) == "f+") {
        isoValue = "0.002";
        if (fieldN.length() == 2) {
            title = fieldN_1 + "_Electrophilic";
        } else {
            title = fieldN_1 + "_OW_Electrophilic";
        }
    }
    else if (fieldN.length() >= 3 && fieldN.substr(0, 3) == "Of+") {
        isoValue = "0.002";
        title = fieldN_1 + "_OW_Electrophilic";
    }
    else if (fieldN.length() >= 2 && fieldN.substr(0, 2) == "f-") {
        isoValue = "0.002";
        if (fieldN.length() == 2) {
            title = fieldN_1 + "_Nucleophilic";
        } else {
            title = fieldN_1 + "_OW_Nucleophilic";
        }
    }
    else if (fieldN.length() >= 3 && fieldN.substr(0, 3) == "Of-") {
        isoValue = "0.002";
        title = fieldN_1 + "_OW_Nucleophilic";
    }
    else if (last3 == "f+D" || fieldN == "DD") {
        isoValue = "0.002";
        title = fieldN_1 + "_Dual_Descriptor";
    }
    else if (fieldN == "ODD") {
        isoValue = "0.002";
        title = fieldN_1 + "_OW_Dual_Descriptor";
    }
    else if (fields.size() == 1) {
        isoValue = "0.025";
        title = fields[0] + "等值面";
    }
    else {
        // 未匹配到规则
        isoValue = "0.025";
        title = fieldN_1 + "等值面";
    }
}

void OrbConfigGenerator::identifyExcitedStatePairs() {
    // 创建一个映射：stateId -> {ole文件, ele文件}
    std::map<std::string, std::pair<std::string, std::string>> pairMap;
    
    for (const auto& parsed : parsedFiles_) {
        std::string stateId, fileType;
        if (isExcitedStateFile(parsed, stateId, fileType)) {
            if (fileType == "ole") {
                pairMap[stateId].first = parsed.fullName;
            } else if (fileType == "ele") {
                pairMap[stateId].second = parsed.fullName;
            }
        }
    }
    
    // 将完整的配对添加到excitedStatePairs_
    for (const auto& [stateId, files] : pairMap) {
        if (!files.first.empty() && !files.second.empty()) {
            ExcitedStatePair pair;
            pair.holeFile = files.first;
            pair.electronFile = files.second;
            pair.stateId = stateId;
            excitedStatePairs_.push_back(pair);
            std::cout << "识别到配对: " << stateId << " -> " 
                     << pair.holeFile << " + " << pair.electronFile << std::endl;
        }
    }
}

bool OrbConfigGenerator::isExcitedStateFile(const ParsedFileName& parsed,
                                            std::string& stateId,
                                            std::string& fileType) {
    const auto& fields = parsed.fields;
    if (fields.size() < 2) return false;
    
    std::string lastField = fields.back();
    
    // 检查是否是ole或ele
    if (lastField == "ole" || lastField == "ele" || lastField == "hole") {
        fileType = (lastField == "ole" || lastField == "hole") ? "ole" : "ele";
        
        // 查找激发态标识（S1, S2, S3等）
        for (size_t i = 0; i < fields.size() - 1; ++i) {
            const std::string& field = fields[i];
            // 匹配S+数字的模式
            if (field.length() >= 2 && field[0] == 'S' && std::isdigit(field[1])) {
                stateId = field;
                return true;
            }
        }
    }
    
    return false;
}

bool OrbConfigGenerator::generateConfig(const std::string& outputFile) {
    // 首先从log文件提取数据
    if (!logFileName_.empty()) {
        // 用户要求：没找到 TDDFT 时直接报错退出
        if (!extractExcitedStatesData()) {
            return false;
        }
        // 轨道能量提取失败不影响生成（仅用于 oH/oL 注释）
        extractOrbitalEnergies();
    }
    
    int idCounter = 0;
    
    // 1. 处理激发态配对
    for (const auto& pair : excitedStatePairs_) {
        ViewerConfig config;
        config.id = idCounter++;
        
        // 从第一个文件确定标题
        ParsedFileName parsed = parseFileName(pair.holeFile);
        std::string isoValue, title;
        determineIsoValueAndTitle(parsed, isoValue, title);
        
        config.title = title;
        config.color1 = defaultColor1_;
        config.color2 = defaultColor2_;
        config.isoValue = isoValue;
        config.showPositive = true;
        config.fileName1 = pair.holeFile;
        config.fileName2 = pair.electronFile;
        config.notes = generateExcitedStateNotes(pair.stateId);
        
        viewers_.push_back(config);
    }
    
    // 2. 处理其他非配对文件
    // 创建已处理文件集合
    std::set<std::string> processedFiles;
    for (const auto& pair : excitedStatePairs_) {
        processedFiles.insert(pair.holeFile);
        processedFiles.insert(pair.electronFile);
    }
    
    for (const auto& parsed : parsedFiles_) {
        // 跳过已经配对的文件
        if (processedFiles.count(parsed.fullName)) {
            continue;
        }
        
        ViewerConfig config;
        config.id = idCounter++;
        
        std::string isoValue, title;
        determineIsoValueAndTitle(parsed, isoValue, title);
        
        config.title = title;
        config.color1 = defaultColor1_;
        config.color2 = defaultColor2_;
        config.isoValue = isoValue;
        config.showPositive = true;
        config.fileName1 = parsed.fullName;
        config.fileName2 = "";
        
        // 生成notes
        /* const std::string& last3 = parsed.lastThreeChars; */
        const auto& fields = parsed.fields;
        std::string fieldN = fields.empty() ? "" : fields.back();
        
        config.notes = generateNotes(fieldN, "", fields);
        
        viewers_.push_back(config);
    }
    
    // 生成JSON
    std::string jsonContent = generateJSON();
    
    // 写入文件
    std::ofstream outFile(outputFile);
    if (!outFile.is_open()) {
        std::cerr << "无法打开输出文件: " << outputFile << std::endl;
        return false;
    }
    
    outFile << jsonContent;
    outFile.close();
    
    std::cout << "配置文件已生成: " << outputFile << std::endl;
    std::cout << "共 " << viewers_.size() << " 个配置项" << std::endl;
    
    return true;
}

std::string OrbConfigGenerator::generateNotes(const std::string& fileType,
                                              const std::string& /* stateId */,
                                              const std::vector<std::string>& fields) {
    // Fukui函数
    if (fileType == "f+" || fileType == "Of+") {
        return "正值亲电";
    }
    if (fileType == "f-" || fileType == "Of-") {
        return "正值亲核";
    }
    if (fileType == "DD" || fileType == "ODD") {
        return "正值亲电";
    }
    
    // 轨道类型
    if (fileType.length() >= 2 && fileType.substr(0, 2) == "oH") {
        return generateOrbitalNotes(fileType, fields);
    }
    if (fileType.length() >= 2 && fileType.substr(0, 2) == "oL") {
        return generateOrbitalNotes(fileType, fields);
    }
    
    return "";
}

std::string OrbConfigGenerator::generateOrbitalNotes(const std::string& orbitalType,
                                                     const std::vector<std::string>& /* fields */) {
    // 确定轨道标识
    std::string orbKey;
    if (orbitalType == "oH") {
        orbKey = "h";
    } else if (orbitalType == "oL") {
        orbKey = "l";
    } else if (orbitalType.length() > 2 && orbitalType.substr(0, 2) == "oH") {
        // oH1, oH2等
        orbKey = "h-" + orbitalType.substr(2);
    } else if (orbitalType.length() > 2 && orbitalType.substr(0, 2) == "oL") {
        // oL1, oL2等
        orbKey = "l+" + orbitalType.substr(2);
    }
    
    // 从提取的数据中查找
    if (orbitalData_.count(orbKey)) {
        const auto& data = orbitalData_[orbKey];
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(4);
        // 将原子单位转换为电子伏特 (1 a.u. = 27.211386245988 eV)
        double energyInEv = data.energy * 27.211386245988;
        oss << data.orbitalNumber << " = " << energyInEv << " eV";
        return oss.str();
    }
    
    return "";
}

std::string OrbConfigGenerator::generateExcitedStateNotes(const std::string& stateId) {
    if (excitedStatesData_.count(stateId)) {
        const auto& data = excitedStatesData_[stateId];
        std::ostringstream oss;
        oss << "λ = " << data.wavelength << " nm\n";
        oss << "f = " << data.fValue << "\n";
        oss << "TransOrbit:\n";
        oss << data.transitions;
        return oss.str();
    }
    return "";
}

bool OrbConfigGenerator::extractExcitedStatesData() {
    // 每次重新提取，先清空缓存
    excitedStatesData_.clear();

    // 查找log文件
    std::string logFile = logFileName_;
    if (logFile.empty()) {
        // 自动查找当前目录下的.log文件
        for (const auto& entry : fs::directory_iterator(".")) {
            if (fs::is_regular_file(entry.path()) && entry.path().extension() == ".log") {
                logFile = entry.path().string();
                break;
            }
        }
    }
    
    if (logFile.empty()) {
        std::cerr << "未找到log文件" << std::endl;
        return false;
    }
    
    std::cout << "从log文件提取激发态数据: " << logFile << std::endl;
    
    try {
        bane::GaussianFile gaussianFile(logFile);
        if (!gaussianFile.isValid()) {
            std::cerr << "无效的Gaussian文件" << std::endl;
            return false;
        }

        // 预检查：没有 TDDFT 关键段落就直接报错退出（避免进入深解析）
        const auto& tddftHits = gaussianFile.getLineIndicesContaining(
            "Excitation energies and oscillator strengths:"
        );
        if (tddftHits.empty()) {
            std::cerr << "未在log中找到TDDFT段落（Excitation energies and oscillator strengths:），退出。" << std::endl;
            return false;
        }
        
        bane::TDDFTAnalysis tddftAnalysis(gaussianFile);
        tddftAnalysis.parseExcitedStates();

        // 只取最后一个 TDDFT block（通常代表最终结果）
        const auto& blocks = tddftAnalysis.getTDDFTBlocksRef();
        if (blocks.empty()) {
            std::cerr << "TDDFT解析后未获得任何block，退出。" << std::endl;
            return false;
        }
        const auto& excitedStates = blocks.back().states;
        
        for (const auto& state : excitedStates) {
            if (state.state_number > 10) break; // 只处理前10个
            
            std::string stateId = "S" + std::to_string(state.state_number);
            ExcitedStateData data;
            
            // 波长
            std::ostringstream wl;
            wl << std::fixed << std::setprecision(2) << state.wavelength_nm;
            data.wavelength = wl.str();
            
            // 振子强度
            std::ostringstream fval;
            fval << std::fixed << std::setprecision(4) << state.oscillator_strength;
            data.fValue = fval.str();
            
            // 轨道跃迁
            std::ostringstream trans;
            bool first = true;
            for (const auto& transition : state.transitions) {
                // 只包含系数绝对值大于阈值的跃迁
                if (std::abs(transition.coefficient) > minCoeffThreshold_) {
                    if (!first) {
                        trans << "\n";
                    }
                    // banelib 支持反向跃迁（<-）
                    if (!transition.is_reverse_transition) {
                        trans << transition.from_orbital << "->" << transition.to_orbital;
                    } else {
                        trans << transition.from_orbital << "<-" << transition.to_orbital;
                    }
                    trans << "=" << std::fixed << std::setprecision(5)
                          << transition.coefficient;
                    first = false;
                }
            }
            data.transitions = trans.str();
            
            excitedStatesData_[stateId] = data;
        }
        
        std::cout << "成功提取 " << excitedStatesData_.size() << " 个激发态数据" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "提取激发态数据失败: " << e.what() << std::endl;
        return false;
    }
}

bool OrbConfigGenerator::extractOrbitalEnergies() {
    std::string logFile = logFileName_;
    if (logFile.empty()) {
        for (const auto& entry : fs::directory_iterator(".")) {
            if (fs::is_regular_file(entry.path()) && entry.path().extension() == ".log") {
                logFile = entry.path().string();
                break;
            }
        }
    }
    
    if (logFile.empty()) {
        return false;
    }
    
    std::cout << "从log文件提取轨道能量: " << logFile << std::endl;
    
    try {
        bane::GaussianFile gaussianFile(logFile);
        if (!gaussianFile.isValid()) {
            return false;
        }
        
        bane::OrbitalAnalysis orbitalAnalysis(gaussianFile);
        
        // 提取各种轨道能量
        std::vector<std::string> orbitalPatterns = {"h-1", "h", "l", "l+1"};
        
        for (const auto& pattern : orbitalPatterns) {
            auto orbitals = orbitalAnalysis.getOrbitalEnergies(pattern);
            if (!orbitals.empty()) {
                OrbitalData data;
                data.orbitalNumber = orbitals[0].index;
                data.energy = orbitals[0].energy;
                orbitalData_[pattern] = data;
            }
        }
        
        std::cout << "成功提取 " << orbitalData_.size() << " 个轨道能量" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "提取轨道能量失败: " << e.what() << std::endl;
        return false;
    }
}

std::string OrbConfigGenerator::generateJSON() {
    std::ostringstream json;
    
    // 生成时间戳
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::microseconds>(
        now.time_since_epoch()) % 1000000;
    
    std::tm* tm_now = std::gmtime(&time_t_now);
    char timestamp[64];
    std::strftime(timestamp, sizeof(timestamp), "%Y-%m-%dT%H:%M:%S", tm_now);
    
    json << "{\n";
    json << "  \"version\": \"1.0\",\n";
    json << "  \"timestamp\": \"" << timestamp << "." 
         << std::setfill('0') << std::setw(6) << ms.count() << "\",\n";
    json << "  \"viewers\": [\n";
    
    for (size_t i = 0; i < viewers_.size(); ++i) {
        const auto& viewer = viewers_[i];
        
        if (i > 0) {
            json << ",\n";
        }
        
        json << "    {\n";
        json << "      \"id\": " << viewer.id << ",\n";
        json << "      \"title\": \"" << escapeJSON(viewer.title) << "\",\n";
        json << "      \"color1\": \"" << viewer.color1 << "\",\n";
        json << "      \"color2\": \"" << viewer.color2 << "\",\n";
        json << "      \"isoValue\": \"" << viewer.isoValue << "\",\n";
        json << "      \"showPositive\": " << (viewer.showPositive ? "true" : "false") << ",\n";
        json << "      \"fileName1\": \"" << escapeJSON(viewer.fileName1) << "\",\n";
        json << "      \"fileName2\": \"" << escapeJSON(viewer.fileName2) << "\",\n";
        json << "      \"notes\": {\n";
        json << "        \"notes\": \"" << escapeJSON(viewer.notes) << "\"\n";
        json << "      }\n";
        json << "    }";
    }
    
    json << "\n  ]\n";
    json << "}\n";
    
    return json.str();
}

std::string OrbConfigGenerator::escapeJSON(const std::string& str) {
    std::string result;
    result.reserve(str.size());
    
    for (char c : str) {
        switch (c) {
            case '"':  result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default:   result += c; break;
        }
    }
    
    return result;
}

void OrbConfigGenerator::sortParsedFiles() {
    std::stable_sort(parsedFiles_.begin(), parsedFiles_.end(),
        [this](const ParsedFileName& lhs, const ParsedFileName& rhs) {
            auto lhsRank = getTailRank(lhs);
            auto rhsRank = getTailRank(rhs);
            
            if (lhsRank && rhsRank) {
                if (*lhsRank != *rhsRank) {
                    return *lhsRank < *rhsRank;
                }
            } else if (lhsRank) {
                return true;
            } else if (rhsRank) {
                return false;
            }
            
            return lhs.fullName < rhs.fullName;
        });
}

std::optional<int> OrbConfigGenerator::getTailRank(const ParsedFileName& parsed) const {
    if (parsed.fields.empty()) {
        return std::nullopt;
    }
    
    const std::string& tail = parsed.fields.back();
    
    if (tail.rfind("oH", 0) == 0) {
        if (tail.size() == 2) {
            return 0;
        }
        const std::string suffix = tail.substr(2);
        if (!suffix.empty()) {
            try {
                int offset = std::stoi(suffix);
                return -offset;
            } catch (...) {
                return std::nullopt;
            }
        }
        return std::nullopt;
    }
    
    if (tail.rfind("oL", 0) == 0) {
        if (tail.size() == 2) {
            return 1;
        }
        const std::string suffix = tail.substr(2);
        if (!suffix.empty()) {
            try {
                int offset = std::stoi(suffix);
                return 1 + offset;
            } catch (...) {
                return std::nullopt;
            }
        }
        return std::nullopt;
    }
    
    return std::nullopt;
}
