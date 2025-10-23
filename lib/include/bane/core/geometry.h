#pragma once

#include <array>
#include <vector>
#include <string>

namespace bane {

struct Atom {
    std::string symbol;
    double x, y, z;
    
    Atom(const std::string& sym, double x_val, double y_val, double z_val)
        : symbol(sym), x(x_val), y(y_val), z(z_val) {}
};

class Geometry {
public:
    using Point3D = std::array<double, 3>;
    
    // 构造函数
    Geometry() = default;
    explicit Geometry(const std::vector<Atom>& atoms) : atoms_(atoms) {}
    
    // 获取原子列表
    const std::vector<Atom>& getAtoms() const { return atoms_; }
    
    // 获取原子数量
    size_t getAtomCount() const { return atoms_.size(); }
    
    // 计算两点之间的距离
    static double calculateBondLength(const Point3D& p1, const Point3D& p2);
    
    // 计算三点形成的角度(返回角度值,单位:度)
    static double calculateBondAngle(const Point3D& p1, const Point3D& p2, const Point3D& p3);
    
    // 计算四点形成的二面角(返回角度值,单位:度)
    static double calculateDihedral(const Point3D& p1, const Point3D& p2, 
                                  const Point3D& p3, const Point3D& p4);
                                  
    // 向量操作
    static double dotProduct(const Point3D& v1, const Point3D& v2);
    static Point3D crossProduct(const Point3D& v1, const Point3D& v2);
    static double vectorLength(const Point3D& v);
    static Point3D subtract(const Point3D& p1, const Point3D& p2);
    
private:
    std::vector<Atom> atoms_;
};

} // namespace bane 