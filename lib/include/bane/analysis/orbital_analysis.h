#pragma once

#include <bane/core/gaussian_file.h>
#include <optional>
#include <string>
#include <vector>
#include <map>

namespace bane {

struct FrontierOrbitals {
    double homo;  // HOMO能量
    double lumo;  // LUMO能量
    double gap;   // HOMO-LUMO能隙
};

struct OrbitalEnergy {
    int index;    // 轨道序号
    double energy;// 轨道能量
};

class OrbitalAnalysis {
public:
    explicit OrbitalAnalysis(const GaussianFile& file);
    
    // 获取HOMO能量
    std::optional<double> getHOMO() const;
    
    // 获取LUMO能量
    std::optional<double> getLUMO() const;
    
    // 获取HOMO-LUMO能隙
    std::optional<double> getGap() const;
    
    // 获取HOMO的索引号(1-based)
    std::optional<int> getHOMOIndex() const;
    
    // 获取所有前线轨道信息
    std::optional<FrontierOrbitals> getFrontierOrbitals() const;
    
    // 获取指定轨道的能量
    // 支持的格式:
    // - 单个轨道: "1", "2", "h", "l", "h-1", "l+2"
    // - 轨道范围: "1-3", "h-2-h", "l-l+2"
    std::vector<OrbitalEnergy> getOrbitalEnergies(const std::string& pattern) const;

private:
    const GaussianFile& file_;
    std::optional<double> homo_;  // HOMO能量
    std::optional<double> lumo_;  // LUMO能量
    std::vector<double> occ_energies_;   // 所有占据轨道能量
    std::vector<double> virt_energies_;  // 所有虚轨道能量
    
    void parseOrbitals();  // 解析轨道能量
    
    // 辅助函数：解析单个轨道描述符
    // 如: "1", "h", "l", "h-1", "l+2"
    std::optional<int> parseOrbitalIndex(const std::string& desc) const;
    
    // 辅助函数：获取指定序号的轨道能量
    std::optional<OrbitalEnergy> getOrbitalEnergy(int index) const;
};

} // namespace bane 