#pragma once

#include <optional>
#include <string>
#include <vector>

#include "bane/core/gaussian_file.h"

namespace bane {

struct OrbitalEnergy {
    int index;   // 1-based orbital index
    double energy;
};

struct FrontierOrbitals {
    double homo;
    double lumo;
    double gap;
};

class OrbitalAnalysis {
public:
    explicit OrbitalAnalysis(const GaussianFile& file);

    std::vector<OrbitalEnergy> getOrbitals() const;
    // Tooling convenience API (used by tools/banedata.cpp)
    std::vector<OrbitalEnergy> getOrbitalEnergies(const std::string& pattern) const;
    std::optional<int> getHOMOIndex() const;

    std::optional<OrbitalEnergy> getOrbitalEnergy(int orbital_index) const;
    std::optional<FrontierOrbitals> getFrontierOrbitals() const;

    // Legacy convenience API (used by older tools/tests)
    std::optional<double> getHOMO() const;
    std::optional<double> getLUMO() const;
    std::optional<double> getGap() const;

private:
    std::vector<double> parseEnergiesFromLine(const std::string& line) const;
    void parseOrbitals();

    const GaussianFile& file_;
    std::vector<OrbitalEnergy> orbitals_;
    std::optional<int> homo_index_; // 1-based
};

} // namespace bane
