#pragma once

#include <optional>
#include <string>
#include <vector>

#include "bane/core/gaussian_file.h"

namespace bane {

class EnergyAnalysis {
public:
    explicit EnergyAnalysis(const GaussianFile& file);

    // Convenience to parse everything in one go.
    void parseAllEnergies();

    std::optional<double> getEnergy() const;
    std::vector<double> getEnergyList() const;

    std::optional<double> getTDDFTEnergy() const;
    std::vector<double> getTDDFTEnergyList() const;

    std::optional<double> getThermalCorrection() const;

    // ONIOM energies
    std::optional<double> getONIOMMLMEnergy() const;
    std::optional<double> getONIOMMHMEnergy() const;
    std::optional<double> getONIOMMLREnergy() const;
    std::optional<double> getONIOMExtrapolatedEnergy() const;

    std::vector<double> getONIOMMLMEnergyList() const;
    std::vector<double> getONIOMMHMEnergyList() const;
    std::vector<double> getONIOMMLREnergyList() const;
    std::vector<double> getONIOMExtrapolatedEnergyList() const;

private:
    void parseEnergy();
    void parseEnergies();
    void parseTDDFTEnergy();
    void parseTDDFTEnergies();
    void parseThermalCorrection();
    void parseONIOMEnergies();

    void parseSCFEnergies();

    const GaussianFile& file_;

    // Parsed results
    std::optional<double> lastEnergy_;
    std::vector<double> energies_;

    std::optional<double> lastTDDFTEnergy_;
    std::vector<double> tddftEnergies_;

    std::optional<double> thermalCorrection_;

    std::optional<double> lastONIOMMLMEnergy_;
    std::optional<double> lastONIOMMHMEnergy_;
    std::optional<double> lastONIOMMLREnergy_;
    std::optional<double> lastONIOMExtrapolatedEnergy_;

    std::vector<double> oniomMLMEnergies_;
    std::vector<double> oniomMHMEnergies_;
    std::vector<double> oniomMLREnergies_;
    std::vector<double> oniomExtrapolatedEnergies_;

    // Parse state flags
    bool scfParsed_{false};
    bool tddftParsed_{false};
    bool thermalParsed_{false};
    bool oniomParsed_{false};
};

} // namespace bane
