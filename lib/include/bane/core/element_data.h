#pragma once

#include <string>
#include <optional>
#include <memory>  // 添加这行，用于 std::unique_ptr

namespace bane {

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

private:
    ElementData();  // 私有构造函数
    void initializeData();
    
    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

} // namespace bane 