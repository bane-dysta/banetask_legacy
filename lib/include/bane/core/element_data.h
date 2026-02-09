#pragma once

#include <memory>
#include <optional>
#include <string>

namespace bane {

class ElementData {
public:
    struct ElementInfo {
        std::string symbol;
        int atomicNumber;
        double atomicMass;
        std::string name;

        // Legacy aliases for backward compatibility
        int number;
        double mass;
    };

    ElementData(const ElementData&) = delete;
    ElementData& operator=(const ElementData&) = delete;

    static ElementData& getInstance();

    std::optional<int> symbolToNumber(const std::string& symbol) const;
    std::optional<std::string> numberToSymbol(int number) const;

    std::optional<ElementInfo> getElementInfo(const std::string& symbol) const;
    std::optional<ElementInfo> getElementInfo(int number) const;

private:
    ElementData();
    ~ElementData();

    void initializeData();

    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

} // namespace bane
