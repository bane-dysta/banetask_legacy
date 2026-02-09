#pragma once

#include <optional>
#include <string>
#include <vector>

#include "bane/core/gaussian_file.h"
#include "bane/core/geometry.h"

namespace bane {

enum class GeometryType {
    STANDARD,
    INPUT
};

struct GradientInfo {
    std::vector<double> maxForce;
    std::vector<double> rmsForce;
    std::vector<double> maxDisp;
    std::vector<double> rmsDisp;
};

struct CartesianForcesInfo {
    std::vector<double> maxForce;
    std::vector<double> rmsForce;
};

struct ChargeMultiplicityInfo {
    int charge{0};
    int multiplicity{1};
};

struct ConvergedFrameInfo {
    Geometry geometry;
    size_t originalIndex{0};
    double maxForce{0.0};
    double rmsForce{0.0};
    double maxDisp{0.0};
    double rmsDisp{0.0};
    double energy{0.0};
};

struct EigenInfo {
    std::vector<std::vector<double>> eigenvalues;
    std::vector<std::vector<std::string>> eigenvector_labels;
    std::vector<std::vector<double>> eigenvector_values;
};

class GeometryAnalysis {
public:
    // Backward-compatible alias: some tools expect GeometryType to be nested under GeometryAnalysis.
    using GeometryType = bane::GeometryType;

    explicit GeometryAnalysis(const GaussianFile& file);

    std::optional<size_t> findLastGeometryLine() const;
    std::vector<size_t> findAllGeometryLines(const std::string& pattern) const;

    std::optional<Geometry> getLastGeometry() const;
    std::vector<Geometry> getAllGeometries(GeometryType type = GeometryType::STANDARD) const;

    // XYZ output helpers
    std::string saveAsXYZ(const Geometry& geom, const std::string& filename = "",
                          const std::optional<ChargeMultiplicityInfo>& charge_mult = std::nullopt,
                          const std::optional<GradientInfo>& gradInfo = std::nullopt,
                          const std::vector<double>& energies = {},
                          size_t frameIndex = 0) const;

    std::string saveMultipleAsXYZ(const std::vector<Geometry>& geometries,
                                  const std::string& filename = "",
                                  const std::optional<GradientInfo>& gradInfo = std::nullopt,
                                  const std::vector<double>& energies = {}) const;

    std::string saveConvergedFramesAsXYZ(const std::vector<ConvergedFrameInfo>& frames,
                                         const std::string& filename) const;

    GradientInfo extractGradientSeries() const;
    CartesianForcesInfo extractCartesianForces() const;

    std::string saveGradientSeries(const GradientInfo& gradInfo,
                                   const std::string& filename = "") const;

    std::vector<Geometry> getConvergedGeometries() const;
    std::vector<ConvergedFrameInfo> getConvergedFramesWithInfo() const;

    // Lightweight convergence helpers.
    // Indices are 0-based and correspond to the geometry/gradient series order.
    std::vector<size_t> getConvergedIndices() const;
    // Returns a mask (0/1) of length max(frame_count, grad_series_len). If frame_count==0,
    // the mask length equals the gradient series length.
    std::vector<char> getConvergedMask(size_t frame_count = 0) const;

    EigenInfo extractEigenInfo() const;
    std::optional<ChargeMultiplicityInfo> extractChargeMultiplicity() const;

    std::string saveIRCPathAsXYZ(const std::string& filename = "", bool reverse_path1 = false) const;

    std::string saveEigenInfo(const EigenInfo& eigenInfo, const std::string& filename = "") const;

private:
    std::optional<Geometry> parseGeometry(size_t start_line) const;
    std::optional<Geometry> parseTransitionStateGeometry() const;

    const GaussianFile& file_;
};

} // namespace bane
