#pragma once

#include <bane/core/gaussian_file.h>
#include <bane/analysis/energy_analysis.h>
#include <vector>
#include <map>
#include <optional>

namespace bane {

// IRC点信息结构体
struct IRCPoint {
    int pathNumber;           // path号
    int pointNumber;          // point号
    double energy;            // 能量(SCF或TDDFT)
    double coordChange;       // 反应坐标变化
    double netCoordChange;    // 累积反应坐标变化
    
    IRCPoint(int path, int point) : 
        pathNumber(path), 
        pointNumber(point),
        energy(0.0),
        coordChange(0.0),
        netCoordChange(0.0) {}
};

class IRCAnalysis {
public:
    explicit IRCAnalysis(const GaussianFile& file);
    
    // 获取所有path的数据
    std::map<int, std::vector<IRCPoint>> getAllPathData() const;
    
    // 获取指定path的数据
    std::optional<std::vector<IRCPoint>> getPathData(int pathNumber) const;
    
    // 获取总path数
    size_t getPathCount() const;
    
    // 获取指定path的点数
    size_t getPointCount(int pathNumber) const;
    
    // 显式解析接口
    void parseAllPaths();  // 解析所有path
    void parsePath(int pathNumber);  // 解析指定path

private:
    const GaussianFile& file_;
    EnergyAnalysis energyAnalysis_;
    std::map<int, std::vector<IRCPoint>> pathData_;
    
    // 标记已解析的path
    std::map<int, bool> pathParsed_;
    
    // 内部解析函数
    void parsePoint0();  // 解析初始点
    void parsePathPoints(int pathNumber);  // 解析指定path的所有点
    
    // 辅助函数
    bool isPathStart(const std::string& line) const;
    bool isPointInfo(const std::string& line) const;
    double extractEnergy(size_t lineNumber) const;
};

} // namespace bane 