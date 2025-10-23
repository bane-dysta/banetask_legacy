# BANE_LIB API 文档

## 概述

BANE_LIB 是一个用于分析 Gaussian 计算化学软件输出文件的 C++ 库。它提供了一套完整的 API，供其他项目调用以提取和分析 Gaussian 输出文件中的各种数据。

## 项目结构

```
bane/
├── include/bane/           # 公共头文件
│   ├── analysis/           # 分析模块API
│   │   ├── energy_analysis.h
│   │   ├── frequency_analysis.h
│   │   ├── geometry_analysis.h
│   │   ├── orbital_analysis.h
│   │   ├── irc_analysis.h
│   │   ├── tddft_analysis.h
│   │   └── misc_analysis.h
│   ├── core/               # 核心功能API
│   │   ├── gaussian_file.h
│   │   ├── geometry.h
│   │   └── element_data.h
│   └── io/                 # 输入输出API
│       └── logger.h
├── src/                    # 实现文件
└── examples/               # 使用示例
```

## 核心API模块

### 1. 核心模块 (Core Module)

#### 1.1 GaussianFile 类
**头文件**: `#include "bane/core/gaussian_file.h"`

**功能**: 提供 Gaussian 输出文件的基础读取和验证功能。

**主要API**:
```cpp
class GaussianFile {
public:
    // 构造函数
    GaussianFile();
    explicit GaussianFile(const std::string& filename);
    
    // 文件检查
    bool isValid() const;                    // 检查文件是否有效
    bool isGaussianOutput() const;          // 检查是否为Gaussian输出文件
    
    // 内容访问
    std::vector<std::string> getContent() const;  // 获取文件内容
    void setContent(const std::string& content);   // 设置文件内容
    std::string getLine(size_t lineNumber) const; // 获取指定行
    size_t getLineCount() const;                  // 获取总行数
    std::string getFilename() const;              // 获取文件名
};
```

#### 1.2 Geometry 类
**头文件**: `#include "bane/core/geometry.h"`

**功能**: 表示分子几何结构，提供几何计算功能。

**主要API**:
```cpp
class Geometry {
public:
    // 构造函数
    Geometry();
    explicit Geometry(const std::vector<Atom>& atoms);
    
    // 几何信息
    const std::vector<Atom>& getAtoms() const;  // 获取原子列表
    size_t getAtomCount() const;                // 获取原子数量
    
    // 几何计算
    static double calculateBondLength(const Point3D& p1, const Point3D& p2);
    static double calculateBondAngle(const Point3D& p1, const Point3D& p2, const Point3D& p3);
    static double calculateDihedral(const Point3D& p1, const Point3D& p2, 
                                  const Point3D& p3, const Point3D& p4);
    
    // 向量操作
    static double dotProduct(const Point3D& v1, const Point3D& v2);
    static Point3D crossProduct(const Point3D& v1, const Point3D& v2);
    static double vectorLength(const Point3D& v);
    static Point3D subtract(const Point3D& p1, const Point3D& p2);
};
```

#### 1.3 ElementData 类
**头文件**: `#include "bane/core/element_data.h"`

**功能**: 提供元素数据查询功能，包括元素符号、原子序数、原子质量等信息。

**主要API**:
```cpp
class ElementData {
public:
    // 获取单例实例
    static ElementData& getInstance();
    
    // 元素符号转原子序数
    std::optional<int> symbolToNumber(const std::string& symbol) const;
    
    // 原子序数转元素符号
    std::optional<std::string> numberToSymbol(int number) const;
    
    // 获取元素信息
    struct ElementInfo {
        std::string symbol;
        int atomicNumber;
        double atomicMass;
        std::string name;
    };
    
    std::optional<ElementInfo> getElementInfo(const std::string& symbol) const;
    std::optional<ElementInfo> getElementInfo(int number) const;
};
```

### 2. 分析模块 (Analysis Module)

#### 2.1 几何结构分析 (GeometryAnalysis)
**头文件**: `#include "bane/analysis/geometry_analysis.h"`

**功能**: 提取和分析分子几何结构信息。

**主要API**:
```cpp
class GeometryAnalysis {
public:
    enum class GeometryType { STANDARD, INPUT };
    
    explicit GeometryAnalysis(const GaussianFile& file);
    
    // 几何结构获取
    std::optional<Geometry> getLastGeometry() const;
    std::vector<Geometry> getAllGeometries(GeometryType type = GeometryType::STANDARD) const;
    std::vector<Geometry> getConvergedGeometries() const;
    std::vector<ConvergedFrameInfo> getConvergedFramesWithInfo() const;
    
    // 收敛信息提取
    GradientInfo extractGradientSeries() const;
    CartesianForcesInfo extractCartesianForces() const;
    EigenInfo extractEigenInfo() const;
    std::optional<ChargeMultiplicityInfo> extractChargeMultiplicity() const;
    
    // 文件输出
    std::string saveAsXYZ(const Geometry& geom, const std::string& filename = "", 
                         const std::optional<ChargeMultiplicityInfo>& charge_mult = std::nullopt,
                         const std::optional<GradientInfo>& gradInfo = std::nullopt,
                         const std::vector<double>& energies = {},
                         size_t frameIndex = 0) const;
    std::string saveMultipleAsXYZ(const std::vector<Geometry>& geoms, const std::string& filename = "",
                                 const std::optional<GradientInfo>& gradInfo = std::nullopt,
                                 const std::vector<double>& energies = {}) const;
    std::string saveConvergedFramesAsXYZ(const std::vector<ConvergedFrameInfo>& frames, const std::string& filename = "") const;
    std::string saveGradientSeries(const GradientInfo& gradInfo, const std::string& filename = "") const;
    std::string saveEigenInfo(const EigenInfo& eigenInfo, const std::string& filename = "") const;
    std::string saveIRCPathAsXYZ(const std::string& filename = "", bool reverse_path1 = true) const;
};
```

#### 2.2 能量分析 (EnergyAnalysis)
**头文件**: `#include "bane/analysis/energy_analysis.h"`

**功能**: 提取和分析各种能量信息。

**主要API**:
```cpp
class EnergyAnalysis {
public:
    explicit EnergyAnalysis(const GaussianFile& file);
    
    // 解析控制
    void parseAllEnergies();      // 解析所有类型能量
    void parseSCFEnergies();      // 只解析SCF能量
    void parseTDDFTEnergies();    // 只解析TDDFT能量
    void parseThermalCorrection(); // 只解析热校正
    void parseONIOMEnergies();    // 只解析ONIOM能量
    
    // 基本能量获取
    std::vector<double> getEnergyList() const;          // 获取所有SCF能量
    std::vector<double> getTDDFTEnergyList() const;     // 获取所有TDDFT能量
    std::optional<double> getThermalCorrection() const; // 获取热校正
    std::optional<double> getEnergy() const;            // 获取最后一个SCF能量
    std::optional<double> getTDDFTEnergy() const;       // 获取最后一个TDDFT能量
    
    // ONIOM能量获取
    std::optional<double> getONIOMMLMEnergy() const;        // 获取最后一个MLM能量
    std::optional<double> getONIOMMHMEnergy() const;        // 获取最后一个MHM能量
    std::optional<double> getONIOMMLREnergy() const;        // 获取最后一个MLR能量
    std::optional<double> getONIOMExtrapolatedEnergy() const; // 获取最后一个外推能量
    
    std::vector<double> getONIOMMLMEnergyList() const;      // 获取所有MLM能量
    std::vector<double> getONIOMMHMEnergyList() const;      // 获取所有MHM能量
    std::vector<double> getONIOMMLREnergyList() const;      // 获取所有MLR能量
    std::vector<double> getONIOMExtrapolatedEnergyList() const; // 获取所有外推能量
};
```

#### 2.3 轨道分析 (OrbitalAnalysis)
**头文件**: `#include "bane/analysis/orbital_analysis.h"`

**功能**: 提取和分析分子轨道信息。

**主要API**:
```cpp
class OrbitalAnalysis {
public:
    explicit OrbitalAnalysis(const GaussianFile& file);
    
    // 前线轨道
    std::optional<double> getHOMO() const;                    // 获取HOMO能量
    std::optional<double> getLUMO() const;                    // 获取LUMO能量
    std::optional<double> getGap() const;                     // 获取HOMO-LUMO能隙
    std::optional<int> getHOMOIndex() const;                 // 获取HOMO索引
    std::optional<FrontierOrbitals> getFrontierOrbitals() const; // 获取前线轨道信息
    
    // 轨道能量查询
    std::vector<OrbitalEnergy> getOrbitalEnergies(const std::string& pattern) const;
    // 支持的格式:
    // - 单个轨道: "1", "2", "h", "l", "h-1", "l+2"
    // - 轨道范围: "1-3", "h-2-h", "l-l+2"
};
```

#### 2.4 频率分析 (FrequencyAnalysis)
**头文件**: `#include "bane/analysis/frequency_analysis.h"`

**功能**: 提取和分析振动频率信息。

**主要API**:
```cpp
class FrequencyAnalysis {
public:
    explicit FrequencyAnalysis(const GaussianFile& file);
    
    // 频率获取
    std::vector<double> getFrequencies() const;                    // 获取所有频率
    std::vector<double> getImaginaryFrequencies() const;            // 获取所有虚频
    std::vector<VibrationalMode> getVibrationalModes() const;      // 获取所有振动模式
    std::vector<VibrationalMode> getImaginaryModes() const;         // 获取所有虚频模式
    std::optional<VibrationalMode> getVibrationalMode(int mode_number) const; // 获取指定模式
};
```

#### 2.5 IRC分析 (IRCAnalysis)
**头文件**: `#include "bane/analysis/irc_analysis.h"`

**功能**: 提取和分析IRC（内禀反应坐标）路径信息。

**主要API**:
```cpp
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
};
```

#### 2.6 杂项分析 (MiscAnalysis)
**头文件**: `#include "bane/analysis/misc_analysis.h"`

**功能**: 提取各种杂项信息，如基组、泛函、对称性等。

**主要API**:
```cpp
class MiscAnalysis {
public:
    explicit MiscAnalysis(const GaussianFile& file);
    
    // 提取基组信息
    std::string getBasisSet() const;
    
    // 提取泛函信息
    std::string getFunctional() const;
    
    // 提取基态电子态的不可约表示
    std::optional<std::string> getElectronicState() const;
    
    // 提取点群对称性
    std::string getPointGroup() const;
    
    // 提取关键词行
    std::string getKeywords() const;
    
    // 提取内坐标对应表
    std::map<std::string, std::vector<int>> getInternalCoordinates() const;
};
```

#### 2.7 TDDFT分析 (TDDFTAnalysis)
**头文件**: `#include "bane/analysis/tddft_analysis.h"`

**功能**: 提取和分析TDDFT激发态信息。

**主要API**:
```cpp
class TDDFTAnalysis {
public:
    explicit TDDFTAnalysis(const GaussianFile& file);
    
    // 解析所有激发态信息
    void parseExcitedStates();
    
    // 获取所有激发态信息
    std::vector<ExcitedState> getExcitedStates() const;
    
    // 获取指定编号的激发态信息
    std::optional<ExcitedState> getExcitedState(int state_number) const;
    
    // 获取所有单重态激发态
    std::vector<ExcitedState> getSingletStates() const;
    
    // 获取所有三重态激发态
    std::vector<ExcitedState> getTripletStates() const;
    
    // 获取所有振子强度大于阈值的激发态
    std::vector<ExcitedState> getSignificantStates(double threshold = 0.01) const;
    
    // 获取所有TDDFT块
    std::vector<TDDFTBlock> getTDDFTBlocks() const;
    
    // 获取最后一个TDDFT块
    TDDFTBlock getLastTDDFTBlock() const;
    
    // 获取指定ID的TDDFT块
    TDDFTBlock getTDDFTBlock(int block_id) const;
    
    // 获取TDDFT块数量
    int getBlockCount() const;
};
```

### 3. 输入输出模块 (IO Module)

#### 3.1 日志记录 (Logger)
**头文件**: `#include "bane/io/logger.h"`

**功能**: 提供完整的日志记录功能，支持多级别日志和颜色输出。

**主要API**:
```cpp
// 日志级别枚举
enum class Level {
    DEBUG,
    INFO,
    WARNING,
    ERROR
};

// 基础Logger类
class Logger {
public:
    static Logger& getInstance();
    
    void setLevel(Level level);
    Level getLevel() const;
    void enableColorOutput(bool enable);
    
    void log(Level level, const std::string& message);
    
    // 便捷方法
    void debug(const std::string& message);
    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);
};

// 库专用Logger
class LibraryLogger : public Logger {
public:
    static LibraryLogger& getInstance();
};

// 应用程序使用的便捷函数
void log_debug(const std::string& message);
void log_info(const std::string& message);
void log_warning(const std::string& message);
void log_error(const std::string& message);

// 库内部使用的便捷函数
void lib_log_debug(const std::string& message);
void lib_log_info(const std::string& message);
void lib_log_warning(const std::string& message);
void lib_log_error(const std::string& message);
```

## 数据结构

### 原子结构
```cpp
struct Atom {
    std::string symbol;  // 元素符号
    double x, y, z;      // 坐标
};
```

### 前线轨道信息
```cpp
struct FrontierOrbitals {
    double homo;  // HOMO能量
    double lumo;  // LUMO能量
    double gap;   // HOMO-LUMO能隙
};
```

### 振动模式信息
```cpp
struct VibrationalMode {
    int mode_number;       // 振动模式编号
    double frequency;      // 振动频率
    double reduced_mass;   // 约化质量
    double force_constant; // 力常数
    double ir_intensity;   // IR强度
    std::vector<std::array<double, 3>> vectors; // 振动矢量
};
```

### 轨道能量信息
```cpp
struct OrbitalEnergy {
    int index;    // 轨道序号
    double energy; // 轨道能量
};
```

### IRC点信息
```cpp
struct IRCPoint {
    int pathNumber;           // path号
    int pointNumber;          // point号
    double energy;            // 能量(SCF或TDDFT)
    double coordChange;      // 反应坐标变化
    double netCoordChange;   // 累积反应坐标变化
};
```

### 内坐标信息
```cpp
struct InternalCoordinate {
    std::string label;           // 如 "R1", "A1", "D1"
    std::string type;            // "R" (键长), "A" (键角), "D" (二面角)
    std::vector<int> atoms;      // 涉及的原子编号
    std::string definition;      // 原始定义字符串，如 "R(1,2)", "A(2,1,3)"
};
```

### 跃迁轨道对信息
```cpp
struct TransitionPair {
    std::string from_orbital;      // 起始轨道编号（如"45A"、"46B"）
    std::string to_orbital;        // 终止轨道编号（如"47A"、"48B"）
    double coefficient;            // 组态系数
    bool is_reverse_transition = false; // 是否是反向跃迁（<-）
};
```

### 激发态信息
```cpp
struct ExcitedState {
    int state_number;                  // 激发态编号
    std::string multiplicity;          // 数值多重度（如"2.254"）或传统多重度（"Singlet"、"Triplet"）
    std::string irreducible_rep;       // 不可约表示
    double energy_ev;                  // 激发能(eV)
    double wavelength_nm;              // 波长(nm)
    double oscillator_strength;        // 振子强度
    double spin_contamination;         // 自旋污染
    std::vector<TransitionPair> transitions; // 跃迁轨道对与组态系数
};
```

### TDDFT块信息
```cpp
struct TDDFTBlock {
    int block_id;                      // 块标识符
    std::vector<ExcitedState> states;  // 该块中的所有激发态
    double total_energy;               // 该块的总能量
    std::string additional_info;       // 其他相关信息
};
```

### 元素信息
```cpp
struct ElementInfo {
    std::string symbol;
    int atomicNumber;
    double atomicMass;
    std::string name;
};
```

## 使用示例

### 基本使用流程

```cpp
#include "bane/core/gaussian_file.h"
#include "bane/analysis/geometry_analysis.h"
#include "bane/analysis/energy_analysis.h"
#include "bane/analysis/orbital_analysis.h"
#include "bane/analysis/frequency_analysis.h"
#include "bane/analysis/irc_analysis.h"
#include "bane/analysis/misc_analysis.h"
#include "bane/analysis/tddft_analysis.h"
#include "bane/io/logger.h"
#include <iostream>

int main() {
    // 1. 打开Gaussian输出文件
    bane::GaussianFile file("example.log");
    
    if (!file.isValid()) {
        std::cerr << "无法打开文件或文件格式不正确" << std::endl;
        return 1;
    }
    
    // 2. 几何结构分析
    bane::GeometryAnalysis geomAnalysis(file);
    auto geometry = geomAnalysis.getLastGeometry();
    if (geometry) {
        std::cout << "分子包含 " << geometry->getAtomCount() << " 个原子" << std::endl;
        // 保存为XYZ格式
        geomAnalysis.saveAsXYZ(*geometry, "output.xyz");
    }
    
    // 3. 能量分析
    bane::EnergyAnalysis energyAnalysis(file);
    auto energy = energyAnalysis.getEnergy();
    if (energy) {
        std::cout << "SCF能量: " << *energy << " Hartree" << std::endl;
    }
    
    // 4. 轨道分析
    bane::OrbitalAnalysis orbitalAnalysis(file);
    auto frontier = orbitalAnalysis.getFrontierOrbitals();
    if (frontier) {
        std::cout << "HOMO: " << frontier->homo << " eV" << std::endl;
        std::cout << "LUMO: " << frontier->lumo << " eV" << std::endl;
        std::cout << "能隙: " << frontier->gap << " eV" << std::endl;
    }
    
    // 5. 频率分析
    bane::FrequencyAnalysis freqAnalysis(file);
    auto frequencies = freqAnalysis.getFrequencies();
    std::cout << "找到 " << frequencies.size() << " 个振动频率" << std::endl;
    
    // 6. 杂项信息分析
    bane::MiscAnalysis miscAnalysis(file);
    std::cout << "基组: " << miscAnalysis.getBasisSet() << std::endl;
    std::cout << "泛函: " << miscAnalysis.getFunctional() << std::endl;
    std::cout << "点群: " << miscAnalysis.getPointGroup() << std::endl;
    
    // 7. TDDFT分析
    bane::TDDFTAnalysis tddftAnalysis(file);
    tddftAnalysis.parseExcitedStates();
    auto excitedStates = tddftAnalysis.getExcitedStates();
    std::cout << "找到 " << excitedStates.size() << " 个激发态" << std::endl;
    
    // 8. IRC分析
    bane::IRCAnalysis ircAnalysis(file);
    auto pathData = ircAnalysis.getAllPathData();
    std::cout << "找到 " << pathData.size() << " 个IRC路径" << std::endl;
    
    return 0;
}
```

### 高级使用示例

```cpp
// 获取所有几何结构
auto allGeometries = geomAnalysis.getAllGeometries();
std::cout << "找到 " << allGeometries.size() << " 个几何结构" << std::endl;

// 获取收敛的几何结构
auto convergedGeometries = geomAnalysis.getConvergedGeometries();
std::cout << "收敛的几何结构: " << convergedGeometries.size() << " 个" << std::endl;

// 获取梯度收敛信息
auto gradInfo = geomAnalysis.extractGradientSeries();
std::cout << "梯度收敛步数: " << gradInfo.maxForce.size() << std::endl;

// 获取轨道能量范围
auto orbitalEnergies = orbitalAnalysis.getOrbitalEnergies("h-2-h+2");
for (const auto& orb : orbitalEnergies) {
    std::cout << "轨道 " << orb.index << ": " << orb.energy << " eV" << std::endl;
}

// 获取虚频
auto imaginaryFreqs = freqAnalysis.getImaginaryFrequencies();
if (!imaginaryFreqs.empty()) {
    std::cout << "发现 " << imaginaryFreqs.size() << " 个虚频" << std::endl;
}

// 使用元素数据查询
auto& elementData = bane::ElementData::getInstance();
auto elementInfo = elementData.getElementInfo("C");
if (elementInfo) {
    std::cout << "碳原子质量: " << elementInfo->atomicMass << " u" << std::endl;
}

// 使用日志系统
bane::log_info("开始分析Gaussian文件");
bane::log_debug("解析几何结构完成");

// 分析TDDFT激发态
auto singletStates = tddftAnalysis.getSingletStates();
auto tripletStates = tddftAnalysis.getTripletStates();
std::cout << "单重态: " << singletStates.size() << " 个" << std::endl;
std::cout << "三重态: " << tripletStates.size() << " 个" << std::endl;

// 分析IRC路径
ircAnalysis.parseAllPaths();
for (const auto& [pathNum, points] : ircAnalysis.getAllPathData()) {
    std::cout << "路径 " << pathNum << ": " << points.size() << " 个点" << std::endl;
}

// 获取内坐标信息
auto internalCoords = miscAnalysis.getInternalCoordinates();
for (const auto& [label, atoms] : internalCoords) {
    std::cout << label << ": ";
    for (int atom : atoms) {
        std::cout << atom << " ";
    }
    std::cout << std::endl;
}
```

## 编译和链接

### CMake 集成

```cmake
# 在你的 CMakeLists.txt 中
find_package(bane REQUIRED)
target_link_libraries(your_target bane)
```

### 手动编译

```bash
# 编译库
g++ -std=c++17 -I./include -c src/core/*.cpp src/analysis/*.cpp src/io/*.cpp

# 链接到你的项目
g++ -std=c++17 -I./include your_code.cpp *.o -o your_program
```

## 依赖要求

- C++17 兼容的编译器
- CMake 3.10 或更高版本（如果使用 CMake 构建）

## 注意事项

1. 所有分析类都需要一个有效的 `GaussianFile` 对象
2. 某些功能可能需要特定的 Gaussian 计算类型（如频率分析需要频率计算）
3. 大文件处理时注意内存使用
4. 建议在使用前检查文件的有效性


