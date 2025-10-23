#pragma once

#include <bane/core/gaussian_file.h>
#include <vector>
#include <string>
#include <optional>
#include <memory>

namespace bane {

// 跃迁轨道对信息结构体
struct TransitionPair {
    std::string from_orbital;      // 起始轨道编号（如"45A"、"46B"）
    std::string to_orbital;        // 终止轨道编号（如"47A"、"48B"）
    double coefficient;            // 组态系数
    bool is_reverse_transition = false; // 是否是反向跃迁（<-）
    
    // 辅助函数：从字符串轨道标识中提取数字部分
    int getFromOrbitalNumber() const {
        std::string num_str = from_orbital;
        // 移除末尾的A或B
        if (!num_str.empty() && (num_str.back() == 'A' || num_str.back() == 'B')) {
            num_str.pop_back();
        }
        return std::stoi(num_str);
    }
    
    int getToOrbitalNumber() const {
        std::string num_str = to_orbital;
        // 移除末尾的A或B
        if (!num_str.empty() && (num_str.back() == 'A' || num_str.back() == 'B')) {
            num_str.pop_back();
        }
        return std::stoi(num_str);
    }
    
    // 辅助函数：获取轨道类型
    std::string getFromOrbitalType() const {
        if (!from_orbital.empty() && (from_orbital.back() == 'A' || from_orbital.back() == 'B')) {
            return std::string(1, from_orbital.back());
        }
        return "";
    }
    
    std::string getToOrbitalType() const {
        if (!to_orbital.empty() && (to_orbital.back() == 'A' || to_orbital.back() == 'B')) {
            return std::string(1, to_orbital.back());
        }
        return "";
    }
};

// 激发态信息结构体
struct ExcitedState {
    int state_number;                  // 激发态编号
    std::string multiplicity;          // 数值多重度（如"2.254"）或传统多重度（"Singlet"、"Triplet"）
    std::string irreducible_rep;       // 不可约表示
    double energy_ev;                  // 激发能(eV)
    double wavelength_nm;              // 波长(nm)
    double oscillator_strength;        // 振子强度
    double spin_contamination;         // 自旋污染
    std::vector<TransitionPair> transitions; // 跃迁轨道对与组态系数
    
    // 辅助函数：判断是否为单重态（基于数值多重度）
    bool isSinglet() const {
        if (multiplicity == "Singlet") return true;
        try {
            double mult = std::stod(multiplicity);
            return std::abs(mult - 1.0) < 0.5; // 接近1的视为单重态
        } catch (...) {
            return false;
        }
    }
    
    // 辅助函数：判断是否为三重态
    bool isTriplet() const {
        if (multiplicity == "Triplet") return true;
        try {
            double mult = std::stod(multiplicity);
            return std::abs(mult - 3.0) < 1.0; // 接近3的视为三重态
        } catch (...) {
            return false;
        }
    }
};

// TDDFT输出块结构体
struct TDDFTBlock {
    int block_id;                      // 块标识符
    std::vector<ExcitedState> states;  // 该块中的所有激发态
    double total_energy;               // 该块的总能量
    std::string additional_info;       // 其他相关信息
};

class TDDFTAnalysis {
public:
    explicit TDDFTAnalysis(const GaussianFile& file);
    
    // 解析所有激发态信息
    void parseExcitedStates();
    
    // 获取所有激发态信息
    std::vector<ExcitedState> getExcitedStates() const;
    
    // 获取指定编号的激发态信息
    std::optional<ExcitedState> getExcitedState(int state_number) const;
    
    // 获取所有单重态激发态（更新：支持数值多重度判断）
    std::vector<ExcitedState> getSingletStates() const;
    
    // 获取所有三重态激发态（更新：支持数值多重度判断）
    std::vector<ExcitedState> getTripletStates() const;
    
    // 获取所有振子强度大于阈值的激发态
    std::vector<ExcitedState> getSignificantStates(double threshold = 0.01) const;
    
    // 新增：获取所有TDDFT块
    std::vector<TDDFTBlock> getTDDFTBlocks() const;
    
    // 新增：获取最后一个TDDFT块
    TDDFTBlock getLastTDDFTBlock() const;
    
    // 新增：获取指定ID的TDDFT块
    TDDFTBlock getTDDFTBlock(int block_id) const;
    
    // 新增：获取TDDFT块数量
    int getBlockCount() const;

private:
    const GaussianFile& file_;
    std::vector<ExcitedState> excited_states_;
    std::vector<TDDFTBlock> tddft_blocks_;  // 新增：存储所有TDDFT块
    bool parsed_ = false;
    
    // 内部解析函数
    void parseExcitedStateBlock(const std::vector<std::string>& lines, size_t& line_index);
};

} // namespace bane