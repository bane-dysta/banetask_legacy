#pragma once

#include <bane/core/gaussian_file.h>
#include <bane/core/geometry.h>
#include <optional>
#include <string>
#include <vector>
#include <map>

namespace bane {

// 梯度收敛信息结构体
struct GradientInfo {
    std::vector<double> maxForce;   // 最大力
    std::vector<double> rmsForce;   // 均方根力
    std::vector<double> maxDisp;    // 最大位移
    std::vector<double> rmsDisp;    // 均方根位移
};

// 笛卡尔受力信息结构体
struct CartesianForcesInfo {
    std::vector<double> maxForce;   // 笛卡尔坐标下的最大受力
    std::vector<double> rmsForce;   // 笛卡尔坐标下的均方根受力
};

// 添加新的结构体
struct ChargeMultiplicityInfo {
    int charge;
    int multiplicity;
};

// 收敛帧信息结构体
struct ConvergedFrameInfo {
    Geometry geometry;
    double maxForce;
    double rmsForce;
    double maxDisp;
    double rmsDisp;
    double energy;
};

// 本征值和特征向量信息结构体
struct EigenInfo {
    std::vector<std::vector<double>> eigenvalues;  // 每步的本征值序列
    std::vector<std::vector<std::string>> eigenvector_labels;  // 每步的特征向量标识(如D94, D96等)
    std::vector<std::vector<double>> eigenvector_values;  // 每步的特征向量数值
};

class GeometryAnalysis {
public:
    enum class GeometryType {
        STANDARD,
        INPUT
    };
    
    explicit GeometryAnalysis(const GaussianFile& file);
    
    // 获取几何结构
    std::optional<Geometry> getLastGeometry() const;
    std::vector<Geometry> getAllGeometries(GeometryType type = GeometryType::STANDARD) const;
    std::vector<Geometry> getConvergedGeometries() const;  // 新增：获取收敛的几何结构
    std::vector<ConvergedFrameInfo> getConvergedFramesWithInfo() const;  // 新增：获取收敛帧及其信息
    
    // 提取梯度收敛信息
    GradientInfo extractGradientSeries() const;
    // 提取笛卡尔受力信息
    CartesianForcesInfo extractCartesianForces() const;
    
    // 提取本征值和特征向量信息
    EigenInfo extractEigenInfo() const;
    
    // 提取电荷和多重度信息
    std::optional<ChargeMultiplicityInfo> extractChargeMultiplicity() const;
    
    // 保存几何结构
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
    
    // 添加IRC路径保存为多帧XYZ的功能
    std::string saveIRCPathAsXYZ(const std::string& filename = "", bool reverse_path1 = true) const;
    
private:
    const GaussianFile& file_;
    
    // 从指定行开始解析几何结构
    std::optional<Geometry> parseGeometry(size_t start_line) const;
    
    // 查找最后一个几何结构的起始行
    std::optional<size_t> findLastGeometryLine() const;
    
    // 查找所有几何结构的起始行
    std::vector<size_t> findAllGeometryLines(const std::string& pattern) const;
    
    // 从文件开头解析过渡态结构
    std::optional<Geometry> parseTransitionStateGeometry() const;
};

} // namespace bane 