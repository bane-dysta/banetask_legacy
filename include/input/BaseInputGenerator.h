#ifndef BASE_INPUT_GENERATOR_H
#define BASE_INPUT_GENERATOR_H

#include <string>
#include <map>
#include "core/TaskInfo.h"
#include "core/GeometryProcessor.h"

/**
 * @class BaseInputGenerator
 * @brief 输入文件生成器的基类
 * 
 * 提供所有输入文件生成器共同的功能，避免代码重复
 */
class BaseInputGenerator {
public:
    /**
     * 应用modValues中的修改到电荷和自旋多重度
     * @param modValues 修改值映射表
     * @param originalCharge 原始电荷
     * @param originalSpin 原始自旋多重度
     * @param finalCharge 输出参数，最终电荷
     * @param finalSpin 输出参数，最终自旋多重度
     * @return 如果发生了修改则返回true
     */
    static bool applyModValues(
        const std::map<std::string, std::string>& modValues,
        int originalCharge,
        int originalSpin,
        int& finalCharge,
        int& finalSpin
    );

    /**
     * 替换模板中的参数标记（通用工具方法）
     * @param templateContent 模板内容
     * @param params 参数映射表
     * @param xyzFile XYZ文件路径
     * @param charge 电荷
     * @param multiplicity 自旋多重度
     * @param geomData 几何数据（可选，用于[geom]占位符）
     * @return 替换后的内容
     */
    static std::string replaceParameters(
        const std::string& templateContent,
        const std::map<std::string, std::string>& params,
        const std::string& xyzFile,
        int charge,
        int multiplicity,
        const GeometryData* geomData = nullptr
    );

protected:
    /**
     * 解析默认参数字符串
     * @param defaultSection 包含默认参数的字符串
     * @param defaultParams 用于存储解析结果的参数映射
     */
    static void parseDefaultParams(const std::string& defaultSection, 
                                 std::map<std::string, std::string>& defaultParams);
    
    /**
     * 解析关键词字符串，提取参数（通用版本）
     * @param keywords 关键词字符串
     * @return 参数映射表
     */
    static std::map<std::string, std::string> parseKeywords(const std::string& keywords);
    
    /**
     * 创建XYZ格式的几何文件（通用版本）
     * @param geomData 几何数据
     * @param outputDir 输出目录
     * @param baseName 文件基本名
     * @param comment 注释行内容（可选）
     * @return XYZ文件路径
     */
    static std::string createXyzFile(
        const GeometryData& geomData,
        const std::string& outputDir,
        const std::string& baseName,
        const std::string& comment = ""
    );
    
    /**
     * 加载模板文件（通用版本）
     * @param jobType 任务类型
     * @param templatesDir 模板目录
     * @param templateContent 输出参数，存储模板内容
     * @param defaultParams 输出参数，存储默认参数
     * @param suffix 模板文件后缀（默认为"inp"）
     * @return 成功返回true，失败返回false
     */
    static bool loadTemplate(
        const std::string& jobType, 
        const std::string& templatesDir,
        std::string& templateContent,
        std::map<std::string, std::string>& defaultParams,
        const std::string& suffix = "inp"
    );
    
};

#endif // BASE_INPUT_GENERATOR_H
