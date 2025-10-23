#pragma once

#include <bane/core/gaussian_file.h>
#include <vector>
#include <optional>

namespace bane {

class EnergyAnalysis {
public:
    explicit EnergyAnalysis(const GaussianFile& file);
    
    // 显式解析接口
    void parseAllEnergies();  // 解析所有类型能量
    void parseSCFEnergies();  // 只解析SCF能量
    void parseTDDFTEnergies(); // 只解析TDDFT能量
    void parseThermalCorrection(); // 只解析热校正
    void parseONIOMEnergies(); // 只解析ONIOM能量
    
    // 基本能量获取功能
    std::vector<double> getEnergyList() const;          
    std::vector<double> getTDDFTEnergyList() const;     
    std::optional<double> getThermalCorrection() const;  
    
    // 获取最后一个能量点
    std::optional<double> getEnergy() const;            
    std::optional<double> getTDDFTEnergy() const;       

    // ONIOM能量获取功能
    std::optional<double> getONIOMMLMEnergy() const;        // 获取最后一个MLM能量
    std::optional<double> getONIOMMHMEnergy() const;        // 获取最后一个MHM能量
    std::optional<double> getONIOMMLREnergy() const;        // 获取最后一个MLR能量
    std::optional<double> getONIOMExtrapolatedEnergy() const; // 获取最后一个外推能量
    
    std::vector<double> getONIOMMLMEnergyList() const;      // 获取所有MLM能量
    std::vector<double> getONIOMMHMEnergyList() const;      // 获取所有MHM能量
    std::vector<double> getONIOMMLREnergyList() const;      // 获取所有MLR能量
    std::vector<double> getONIOMExtrapolatedEnergyList() const; // 获取所有外推能量

private:
    const GaussianFile& file_;
    std::optional<double> lastEnergy_;      
    std::vector<double> energies_;          
    std::optional<double> lastTDDFTEnergy_; 
    std::vector<double> tddftEnergies_;     
    std::optional<double> thermalCorrection_;
    
    // ONIOM能量存储
    std::optional<double> lastONIOMMLMEnergy_;      // 最后一个MLM能量
    std::optional<double> lastONIOMMHMEnergy_;      // 最后一个MHM能量
    std::optional<double> lastONIOMMLREnergy_;      // 最后一个MLR能量
    std::optional<double> lastONIOMExtrapolatedEnergy_; // 最后一个外推能量
    
    std::vector<double> oniomMLMEnergies_;          // 所有MLM能量
    std::vector<double> oniomMHMEnergies_;          // 所有MHM能量
    std::vector<double> oniomMLREnergies_;          // 所有MLR能量
    std::vector<double> oniomExtrapolatedEnergies_; // 所有外推能量
    
    // 标记已解析的类型
    bool scfParsed_ = false;
    bool tddftParsed_ = false;
    bool thermalParsed_ = false;
    bool oniomParsed_ = false;
    
    // 内部解析函数
    void parseEnergy();     
    void parseEnergies();   
    void parseTDDFTEnergy();
};

} // namespace bane