#ifndef ELEMENT_DATA_H
#define ELEMENT_DATA_H

#include <string>
#include <map>
#include <optional>

/**
 * @class ElementData
 * @brief 提供元素数据和转换功能的单例类
 * 
 * 此类存储原子序数和元素符号之间的映射关系，用于在计算化学输入/输出处理中进行转换
 */
class ElementData {
public:
    /**
     * 获取ElementData单例实例
     * @return ElementData单例的引用
     */
    static ElementData& getInstance();

    /**
     * 原子序数转换为元素符号
     * @param atomicNumber 原子序数
     * @return 元素符号，如果不存在则返回空
     */
    std::optional<std::string> numberToSymbol(int atomicNumber) const;

    /**
     * 元素符号转换为原子序数
     * @param symbol 元素符号
     * @return 原子序数，如果不存在则返回空
     */
    std::optional<int> symbolToNumber(const std::string& symbol) const;

private:
    // 私有构造函数，防止外部实例化
    ElementData();

    // 存储原子序数到元素符号的映射
    std::map<int, std::string> numberToSymbolMap;
    
    // 存储元素符号到原子序数的映射
    std::map<std::string, int> symbolToNumberMap;
};

#endif // ELEMENT_DATA_H 