#ifndef SCRIPTINPUTGENERATOR_H
#define SCRIPTINPUTGENERATOR_H

#include "input/BaseInputGenerator.h"
#include "core/TaskInfo.h"
#include "core/GeometryProcessor.h"
#include <string>
#include <map>

/**
 * Script输入文件生成器
 * 处理 %program script 类型的任务
 */
class ScriptInputGenerator {
public:
    /**
     * 创建脚本文件
     * @param task 任务信息
     * @param geomData 几何数据
     * @param outputDir 输出目录
     * @param originalFileName 原始文件名
     * @param originName 源文件名（用于占位符替换）
     * @param defines 变量定义
     * @param config 配置参数
     * @return 是否成功
     */
    static bool createScript(
        const TaskInfo& task,
        const GeometryData& geomData,
        const std::string& outputDir,
        const std::string& originalFileName,
        const std::string& originName,
        const std::map<std::string, std::string>& defines,
        const std::map<std::string, std::string>& config
    );

private:
    /**
     * 记录脚本任务路径信息到 .other_task 文件
     * @param taskPath 任务路径
     */
    static void recordScriptTaskPath(const std::string& taskPath);
};

#endif // SCRIPTINPUTGENERATOR_H
