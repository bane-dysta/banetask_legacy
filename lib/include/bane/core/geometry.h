#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace bane {

struct Atom {
    std::string symbol;
    double x{0.0};
    double y{0.0};
    double z{0.0};

    Atom() = default;
    Atom(const std::string& sym, double x_, double y_, double z_)
        : symbol(sym), x(x_), y(y_), z(z_) {}
};

class Geometry {
public:
    using Point3D = std::array<double, 3>;

    Geometry() = default;
    explicit Geometry(std::vector<Atom> atoms) : atoms_(std::move(atoms)) {}

    size_t getAtomCount() const noexcept { return atoms_.size(); }

    const std::vector<Atom>& getAtoms() const noexcept { return atoms_; }
    std::vector<Atom>& getAtoms() noexcept { return atoms_; }

    // Geometry utilities
    static double calculateBondLength(const Point3D& p1, const Point3D& p2);
    static double calculateBondAngle(const Point3D& p1, const Point3D& p2, const Point3D& p3);
    static double calculateDihedral(const Point3D& p1, const Point3D& p2,
                                   const Point3D& p3, const Point3D& p4);

    // Exposed low-level vector helpers (used by tools and internal calculations)
    static double vectorLength(const Point3D& v);
    static Point3D subtract(const Point3D& p1, const Point3D& p2);

    // Exposed for unit tests and some tools
    static double dotProduct(const Point3D& v1, const Point3D& v2);
    static Point3D crossProduct(const Point3D& v1, const Point3D& v2);

private:
    std::vector<Atom> atoms_;
};

} // namespace bane
