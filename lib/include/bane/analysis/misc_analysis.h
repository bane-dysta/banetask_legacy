#pragma once

#include <bane/core/gaussian_file.h>
#include <string>
#include <optional>
#include <vector>
#include <map>

namespace bane {

// 内坐标信息结构体
struct InternalCoordinate {
    std::string label;           // 如 "R1", "A1", "D1"
    std::string type;            // "R" (键长), "A" (键角), "D" (二面角)
    std::vector<int> atoms;      // 涉及的原子编号
    std::string definition;      // 原始定义字符串，如 "R(1,2)", "A(2,1,3)"
};

class MiscAnalysis {
public:
    explicit MiscAnalysis(const GaussianFile& file);
    
    // 提取基组信息
    // 返回值示例: "def2SVP (5D, 7F)" 或 "6-31G(d,p) (6D, 7F)"
    std::string getBasisSet() const;
    
    // 提取泛函信息
    // 返回值示例: "RPBE1PBE"
    std::string getFunctional() const;
    
    // 提取基态电子态的不可约表示
    // 返回值示例: "1-A"
    // 如果找不到（比如使用了nosymm选项），返回std::nullopt
    std::optional<std::string> getElectronicState() const;
    
    // 提取点群对称性
    // 返回值示例: "C1"
    std::string getPointGroup() const;
    
    // 提取关键词行
    // 从文件开始的500行内提取被多连字符包围的#开头行
    // 返回合并后的关键词字符串
    std::string getKeywords() const;
    
    // 提取内坐标对应表
    // 返回内坐标标识符到原子编号的映射
    // 例如: {"R1" -> {1,2}, "A1" -> {2,1,3}, "D1" -> {2,1,5,6}}
    std::map<std::string, std::vector<int>> getInternalCoordinates() const;

private:
    const GaussianFile& file_;
    
    // 缓存变量，避免重复解析
    mutable std::string basis_set_;
    mutable std::string functional_;
    mutable std::optional<std::string> electronic_state_;
    mutable std::string point_group_;
    mutable std::string keywords_;
    mutable std::map<std::string, std::vector<int>> internal_coordinates_;
    
    // 解析状态标志
    mutable bool parsed_basis_set_ = false;
    mutable bool parsed_functional_ = false;
    mutable bool parsed_electronic_state_ = false;
    mutable bool parsed_point_group_ = false;
    mutable bool parsed_keywords_ = false;
    mutable bool parsed_internal_coordinates_ = false;
    
    // 内部解析函数
    void parseBasisSet() const;
    void parseFunctional() const;
    void parseElectronicState() const;
    void parsePointGroup() const;
    void parseKeywords() const;
    void parseInternalCoordinates() const;
};

} // namespace bane 