#ifndef OTHER_INPUT_GENERATOR_H
#define OTHER_INPUT_GENERATOR_H

#include <string>
#include <map>
#include <vector>
#include "core/TaskInfo.h"
#include "core/GeometryProcessor.h"
#include "input/BaseInputGenerator.h"

/**
 * @class OtherInputGenerator
 * @brief 生成其他程序输入文件的工具类
 * 
 * 此类用于生成其他量子化学计算软件的输入文件
 * 它基于模板文件和任务信息生成适合的输入格式
 * 支持通过bt文件头define yaml字段中的TEMPLATE_DIR覆盖模板路径
 */
class OtherInputGenerator : public BaseInputGenerator {
public:
    /**
     * 生成其他程序输入文件
     * @param task 任务信息
     * @param geomData 几何数据
     * @param outputDir 输出目录
     * @param originalFileName 原始文件名
     * @param templatesDir 模板目录路径
     * @param defines 来自bt文件的define变量映射
     * @param config 配置映射
     * @return 成功返回true，失败返回false
     */
    static bool createInput(
        const TaskInfo& task,
        const GeometryData& geomData,
        const std::string& outputDir,
        const std::string& originalFileName,
        const std::string& templatesDir,
        const std::map<std::string, std::string>& defines = {},
        const std::map<std::string, std::string>& config = {}
    );

private:
    /**
     * 确定实际使用的模板目录路径
     * 优先级：defines中的TEMPLATE_DIR > 配置的templatesDir > 默认路径
     * @param templatesDir 配置的模板目录
     * @param defines 来自bt文件的define变量映射
     * @param config 配置映射
     * @return 实际使用的模板目录路径
     */
    static std::string resolveTemplateDir(
        const std::string& templatesDir,
        const std::map<std::string, std::string>& defines,
        const std::map<std::string, std::string>& config = {}
    );

    /**
     * 记录其他程序任务路径到特定文件
     * @param taskPath 任务路径
     * @param params 任务参数映射（包含用户定义和默认参数）
     */
    static void recordOtherTaskPath(const std::string& taskPath, const std::map<std::string, std::string>& params);
};

#endif // OTHER_INPUT_GENERATOR_H 