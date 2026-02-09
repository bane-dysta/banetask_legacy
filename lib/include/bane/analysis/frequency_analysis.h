#pragma once

#include <array>
#include <optional>
#include <vector>

#include "bane/core/gaussian_file.h"

namespace bane {

struct VibrationalMode {
    int mode_number{0};
    double frequency{0.0};
    double reduced_mass{0.0};
    double force_constant{0.0};
    double ir_intensity{0.0};
    std::vector<std::array<double, 3>> vectors; // 1-based indexing in Gaussian output mapped to 0-based here
};

class FrequencyAnalysis {
public:
    explicit FrequencyAnalysis(const GaussianFile& file);

    std::vector<double> getFrequencies() const;
    std::vector<double> getImaginaryFrequencies() const;

    std::vector<VibrationalMode> getVibrationalModes() const;
    std::vector<VibrationalMode> getImaginaryModes() const;

    std::optional<VibrationalMode> getVibrationalMode(int mode_number) const;

private:
    void parseFrequencies();
    void parseVibrationalModes();

    const GaussianFile& file_;

    std::vector<double> frequencies_;
    std::vector<VibrationalMode> vibrations_;
};

} // namespace bane
