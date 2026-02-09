#pragma once

#include <map>
#include <optional>
#include <vector>

#include "bane/core/gaussian_file.h"
#include "bane/analysis/energy_analysis.h"

namespace bane {

struct IRCPoint {
    int pathNumber{0};
    int pointNumber{0};
    double energy{0.0};
    double coordChange{0.0};
    double netCoordChange{0.0};

    IRCPoint() = default;
    IRCPoint(int path, int point) : pathNumber(path), pointNumber(point) {}
};

class IRCAnalysis {
public:
    explicit IRCAnalysis(const GaussianFile& file);

    void parseAllPaths();
    void parsePath(int pathNumber);

    std::map<int, std::vector<IRCPoint>> getAllPathData() const;
    std::optional<std::vector<IRCPoint>> getPathData(int pathNumber) const;

    size_t getPathCount() const;
    size_t getPointCount(int pathNumber) const;

private:
    void parsePoint0();
    bool isPathStart(const std::string& line) const;
    bool isPointInfo(const std::string& line) const;

    const GaussianFile& file_;
    EnergyAnalysis energyAnalysis_;

    std::map<int, std::vector<IRCPoint>> pathData_;
    std::map<int, bool> pathParsed_;
};

} // namespace bane
