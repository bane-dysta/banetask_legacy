#ifndef GEOMETRY_PROCESSOR_H
#define GEOMETRY_PROCESSOR_H

#include <string>
#include <vector>
#include <optional>

// 前向声明
struct TaskInfo;

/**
 * @struct GeometryData
 * @brief 存储几何信息，包括坐标、电荷和自旋多重度
 */
struct GeometryData {
    std::vector<std::string> coordinates; // 每行格式如 "C 0.0 0.0 0.0"
    int charge = 0;
    int spinMultiplicity = 1; // 默认为单重态
    bool valid = false;       // 标记数据是否有效
};

/**
 * @class GeometryProcessor
 * @brief 负责从计算化学输出文件中提取几何信息
 *
 * 目前主要支持从Gaussian log文件中提取最后的几何结构、电荷和自旋多重度
 */
class GeometryProcessor {
public:
    /**
     * 从指定文件提取几何数据（坐标、电荷、自旋多重度）
     * @param filePath 文件路径（通常是.log文件）
     * @return 包含几何数据的GeometryData结构体，如果失败则valid为false
     */
    static GeometryData extractGeometryData(const std::string& filePath);

    /**
     * 从输入文件中提取几何数据 (支持.gjf, .com, .xyz等格式)
     * @param filePath 输入文件路径
     * @return 包含几何数据的GeometryData结构体，如果失败则valid为false
     */
    static GeometryData extractFromFile(const std::string& filePath);
    
    /**
     * 从Gaussian日志文件中提取最终优化后的几何数据
     * @param logFilePath 日志文件路径
     * @return 包含几何数据的GeometryData结构体，如果失败则valid为false
     */
    static GeometryData extractFromLog(const std::string& logFilePath);

    /**
     * 根据任务信息获取几何数据，支持多种数据源
     * @param task 任务信息
     * @param taskDir 任务目录
     * @param originalFileName 原始文件名
     * @param inputFile 输入文件路径
     * @return 包含几何数据的GeometryData结构体
     */
    static GeometryData getGeometryData(const struct TaskInfo& task, 
                                       const std::string& taskDir, 
                                       const std::string& originalFileName, 
                                       const std::string& inputFile);


    /**
     * 使用 ofakeg 程序处理 ORCA 输出文件
     * @param orcaLogPath ORCA 日志文件路径
     * @param outputDir 输出目录
     * @return 处理成功返回true
     */
    static bool processOrcaLogWithOfakeg(const std::string& orcaLogPath, const std::string& outputDir);

private:
    /**
     * 解析几何结构块
     * @param lines 文件内容行
     * @param startLine 几何结构块开始的行号（"Standard orientation:" 或 "Input orientation:"）
     * @param coordinates 输出参数，存储解析出的坐标行
     * @return 解析成功返回true
     */
    static bool parseGeometryBlock(const std::vector<std::string>& lines,
                                   size_t startLine,
                                   std::vector<std::string>& coordinates);

    /**
     * 从文件中查找并解析电荷和自旋多重度
     * @param lines 文件内容行
     * @return 包含电荷和自旋的pair，如果找不到则返回{0, 1}
     */
    static std::pair<int, int> findChargeMultiplicity(const std::vector<std::string>& lines);
};

#endif // GEOMETRY_PROCESSOR_H 