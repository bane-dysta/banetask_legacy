#pragma once

#include <cmath>
#include <cctype>
#include <optional>
#include <string>
#include <vector>

#include "bane/core/gaussian_file.h"

namespace bane {

struct TransitionPair {
    int from_orbital{-1};
    int to_orbital{-1};
    std::string from_orbital_type;
    std::string to_orbital_type;
    double coefficient{0.0};
    bool is_reverse_transition{false};

    int getFromOrbitalNumber() const noexcept { return from_orbital; }
    int getToOrbitalNumber() const noexcept { return to_orbital; }
    std::string getFromOrbitalType() const { return from_orbital_type; }
    std::string getToOrbitalType() const { return to_orbital_type; }
};

struct ExcitedState {
    int state_number{0};
    std::string multiplicity;
    std::string irreducible_rep;
    double energy_ev{0.0};
    double wavelength_nm{0.0};
    double oscillator_strength{0.0};
    double spin_contamination{0.0};
    std::vector<TransitionPair> transitions;

    bool isSinglet() const {
        if (multiplicity == "Singlet" || multiplicity == "singlet") {
            return true;
        }
        if (multiplicity == "Triplet" || multiplicity == "triplet") {
            return false;
        }
        // Some Gaussian outputs may report numeric multiplicity-like values.
        try {
            const double m = std::stod(multiplicity);
            return std::abs(m - 1.0) < 0.6;
        } catch (...) {
            return false;
        }
    }

    bool isTriplet() const {
        if (multiplicity == "Triplet" || multiplicity == "triplet") {
            return true;
        }
        if (multiplicity == "Singlet" || multiplicity == "singlet") {
            return false;
        }
        try {
            const double m = std::stod(multiplicity);
            return std::abs(m - 3.0) < 0.6;
        } catch (...) {
            return false;
        }
    }
};

struct TDDFTBlock {
    int block_id{0};
    std::vector<ExcitedState> states;
    double total_energy{0.0};
    std::string comment;
};

class TDDFTAnalysis {
public:
    explicit TDDFTAnalysis(const GaussianFile& file);

    std::vector<ExcitedState> getExcitedStates() const;
    std::optional<ExcitedState> getExcitedState(int state_number) const;

    std::vector<ExcitedState> getSingletStates() const;
    std::vector<ExcitedState> getTripletStates() const;

    std::vector<ExcitedState> getSignificantStates(double min_oscillator_strength = 0.01) const;

    // Block-oriented APIs
    std::vector<TDDFTBlock> getTDDFTBlocks() const;
    // Preferred: avoids deep copy of large TDDFT blocks.
    const std::vector<TDDFTBlock>& getTDDFTBlocksRef() const;
    TDDFTBlock getLastTDDFTBlock() const;
    TDDFTBlock getTDDFTBlock(int block_id) const;

    int getBlockCount() const;
    void parseExcitedStates();

private:

    const GaussianFile& file_;

    std::vector<ExcitedState> excited_states_;
    std::vector<TDDFTBlock> tddft_blocks_;
    bool parsed_{false};
};

} // namespace bane
