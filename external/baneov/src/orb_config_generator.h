#ifndef ORB_CONFIG_GENERATOR_H
#define ORB_CONFIG_GENERATOR_H

#include <string>
#include <vector>
#include <map>
#include <optional>
#include <memory>

// JSON配置项结构
struct ViewerConfig {
    int id;
    std::string title;
    std::string color1;
    std::string color2;
    std::string isoValue;
    bool showPositive;
    std::string fileName1;
    std::string fileName2;
    std::string notes;
};

// 文件名解析结果
struct ParsedFileName {
    std::string fullName;           // 完整文件名
    std::vector<std::string> fields; // 用_分割后的字段
    std::string lastThreeChars;     // 最后三个字符
    std::string fileType;           // 文件类型标识
};

// 激发态配对信息
struct ExcitedStatePair {
    std::string holeFile;    // ole文件名
    std::string electronFile; // ele文件名
    std::string stateId;     // 激发态标识（如S1, S2）
};

// Orb Viewer配置生成器
class OrbConfigGenerator {
public:
    OrbConfigGenerator();
    ~OrbConfigGenerator() = default;

    // 主功能函数
    bool scanCubFiles(const std::string& directory = ".");
    bool generateConfig(const std::string& outputFile = "orb-viewer-config.json");
    
    // 设置参数
    void setLogFile(const std::string& logFile) { logFileName_ = logFile; }
    void setMinCoeffThreshold(double threshold) { minCoeffThreshold_ = threshold; }
    void setColor1(const std::string& color) { defaultColor1_ = color; }
    void setColor2(const std::string& color) { defaultColor2_ = color; }

private:
    // 文件解析
    ParsedFileName parseFileName(const std::string& fileName);
    void determineIsoValueAndTitle(const ParsedFileName& parsed, 
                                   std::string& isoValue, 
                                   std::string& title);
    
    // 配对处理
    void identifyExcitedStatePairs();
    bool isExcitedStateFile(const ParsedFileName& parsed, 
                           std::string& stateId, 
                           std::string& fileType);
    
    // Notes生成
    std::string generateNotes(const std::string& fileType, 
                            const std::string& stateId,
                            const std::vector<std::string>& fields);
    std::string generateOrbitalNotes(const std::string& orbitalType, 
                                    const std::vector<std::string>& fields);
    std::string generateExcitedStateNotes(const std::string& stateId);
    std::string generateFukuiNotes(const std::string& fileType);
    
    // 数据提取（使用banelib）
    bool extractExcitedStatesData();
    bool extractOrbitalEnergies();
    
    // JSON生成
    std::string generateJSON();
    std::string escapeJSON(const std::string& str);
    void sortParsedFiles();
    std::optional<int> getTailRank(const ParsedFileName& parsed) const;
    
    // 成员变量
    std::vector<ParsedFileName> parsedFiles_;
    std::vector<ExcitedStatePair> excitedStatePairs_;
    std::vector<ViewerConfig> viewers_;
    
    std::string logFileName_;
    double minCoeffThreshold_;
    std::string defaultColor1_;
    std::string defaultColor2_;
    
    // 从log文件提取的数据 
    struct ExcitedStateData {
        std::string wavelength;
        std::string fValue;
        std::string transitions;
    };
    std::map<std::string, ExcitedStateData> excitedStatesData_; // key: S1, S2, S3等
    
    struct OrbitalData {
        int orbitalNumber;
        double energy;
    };
    std::map<std::string, OrbitalData> orbitalData_; // key: h, l, h-1, l+1等
};

#endif // ORB_CONFIG_GENERATOR_H
