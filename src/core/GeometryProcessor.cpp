#include "core/GeometryProcessor.h"
#include "core/TaskInfo.h"
#include "utils/StringUtils.h"
#include "utils/PathUtils.h"
#include "utils/ElementData.h"
#include "Logger.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <regex>
#include <iostream> // 临时用于调试
#include <iomanip>  // 添加iomanip头文件

GeometryData GeometryProcessor::extractGeometryData(const std::string& filePath) {
    GeometryData data;
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file " << filePath << std::endl;
        return data; // 返回无效数据
    }

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(file, line)) {
        lines.push_back(line);
    }
    file.close();

    if (lines.empty()) {
        std::cerr << "Error: File is empty " << filePath << std::endl;
        return data; // 返回无效数据
    }

    // 查找最后的几何结构块
    size_t lastGeomStartLine = std::string::npos;
    for (int i = lines.size() - 1; i >= 0; --i) {
        if (lines[i].find("Standard orientation:") != std::string::npos ||
            lines[i].find("Input orientation:") != std::string::npos) {
            lastGeomStartLine = static_cast<size_t>(i);
            break;
        }
    }

    if (lastGeomStartLine == std::string::npos) {
        std::cerr << "Error: Geometry block not found in " << filePath << std::endl;
        return data; // 返回无效数据
    }

    // 解析几何结构
    if (!parseGeometryBlock(lines, lastGeomStartLine, data.coordinates)) {
        std::cerr << "Error: Failed to parse geometry block in " << filePath << std::endl;
        return data; // 返回无效数据
    }

    // 解析电荷和自旋多重度
    auto [charge, multiplicity] = findChargeMultiplicity(lines);
    data.charge = charge;
    data.spinMultiplicity = multiplicity;

    data.valid = true; // 标记数据有效
    return data;
}

GeometryData GeometryProcessor::extractFromFile(const std::string& filePath) {
    auto& logger = Logger::getInstance();
    std::string ext = PathUtils::getExtension(filePath);
    GeometryData data;
    
    if (ext == ".log") {
        // 对于日志文件，使用extractFromLog
        return extractFromLog(filePath);
    } else if (ext == ".gjf" || ext == ".com" || ext == ".xyz") {
        // 对于输入文件，尝试解析 charge/multiplicity 和坐标
        std::ifstream file(filePath);
        if (!file.is_open()) {
            std::cerr << "Error: Cannot open file " << filePath << std::endl;
            return data; // 返回无效数据
        }

        std::vector<std::string> lines;
        std::string line;
        while (std::getline(file, line)) {
            lines.push_back(line);
        }
        file.close();

        // 处理 gjf/com 文件
        if (ext == ".gjf" || ext == ".com") {
            // 按照Python版本的实现，读取gjf/com文件
            bool startReading = false;
            data.coordinates.clear();
            
            // 正则表达式匹配 "任何数字(可能有负号) + 空格 + 任何数字"
            std::regex chargeSpinPattern(R"(^\s*-?\d+\s+\d+\s*$)");
            std::smatch match;
            
            // 添加调试输出
            logger.debug("开始解析 GJF/COM 文件: " + filePath);
            
            for (size_t i = 0; i < lines.size(); ++i) {
                // 跳过以Lp开头的行
                if (StringUtils::startsWith(lines[i], "Lp")) {
                    continue;
                }
                
                // 如果已经找到电荷和自旋多重度行，开始读取坐标
                if (startReading) {
                    std::string line = StringUtils::strip(lines[i]);
                    if (line.empty()) {
                        break; // 遇到空行，停止读取坐标
                    }
                    
                    // 处理高斯 .com/.gjf 文件中的坐标行
                    // 首先尝试匹配5部分格式：元素 冻结标记 x y z
                    std::regex coordPattern5(R"(^\s*([A-Za-z]+)\s+(-?\d+)\s+(-?\d+\.?\d*)\s+(-?\d+\.?\d*)\s+(-?\d+\.?\d*))");
                    std::smatch coordMatch5;
                    
                    // 然后尝试匹配4部分格式：元素 x y z
                    std::regex coordPattern4(R"(^\s*([A-Za-z]+)\s+(-?\d+\.?\d*)\s+(-?\d+\.?\d*)\s+(-?\d+\.?\d*))");
                    std::smatch coordMatch4;
                    
                    if (std::regex_search(line, coordMatch5, coordPattern5) && coordMatch5.size() >= 6) {
                        // 5部分格式：元素 冻结标记 x y z（跳过冻结标记）
                        std::string element = coordMatch5[1].str();
                        // 跳过 coordMatch5[2]（冻结标记）
                        std::string x = coordMatch5[3].str();
                        std::string y = coordMatch5[4].str();
                        std::string z = coordMatch5[5].str();
                        
                        std::ostringstream coordLine;
                        coordLine << element << " " << x << " " << y << " " << z;
                        data.coordinates.push_back(coordLine.str());
                        
                        logger.debug("解析到坐标（5部分）: " + coordLine.str());
                    } else if (std::regex_search(line, coordMatch4, coordPattern4) && coordMatch4.size() >= 5) {
                        // 4部分格式：元素 x y z
                        std::string element = coordMatch4[1].str();
                        std::string x = coordMatch4[2].str();
                        std::string y = coordMatch4[3].str();
                        std::string z = coordMatch4[4].str();
                        
                        std::ostringstream coordLine;
                        coordLine << element << " " << x << " " << y << " " << z;
                        data.coordinates.push_back(coordLine.str());
                        
                        logger.debug("解析到坐标（4部分）: " + coordLine.str());
                    }
                }
                // 尝试识别电荷和自旋多重度行
                else if (std::regex_match(lines[i], match, chargeSpinPattern)) {
                    try {
                        std::string line = StringUtils::strip(lines[i]);
                        std::vector<std::string> parts = StringUtils::split(line, ' ');
                        
                        // 过滤掉空字符串
                        std::vector<std::string> nonEmptyParts;
                        for (const auto& part : parts) {
                            if (!part.empty()) {
                                nonEmptyParts.push_back(part);
                            }
                        }
                        
                        if (nonEmptyParts.size() >= 2) {
                            int charge = std::stoi(nonEmptyParts[0]);
                            int spin = std::stoi(nonEmptyParts[1]);
                            
                            // 自旋多重度必须大于0
                            if (spin > 0) {
                                data.charge = charge;
                                data.spinMultiplicity = spin;
                                startReading = true;
                                logger.debug("找到电荷和自旋多重度: " + std::to_string(charge) + " " + std::to_string(spin));
                                // 只在自旋多重度不为1时输出警告
                                if (spin != 1) {
                                    std::cerr << "警告: 从GJF文件读取到非单重态自旋值 (" << spin << ") 在文件 " << filePath << std::endl;
                                }
                            } else {
                                std::cerr << "Warning: Invalid spin multiplicity " << spin 
                                          << " in " << filePath << std::endl;
                            }
                        }
                    } catch (const std::exception& e) {
                        std::cerr << "Warning: Failed to parse charge/spin line '" 
                                 << lines[i] << "' in " << filePath << ": " << e.what() << std::endl;
                    }
                }
            }
            
            if (!startReading || data.coordinates.empty()) {
                logger.warning("无法从文件中提取电荷/自旋或坐标: " + filePath);
                return data; // 返回无效数据
            }
            
            logger.debug("成功从 " + filePath + " 提取了 " + std::to_string(data.coordinates.size()) + " 个原子坐标");
            data.valid = true;
            return data;
        }
        
        // 处理 xyz 文件
        if (ext == ".xyz" && lines.size() >= 2) {
            // xyz 文件格式：
            // 第一行：原子数量
            // 第二行：注释、电荷和自旋多重度（可选）
            // 后续行：元素 x y z
            try {
                size_t numAtoms = std::stoi(lines[0]);
                if (numAtoms + 2 > lines.size()) {
                    std::cerr << "Error: Invalid number of atoms in XYZ file " << filePath << std::endl;
                    return data;
                }
                
                // 尝试从第二行解析电荷和自旋多重度
                std::string secondLine = StringUtils::strip(lines[1]);
                std::vector<std::string> parts = StringUtils::split(secondLine, ' ');
                
                // 过滤掉空字符串元素
                std::vector<std::string> nonEmptyParts;
                for (const auto& part : parts) {
                    if (!part.empty()) {
                        nonEmptyParts.push_back(part);
                    }
                }
                
                // 如果第二行有恰好两个整数，解析为电荷和自旋多重度
                if (nonEmptyParts.size() == 2) {
                    try {
                        int charge = std::stoi(nonEmptyParts[0]);
                        int spin = std::stoi(nonEmptyParts[1]);
                        data.charge = charge;
                        data.spinMultiplicity = spin;
                        // 只在自旋多重度不为1时输出警告
                        if (spin != 1) {
                            std::cerr << "警告: 从XYZ文件读取到非单重态自旋值 (" << spin << ") 在文件 " << filePath << std::endl;
                        }
                    } catch (const std::exception& e) {
                        // 如果解析失败，使用默认值
                        data.charge = 0;
                        data.spinMultiplicity = 1;
                        std::cerr << "警告: XYZ文件第二行解析失败，使用默认值 (0, 1): " << e.what() << std::endl;
                    }
                } else {
                    // 如果第二行不是两个整数，使用默认值
                    data.charge = 0;
                    data.spinMultiplicity = 1;
                    std::cerr << "警告: XYZ文件第二行不是有效的电荷/自旋格式，使用默认值 (0, 1)" << std::endl;
                }
                
                data.coordinates.clear();
                
                // 从第三行开始读取坐标
                for (size_t i = 2; i < 2 + numAtoms && i < lines.size(); ++i) {
                    std::string line = StringUtils::strip(lines[i]);
                    if (!line.empty()) {
                        data.coordinates.push_back(line);
                    }
                }
                
                data.valid = !data.coordinates.empty();
                return data;
            } catch (const std::exception& e) {
                std::cerr << "Error parsing XYZ file: " << e.what() << " in file: " << filePath << std::endl;
                return data;
            }
        }
    }
    
    std::cerr << "Error: Unsupported file format: " << ext << " for file: " << filePath << std::endl;
    return data; // 返回无效数据
}

GeometryData GeometryProcessor::extractFromLog(const std::string& logFilePath) {
    // 直接调用extractGeometryData，它已经实现了从log文件提取几何数据的功能
    return extractGeometryData(logFilePath);
}

bool GeometryProcessor::parseGeometryBlock(const std::vector<std::string>& lines,
                                         size_t startLine,
                                         std::vector<std::string>& coordinates) {
    coordinates.clear();
    // 跳过表头（通常是5行）
    size_t currentLine = startLine + 5;
    if (currentLine >= lines.size()) {
        return false; // 行数不足
    }

    static const std::regex separatorPattern(R"(^\s*----*\s*$)"); // 匹配分隔线 "----"
    auto& elementData = ElementData::getInstance();

    for (; currentLine < lines.size(); ++currentLine) {
        const std::string& line = lines[currentLine];
        if (std::regex_match(line, separatorPattern)) {
            break; // 遇到分隔线，几何块结束
        }

        // 解析原子坐标行，格式类似： 1 6 0 0.000000 0.000000 0.000000
        std::istringstream iss(line);
        int centerNumber, atomicNumber, atomicType;
        double x, y, z;
        if (iss >> centerNumber >> atomicNumber >> atomicType >> x >> y >> z) {
            // 使用ElementData将原子序数转换为元素符号
            auto symbolOpt = elementData.numberToSymbol(atomicNumber);
            if (symbolOpt) {
                std::ostringstream coordLine;
                coordLine << symbolOpt.value() << " "
                          << std::fixed << std::setprecision(8) << x << " "
                          << std::fixed << std::setprecision(8) << y << " "
                          << std::fixed << std::setprecision(8) << z;
                coordinates.push_back(coordLine.str());
            } else {
                std::cerr << "警告: 未知原子序数 " << atomicNumber << std::endl;
                // 如果无法解析元素符号，仍然使用原子序数
                std::ostringstream coordLine;
                coordLine << atomicNumber << " " 
                          << std::fixed << std::setprecision(8) << x << " " 
                          << std::fixed << std::setprecision(8) << y << " " 
                          << std::fixed << std::setprecision(8) << z;
                coordinates.push_back(coordLine.str());
            }
        } else {
            // 如果解析失败，可能是格式问题或块结束，暂时忽略
            // std::cerr << "Warning: Failed to parse geometry line: " << line << std::endl;
        }
    }

    return !coordinates.empty();
}

std::pair<int, int> GeometryProcessor::findChargeMultiplicity(const std::vector<std::string>& lines) {
    // 正则表达式匹配 "Charge = X Multiplicity = Y"
    static const std::regex chargeMultPattern(R"(Charge\s*=\s*(-?\d+)\s+Multiplicity\s*=\s*(\d+))");
    std::smatch match;

    for (const auto& line : lines) {
        if (std::regex_search(line, match, chargeMultPattern)) {
            try {
                int charge = std::stoi(match[1].str());
                int multiplicity = std::stoi(match[2].str());
                return {charge, multiplicity};
            } catch (const std::exception& e) {
                std::cerr << "Error parsing charge/multiplicity: " << e.what() << " in line: " << line << std::endl;
                // 如果解析出错，返回默认值
                return {0, 1};
            }
        }
    }

    // 如果没找到，返回默认值（电荷0，自旋1）
    std::cerr << "警告: 未找到电荷和自旋多重度信息，使用默认值 (0, 1)。这可能导致计算结果不正确！" << std::endl;
    return {0, 1};
}

GeometryData GeometryProcessor::getGeometryData(const TaskInfo& task, 
                                               const std::string& taskDir, 
                                               const std::string& originalFileName, 
                                               const std::string& inputFile) {
    auto& logger = Logger::getInstance();
    GeometryData geomData;
    
    if (task.source == "origin" || task.source.empty()) {
        // 从原始输入文件获取几何结构
        geomData = GeometryProcessor::extractFromFile(inputFile);
    } else if (task.source.find("xyz=") == 0) {
        // 从指定的xyz文件获取几何结构
        std::string xyzFileName = task.source.substr(4); // 去除"xyz="前缀
        std::string xyzFilePath = PathUtils::joinPath(taskDir, xyzFileName + ".xyz");
        
        logger.info("从指定的xyz文件获取几何结构: " + xyzFilePath);
        
        if (!PathUtils::fileExists(xyzFilePath)) {
            logger.warning("指定的xyz文件不存在: " + xyzFilePath);
            return geomData; // 返回空的几何数据
        }
        
        geomData = GeometryProcessor::extractFromFile(xyzFilePath);
    } else if (task.source == "restart") {
        // 从上一次的结果中重启
        std::string taskOutputDir = PathUtils::joinPath(taskDir, task.blockName);
        std::string logFile = PathUtils::joinPath(taskOutputDir, task.blockName + "_" + originalFileName + ".log");
        if (PathUtils::fileExists(logFile)) {
            geomData = GeometryProcessor::extractFromLog(logFile);
            
            // 移动旧的结果文件到fail目录
            std::string failDir = PathUtils::joinPath(taskOutputDir, "fail");
            int counter = 1;
            
            // 如果fail目录已存在，查找新的failX目录
            while (PathUtils::directoryExists(failDir)) {
                failDir = PathUtils::joinPath(taskOutputDir, "fail" + std::to_string(counter));
                counter++;
            }
            
            PathUtils::createDirectory(failDir, true);
            
            // 移动旧文件到fail目录
            std::vector<std::string> exts = {"gjf", "chk", "log", "inp", "xyz"};
            for (const auto& ext : exts) {
                std::string filePath = PathUtils::joinPath(taskOutputDir, 
                    task.blockName + "_" + originalFileName + "." + ext);
                
                if (PathUtils::fileExists(filePath)) {
                    std::string destPath = PathUtils::joinPath(failDir, 
                        PathUtils::getBasename(filePath) + "." + ext);
                    
                    PathUtils::moveFile(filePath, destPath);
                }
            }
        }
    } else {
        // 从依赖任务获取几何结构
        std::string sourceTaskName = task.source;
        std::string sourceDir = PathUtils::joinPath(taskDir, sourceTaskName);
        std::string prevTaskLog = PathUtils::joinPath(sourceDir, 
            sourceTaskName + "_" + originalFileName + ".log");
        
        if (!PathUtils::fileExists(prevTaskLog)) {
            logger.info("找不到依赖任务的日志文件: " + prevTaskLog);
            return geomData; // 返回空的几何数据
        }
        
        geomData = GeometryProcessor::extractFromLog(prevTaskLog);
    }
    
    return geomData;
} 