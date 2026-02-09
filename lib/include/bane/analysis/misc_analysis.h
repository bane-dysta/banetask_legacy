#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "bane/core/gaussian_file.h"

namespace bane {

class MiscAnalysis {
public:
    explicit MiscAnalysis(const GaussianFile& file);

    std::string getBasisSet() const;
    std::string getFunctional() const;
    std::optional<std::string> getElectronicState() const;
    std::string getPointGroup() const;
    std::string getKeywords() const;

    std::map<std::string, std::vector<int>> getInternalCoordinates() const;

private:
    void parseBasisSet() const;
    void parseFunctional() const;
    void parseElectronicState() const;
    void parsePointGroup() const;
    void parseKeywords() const;
    void parseInternalCoordinates() const;

    const GaussianFile& file_;

    mutable std::string basis_set_;
    mutable std::string functional_;
    mutable std::optional<std::string> electronic_state_;
    mutable std::string point_group_;
    mutable std::string keywords_;
    mutable std::map<std::string, std::vector<int>> internal_coordinates_;

    mutable bool parsed_basis_set_{false};
    mutable bool parsed_functional_{false};
    mutable bool parsed_electronic_state_{false};
    mutable bool parsed_point_group_{false};
    mutable bool parsed_keywords_{false};
    mutable bool parsed_internal_coordinates_{false};
};

} // namespace bane
