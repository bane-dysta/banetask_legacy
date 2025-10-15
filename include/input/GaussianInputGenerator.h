#ifndef GAUSSIAN_INPUT_GENERATOR_H
#define GAUSSIAN_INPUT_GENERATOR_H

#include <string>
#include <vector>
#include "core/TaskInfo.h"
#include "core/GeometryProcessor.h" // For GeometryData

/**
 * @class GaussianInputGenerator
 * @brief 负责生成高斯输入文件 (.gjf)
 */
class GaussianInputGenerator {
public:
    /**
     * 根据任务信息和几何数据生成高斯输入文件 (.gjf)
     * 如果关键词中包含扩展集 (如 {a,b,c})，会生成多个文件。
     *
     * @param taskInfo 包含任务指令和关键词的 TaskInfo 对象
     * @param geomData 包含坐标、电荷和自旋多重度的 GeometryData 对象
     * @param outputDir 文件输出目录
     * @param sourceBasename 源文件的基本名称（不含扩展名），用于构建输出文件名
     * @param useGuess 是否使用波函数初猜
     * @param guessTaskName 提供初猜的任务名称（当useGuess为true时使用）
     * @return 如果成功生成至少一个文件则返回 true，否则返回 false
     */
    static bool createGjf(const TaskInfo& taskInfo,
                          const GeometryData& geomData,
                          const std::string& outputDir,
                          const std::string& sourceBasename,
                          bool useGuess = false,
                          const std::string& guessTaskName = "");

private:
    /**
     * 扩展包含集合语法的关键词字符串。
     * 例如 "{opt,freq} b3lyp/6-31g*" 会扩展为
     * ["opt b3lyp/6-31g*", "freq b3lyp/6-31g*"]
     *
     * @param keywords 原始关键词字符串
     * @return 包含所有展开后关键词的向量
     */
    static std::vector<std::string> expandKeywordSets(const std::string& keywords);

     /**
      * 从扩展的关键词集中提取选项标识符，用于文件名。
      * 例如，从 {"opt b3lyp", "freq b3lyp"} 和原始 "{opt,freq} b3lyp"
      * 提取出 "opt" 和 "freq"。如果原始关键词不包含 {}，则返回空向量。
      *
      * @param originalKeywords 包含 {} 的原始关键词字符串
      * @param expandedKeywords expandKeywordSets 返回的展开后的关键词向量
      * @return 与 expandedKeywords 对应的选项标识符向量
      */
     static std::vector<std::string> getKeywordIdentifiers(const std::string& originalKeywords, const std::vector<std::string>& expandedKeywords);
};

#endif // GAUSSIAN_INPUT_GENERATOR_H 