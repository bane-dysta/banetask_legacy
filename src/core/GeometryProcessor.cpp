#include "core/GeometryProcessor.h"
#include "core/TaskInfo.h"
#include "utils/StringUtils.h"
#include "utils/PathUtils.h"
#include "utils/ElementData.h"
#include "utils/TaskUtils.h"
#include "Logger.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <regex>
#include <iomanip>  // for std::setprecision
#include <cstdlib>  // for system call
#include <map>

namespace {
// Write parsed key/value pairs into normalize.yaml and ensure extra.yaml includes it.
void appendNormalizeDefines(const std::string& filePath,
                            const std::map<std::string, std::string>& kvPairs) {
    if (kvPairs.empty()) {
        return;
    }

    auto& logger = Logger::getInstance();
    std::string baseDir = PathUtils::getDirname(filePath);
    std::string definePath = PathUtils::joinPath(baseDir, "extra.yaml");
    std::string normalizePath = PathUtils::joinPath(baseDir, "normalize.yaml");
    std::string legacyNormalizePath = PathUtils::joinPath(baseDir, "normalize.yaml");

    // 写 normalize.yaml（新名字）
    std::ostringstream oss;
    oss << "define:\n";
    for (const auto& [key, value] : kvPairs) {
        oss << "  " << key << ": " << value << "\n";
    }
    const std::string content = oss.str();

    if (!PathUtils::writeStringToFile(normalizePath, content)) {
        logger.warning("Cannot write normalize.yaml at " + normalizePath);
        return;
    }

    // 兼容：同时写旧的 normalize.yaml，避免旧流程/脚本依赖该文件名
    PathUtils::writeStringToFile(legacyNormalizePath, content);

    // 更新 extra.yaml 的 INCLUDE：优先使用 normalize.yaml
    std::string defineContent;
    PathUtils::readFileToString(definePath, defineContent);

    const std::string newInclude = "#INCLUDE normalize.yaml";
    const std::string oldInclude = "#INCLUDE normalize.yaml";

    if (defineContent.find(newInclude) != std::string::npos) {
        return; // 已包含新名字
    }

    if (defineContent.find(oldInclude) != std::string::npos) {
        defineContent = StringUtils::replace(defineContent, oldInclude, newInclude);
        PathUtils::writeStringToFile(definePath, defineContent);
        return;
    }

    // 都没有则追加
    std::ofstream defineFile(definePath, std::ios::app);
    if (!defineFile.is_open()) {
        logger.warning("Cannot open or create extra.yaml at " + definePath);
        return;
    }
    defineFile << "\n" << newInclude << "\n";
}

}  // namespace

GeometryData GeometryProcessor::extractGeometryData(const std::string& filePath) {
    GeometryData data;
    auto& logger = Logger::getInstance();

    // 1) 先尝试读取文件尾部（通常最后一个几何块在尾部附近）
    std::vector<std::string> lines;
    constexpr size_t kTailLines = 20000; // 足够覆盖多数优化/频率/收敛输出（仍比整文件小很多）
    bool tailOk = PathUtils::readLastLines(filePath, kTailLines, lines);

    auto tryParse = [&](const std::vector<std::string>& buf) -> bool {
        if (buf.empty()) return false;

        // 查找最后的几何结构块
        size_t lastGeomStartLine = std::string::npos;
        for (int i = static_cast<int>(buf.size()) - 1; i >= 0; --i) {
            if (buf[static_cast<size_t>(i)].find("Standard orientation:") != std::string::npos ||
                buf[static_cast<size_t>(i)].find("Input orientation:") != std::string::npos) {
                lastGeomStartLine = static_cast<size_t>(i);
                break;
            }
        }

        if (lastGeomStartLine == std::string::npos) {
            return false;
        }

        if (!parseGeometryBlock(buf, lastGeomStartLine, data.coordinates)) {
            return false;
        }

        auto [charge, multiplicity] = findChargeMultiplicity(buf);
        data.charge = charge;
        data.spinMultiplicity = multiplicity;
        data.valid = true;
        return true;
    };

    if (tailOk && tryParse(lines)) {
        return data;
    }

    // 2) fallback：尾部没找到时再读取全文件（保持旧行为）
    std::ifstream file(filePath);
    if (!file.is_open()) {
        logger.error("Cannot open file: " + filePath);
        return data; // invalid
    }

    lines.clear();
    std::string line;
    while (std::getline(file, line)) {
        lines.push_back(line);
    }
    file.close();

    if (lines.empty()) {
        logger.error("File is empty: " + filePath);
        return data; // invalid
    }

    if (!tryParse(lines)) {
        logger.error("Geometry block not found or failed to parse in: " + filePath);
        data.valid = false;
    }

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
            logger.error("Cannot open file: " + filePath);
            return data; // return invalid data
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
            
            // add debug output
            logger.debug("Starting to parse GJF/COM file: " + filePath);
            
            for (size_t i = 0; i < lines.size(); ++i) {
                // skip lines starting with Lp
                if (StringUtils::startsWith(lines[i], "Lp")) {
                    continue;
                }
                
                // if charge and spin multiplicity line found, start reading coordinates
                if (startReading) {
                    std::string line = StringUtils::strip(lines[i]);
                    if (line.empty()) {
                        break; // stop reading coordinates when empty line encountered
                    }
                    
                    // process coordinate lines in Gaussian .com/.gjf files
                    // first try to match 5-part format: element freeze_flag x y z
                    std::regex coordPattern5(R"(^\s*([A-Za-z]+)\s+(-?\d+)\s+(-?\d+\.?\d*)\s+(-?\d+\.?\d*)\s+(-?\d+\.?\d*))");
                    std::smatch coordMatch5;
                    
                    // then try to match 4-part format: element x y z
                    std::regex coordPattern4(R"(^\s*([A-Za-z]+)\s+(-?\d+\.?\d*)\s+(-?\d+\.?\d*)\s+(-?\d+\.?\d*))");
                    std::smatch coordMatch4;
                    
                    if (std::regex_search(line, coordMatch5, coordPattern5) && coordMatch5.size() >= 6) {
                        // 5-part format: element freeze_flag x y z (skip freeze flag)
                        std::string element = coordMatch5[1].str();
                        // skip coordMatch5[2] (freeze flag)
                        std::string x = coordMatch5[3].str();
                        std::string y = coordMatch5[4].str();
                        std::string z = coordMatch5[5].str();
                        
                        std::ostringstream coordLine;
                        coordLine << element << " " << x << " " << y << " " << z;
                        data.coordinates.push_back(coordLine.str());
                        
                        logger.debug("Parsed coordinate (5-part): " + coordLine.str());
                    } else if (std::regex_search(line, coordMatch4, coordPattern4) && coordMatch4.size() >= 5) {
                        // 4-part format: element x y z
                        std::string element = coordMatch4[1].str();
                        std::string x = coordMatch4[2].str();
                        std::string y = coordMatch4[3].str();
                        std::string z = coordMatch4[4].str();
                        
                        std::ostringstream coordLine;
                        coordLine << element << " " << x << " " << y << " " << z;
                        data.coordinates.push_back(coordLine.str());
                        
                        logger.debug("Parsed coordinate (4-part): " + coordLine.str());
                    }
                }
                // try to identify charge and spin multiplicity line
                else if (std::regex_match(lines[i], match, chargeSpinPattern)) {
                    try {
                        std::string line = StringUtils::strip(lines[i]);
                        std::vector<std::string> parts = StringUtils::split(line, ' ');
                        
                        // filter out empty strings
                        std::vector<std::string> nonEmptyParts;
                        for (const auto& part : parts) {
                            if (!part.empty()) {
                                nonEmptyParts.push_back(part);
                            }
                        }
                        
                        if (nonEmptyParts.size() >= 2) {
                            int charge = std::stoi(nonEmptyParts[0]);
                            int spin = std::stoi(nonEmptyParts[1]);
                            
                            // spin multiplicity must be greater than 0
                            if (spin > 0) {
                                data.charge = charge;
                                data.spinMultiplicity = spin;
                                startReading = true;
                                logger.debug("Found charge and spin multiplicity: " + std::to_string(charge) + " " + std::to_string(spin));
                                // only output warning when spin multiplicity is not 1
                                if (spin != 1) {
                                    logger.warning("Non-singlet spin value (" + std::to_string(spin) + ") read from GJF file: " + filePath);
                                }
                            } else {
                                logger.warning("Invalid spin multiplicity " + std::to_string(spin) + " in " + filePath);
                            }
                        }
                    } catch (const std::exception& e) {
                        logger.warning("Failed to parse charge/spin line '" + lines[i] + "' in " + filePath + ": " + e.what());
                    }
                }
            }
            
            if (!startReading || data.coordinates.empty()) {
                logger.warning("Unable to extract charge/spin or coordinates from file: " + filePath);
                return data; // return invalid data
            }
            
            logger.debug("Successfully extracted " + std::to_string(data.coordinates.size()) + " atomic coordinates from " + filePath);
            data.valid = true;
            return data;
        }
        
        // process xyz files
        if (ext == ".xyz" && lines.size() >= 2) {
            // xyz file format:
            // first line: number of atoms
            // second line: comment, charge and spin multiplicity (optional)
            // subsequent lines: element x y z
            try {
                size_t numAtoms = std::stoi(lines[0]);
                if (numAtoms + 2 > lines.size()) {
                    logger.error("Invalid number of atoms in XYZ file: " + filePath);
                    return data;
                }
                
                // try to parse charge and spin multiplicity from second line
                std::string secondLine = StringUtils::strip(lines[1]);
                std::vector<std::string> parts = StringUtils::split(secondLine, ' ');
                
                // filter out empty string elements
                std::vector<std::string> nonEmptyParts;
                for (const auto& part : parts) {
                    if (!part.empty()) {
                        nonEmptyParts.push_back(part);
                    }
                }
                
                // first two tokens as charge/spin if valid integers
                if (nonEmptyParts.size() >= 2) {
                    try {
                        int charge = std::stoi(nonEmptyParts[0]);
                        int spin = std::stoi(nonEmptyParts[1]);
                        data.charge = charge;
                        data.spinMultiplicity = spin;
                        if (spin != 1) {
                            logger.warning("Non-singlet spin value (" + std::to_string(spin) + ") read from XYZ file: " + filePath);
                        }
                    } catch (const std::exception& e) {
                        data.charge = 0;
                        data.spinMultiplicity = 1;
                        logger.warning("Failed to parse charge&spin line, using default values (0, 1): " + std::string(e.what()));
                    }
                } else {
                    // not enough tokens, use defaults
                    data.charge = 0;
                    data.spinMultiplicity = 1;
                    logger.warning("charge&spin line is not valid format, using default values (0, 1)");
                }

                // parse remaining tokens as key=value pairs
                std::map<std::string, std::string> extraDefines;
                if (nonEmptyParts.size() > 2) {
                    for (size_t i = 2; i < nonEmptyParts.size(); ++i) {
                        const std::string& token = nonEmptyParts[i];
                        size_t eqPos = token.find('=');
                        if (eqPos != std::string::npos && eqPos > 0 && eqPos + 1 < token.size()) {
                            std::string key = StringUtils::strip(token.substr(0, eqPos));
                            std::string value = StringUtils::strip(token.substr(eqPos + 1));
                            if (!key.empty()) {
                                extraDefines[key] = value;
                            }
                        }
                    }
                }

                // display parsed key-value pairs in cyan
                if (!extraDefines.empty()) {
                    std::ostringstream oss;
                    oss << "GeometryProcessor.extractFromFile: Parsed XYZ extra defines: ";
                    bool first = true;
                    for (const auto& [k, v] : extraDefines) {
                        if (!first) {
                            oss << ", ";
                        }
                        oss << k << "=" << v;
                        first = false;
                    }
                    logger.display(oss.str(), Logger::ConsoleColor::CYAN);
                }
                
                data.coordinates.clear();
                
                // read coordinates starting from third line
                for (size_t i = 2; i < 2 + numAtoms && i < lines.size(); ++i) {
                    std::string line = StringUtils::strip(lines[i]);
                    if (!line.empty()) {
                        data.coordinates.push_back(line);
                    }
                }
                
                data.valid = !data.coordinates.empty();
                if (data.valid) {
                    appendNormalizeDefines(filePath, extraDefines);
                }
                return data;
            } catch (const std::exception& e) {
                logger.error("Error parsing XYZ file: " + std::string(e.what()) + " in file: " + filePath);
                return data;
            }
        }
    }
    
    logger.error("Unsupported file format: " + ext + " for file: " + filePath);
    return data; // return invalid data
}

GeometryData GeometryProcessor::extractFromLog(const std::string& logFilePath) {
    // directly call extractGeometryData, which already implements geometry data extraction from log files
    return extractGeometryData(logFilePath);
}

bool GeometryProcessor::parseGeometryBlock(const std::vector<std::string>& lines,
                                         size_t startLine,
                                         std::vector<std::string>& coordinates) {
    coordinates.clear();
    // skip header (usually 5 lines)
    size_t currentLine = startLine + 5;
    if (currentLine >= lines.size()) {
        return false; // insufficient lines
    }

    static const std::regex separatorPattern(R"(^\s*----*\s*$)"); // match separator line "----"
    auto& elementData = ElementData::getInstance();

    for (; currentLine < lines.size(); ++currentLine) {
        const std::string& line = lines[currentLine];
        if (std::regex_match(line, separatorPattern)) {
            break; // geometry block ends when separator line encountered
        }

        // parse atomic coordinate line, format like: 1 6 0 0.000000 0.000000 0.000000
        std::istringstream iss(line);
        int centerNumber, atomicNumber, atomicType;
        double x, y, z;
        if (iss >> centerNumber >> atomicNumber >> atomicType >> x >> y >> z) {
            // use ElementData to convert atomic number to element symbol
            auto symbolOpt = elementData.numberToSymbol(atomicNumber);
            if (symbolOpt) {
                std::ostringstream coordLine;
                coordLine << symbolOpt.value() << " "
                          << std::fixed << std::setprecision(8) << x << " "
                          << std::fixed << std::setprecision(8) << y << " "
                          << std::fixed << std::setprecision(8) << z;
                coordinates.push_back(coordLine.str());
            } else {
                auto& logger = Logger::getInstance();
                logger.warning("Unknown atomic number: " + std::to_string(atomicNumber));
                // if element symbol cannot be parsed, still use atomic number
                std::ostringstream coordLine;
                coordLine << atomicNumber << " " 
                          << std::fixed << std::setprecision(8) << x << " " 
                          << std::fixed << std::setprecision(8) << y << " " 
                          << std::fixed << std::setprecision(8) << z;
                coordinates.push_back(coordLine.str());
            }
        } else {
            // if parsing fails, might be format issue or block end, ignore for now
            // logger.warning("Failed to parse geometry line: " + line);
        }
    }

    return !coordinates.empty();
}


bool GeometryProcessor::processOrcaLogWithOfakeg(const std::string& orcaLogPath, const std::string& outputDir) {
    auto& logger = Logger::getInstance();
    
    // build ofakeg command
    std::string ofakegCommand = "ofakeg " + orcaLogPath;
    
    logger.skip("Executing ofakeg command: " + ofakegCommand);
    
    // execute ofakeg command
    int result = std::system(ofakegCommand.c_str());
    
    if (result != 0) {
        logger.error("ofakeg command execution failed, return code: " + std::to_string(result));
        return false;
    }
    
    // check if _fake.log file was generated
    std::string fakeLogPath = orcaLogPath;
    size_t lastDot = fakeLogPath.find_last_of('.');
    if (lastDot != std::string::npos) {
        fakeLogPath = fakeLogPath.substr(0, lastDot) + "_fake.log";
    } else {
        fakeLogPath += "_fake.log";
    }
    
    if (!PathUtils::fileExists(fakeLogPath)) {
        logger.error("ofakeg did not generate expected _fake.log file: " + fakeLogPath);
        return false;
    }
    
    logger.skip("Successfully generated _fake.log file: " + fakeLogPath);
    return true;
}

std::pair<int, int> GeometryProcessor::findChargeMultiplicity(const std::vector<std::string>& lines) {
    // regex pattern to match "Charge = X Multiplicity = Y"
    static const std::regex chargeMultPattern(R"(Charge\s*=\s*(-?\d+)\s+Multiplicity\s*=\s*(\d+))");
    std::smatch match;

    for (const auto& line : lines) {
        if (std::regex_search(line, match, chargeMultPattern)) {
            try {
                int charge = std::stoi(match[1].str());
                int multiplicity = std::stoi(match[2].str());
                return {charge, multiplicity};
            } catch (const std::exception& e) {
                auto& logger = Logger::getInstance();
                logger.error("Error parsing charge/multiplicity: " + std::string(e.what()) + " in line: " + line);
                // if parsing fails, return default values
                return {0, 1};
            }
        }
    }

    // if not found, return default values (charge 0, spin 1)
    auto& logger = Logger::getInstance();
    logger.warning("Charge&spin information not found in log, maybe a restart calculation. Return default values (0, 1).");
    return {0, 1};
}

GeometryData GeometryProcessor::getGeometryData(const TaskInfo& task, 
                                               const std::string& taskDir, 
                                               const std::string& originalFileName, 
                                               const std::string& inputFile) {
    auto& logger = Logger::getInstance();
    GeometryData geomData;
    
    if (task.source == "origin" || task.source.empty()) {
        // get geometry structure from original input file
        geomData = GeometryProcessor::extractFromFile(inputFile);
    } else if (task.source.find("xyz=") == 0) {
        // get geometry structure from specified xyz file
        std::string xyzFileName = task.source.substr(4); // remove "xyz=" prefix
        std::string xyzFilePath = PathUtils::joinPath(taskDir, xyzFileName + ".xyz");
        
        logger.info("Getting geometry structure from specified xyz file: " + xyzFilePath);
        
        if (!PathUtils::fileExists(xyzFilePath)) {
            logger.warning("Specified xyz file does not exist: " + xyzFilePath);
            return geomData; // return empty geometry data
        }
        
        geomData = GeometryProcessor::extractFromFile(xyzFilePath);
    } else if (task.source == "restart") {
        // restart from previous results
        std::string taskOutputDir = PathUtils::joinPath(taskDir, task.blockName);
        std::string logFile = PathUtils::joinPath(taskOutputDir, task.blockName + "_" + originalFileName + ".log");
        if (PathUtils::fileExists(logFile)) {
            geomData = GeometryProcessor::extractFromLog(logFile);
            
            // move old result files to fail directory
            std::string failDir = PathUtils::joinPath(taskOutputDir, "fail");
            int counter = 1;
            
            // if fail directory already exists, find new failX directory
            while (PathUtils::directoryExists(failDir)) {
                failDir = PathUtils::joinPath(taskOutputDir, "fail" + std::to_string(counter));
                counter++;
            }
            
            PathUtils::createDirectory(failDir, true);
            
            // move old files to fail directory
            std::vector<std::string> exts = {"gjf", "chk", "log", "inp", "xyz"};
            for (const auto& ext : exts) {
                std::string filePath = PathUtils::joinPath(taskOutputDir, 
                    task.blockName + "_" + originalFileName + "." + ext);
                
                if (PathUtils::fileExists(filePath)) {
                    std::string destPath = PathUtils::joinPath(failDir, 
                        PathUtils::getBasename(filePath));
                    
                    PathUtils::moveFile(filePath, destPath);
                }
            }
        }
    } else {
        // get geometry structure from dependent task
        // For multiple dependencies (e.g., "opt,N+1,N-1"), use the first dependency for geometry
        std::string sourceTaskName;
        if (!task.dependencies.empty()) {
            // Use first dependency task for geometry data
            sourceTaskName = task.dependencies[0];
        } else {
            // Fallback to task.source if dependencies list is empty (should not happen normally)
            sourceTaskName = task.source;
        }
        std::string sourceDir = PathUtils::joinPath(taskDir, sourceTaskName);
        std::string prevTaskLog = PathUtils::joinPath(sourceDir, 
            sourceTaskName + "_" + originalFileName + ".log");
        
        if (!PathUtils::fileExists(prevTaskLog)) {
            logger.info("Cannot find dependent task log file: " + prevTaskLog);
            return geomData; // return empty geometry data
        }
        
        // check if source task is orca task
        // determine by checking if .inp file exists in source task directory
        std::string orcaInputFile = PathUtils::joinPath(sourceDir, 
            sourceTaskName + "_" + originalFileName + ".inp");
        
        if (PathUtils::fileExists(orcaInputFile)) {
            // this is an orca task, requires special handling
            logger.info("Detected source task as ORCA task, applying special handling");
            
             // check if orca task completed normally
             if (!TaskUtils::isOrcaTaskCompleted(prevTaskLog)) {
                 logger.info("ORCA task did not complete:" + prevTaskLog);
                 return geomData; // return empty geometry data
             }
            
            // use ofakeg to process orca output file
            if (!processOrcaLogWithOfakeg(prevTaskLog, sourceDir)) {
                logger.error("ofakeg failed to process ORCA log file: " + prevTaskLog);
                return geomData; // return empty geometry data
            }
            
            // extract geometry structure from generated _fake.log file
            std::string fakeLogPath = prevTaskLog;
            size_t lastDot = fakeLogPath.find_last_of('.');
            if (lastDot != std::string::npos) {
                fakeLogPath = fakeLogPath.substr(0, lastDot) + "_fake.log";
            } else {
                fakeLogPath += "_fake.log";
            }
            
            logger.info("Extracting geometry structure from _fake.log file: " + fakeLogPath);
            geomData = GeometryProcessor::extractFromLog(fakeLogPath);
        } else {
            // non-orca task, use regular processing
            geomData = GeometryProcessor::extractFromLog(prevTaskLog);
        }
    }
    
    return geomData;
} 