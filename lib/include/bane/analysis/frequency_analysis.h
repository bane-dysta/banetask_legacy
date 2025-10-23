#pragma once

#include <bane/core/gaussian_file.h>
#include <vector>
#include <array>
#include <optional>

namespace bane {

// 振动模式信息的结构体
struct VibrationalMode {
    int mode_number;       // 振动模式编号（从1开始）
    double frequency;      // 振动频率
    double reduced_mass;   // 约化质量
    double force_constant; // 力常数
    double ir_intensity;   // IR强度
    std::vector<std::array<double, 3>> vectors; // 振动矢量 (X,Y,Z)
};

class FrequencyAnalysis {
public:
    explicit FrequencyAnalysis(const GaussianFile& file);
    
    // 获取所有振动频率
    std::vector<double> getFrequencies() const;
    
    // 获取所有虚频
    std::vector<double> getImaginaryFrequencies() const;
    
    // 获取所有振动模式信息
    std::vector<VibrationalMode> getVibrationalModes() const;
    
    // 获取所有虚频模式信息
    std::vector<VibrationalMode> getImaginaryModes() const;
    
    // 获取指定编号的振动模式信息
    std::optional<VibrationalMode> getVibrationalMode(int mode_number) const;

private:
    const GaussianFile& file_;
    std::vector<double> frequencies_;         // 存储所有频率
    std::vector<VibrationalMode> vibrations_; // 存储所有振动模式信息
    
    void parseFrequencies();       // 解析所有频率
    void parseVibrationalModes();  // 解析振动模式信息
};

} // namespace bane 