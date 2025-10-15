#ifndef ORCA_INPUT_GENERATOR_H
#define ORCA_INPUT_GENERATOR_H

#include <string>
#include <map>
#include <vector>
#include "core/TaskInfo.h"
#include "core/GeometryProcessor.h"
#include "input/BaseInputGenerator.h"

/**
 * @class OrcaInputGenerator
 * @brief 生成ORCA输入文件的工具类
 * 
 * 此类用于生成ORCA量子化学计算软件的输入文件
 * 它基于模板文件和任务信息生成适合ORCA的输入格式
 */
class OrcaInputGenerator : public BaseInputGenerator {
public:
    /**
     * 生成ORCA输入文件
     * @param task 任务信息
     * @param geomData 几何数据
     * @param outputDir 输出目录
     * @param originalFileName 原始文件名
     * @param templatesDir 模板目录路径
     * @return 成功返回true，失败返回false
     */
    static bool createInput(
        const TaskInfo& task,
        const GeometryData& geomData,
        const std::string& outputDir,
        const std::string& originalFileName,
        const std::string& templatesDir
    );

private:
    /**
     * 记录ORCA任务信息到配置文件
     * @param taskPath 任务路径
     * @param params 任务参数映射（包含用户定义和默认参数）
     */
    static void recordOrcaTaskPath(const std::string& taskPath, const std::map<std::string, std::string>& params);
};

#endif // ORCA_INPUT_GENERATOR_H 