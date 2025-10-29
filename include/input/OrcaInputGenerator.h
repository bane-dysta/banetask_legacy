#ifndef ORCA_INPUT_GENERATOR_H
#define ORCA_INPUT_GENERATOR_H

#include <string>
#include <vector>
#include "core/TaskInfo.h"
#include "core/GeometryProcessor.h"

/**
 * @class OrcaInputGenerator
 * @brief 生成ORCA输入文件的工具类
 * 
 * 此类用于生成ORCA量子化学计算软件的输入文件
 * 支持关键词展开、几何坐标处理和任务参数配置
 */
class OrcaInputGenerator {
public:
    /**
     * 生成ORCA输入文件
     * @param taskInfo 任务信息
     * @param geomData 几何数据
     * @param outputDir 输出目录
     * @param sourceBasename 源文件基础名称
     * @param useGuess 是否使用波函数初猜
     * @param guessTaskName 初猜任务名称
     * @return 成功返回true，失败返回false
     */
    static bool createInput(
        const TaskInfo& taskInfo,
        const GeometryData& geomData,
        const std::string& outputDir,
        const std::string& sourceBasename,
        bool useGuess = false,
        const std::string& guessTaskName = ""
    );

private:
    /**
     * 展开关键词集合（支持 {option1,option2,option3} 格式）
     * @param keywords 原始关键词字符串
     * @return 展开后的关键词列表
     */
    static std::vector<std::string> expandKeywordSets(const std::string& keywords);
    
    /**
     * 获取关键词标识符（用于文件命名）
     * @param originalKeywords 原始关键词
     * @param expandedKeywords 展开后的关键词列表
     * @return 标识符列表
     */
    static std::vector<std::string> getKeywordIdentifiers(
        const std::string& originalKeywords, 
        const std::vector<std::string>& expandedKeywords
    );
    
    /**
     * 检查并确保ORCA资源设定（%maxcore和%pal nprocs）
     * @param extraKeywords 额外关键词内容
     * @param nprocs 核数（输出参数）
     * @param maxcore 内存（输出参数）
     * @return 处理后的额外关键词内容
     */
    static std::string ensureOrcaResources(const std::string& extraKeywords, int& nprocs, int& maxcore);
    
    /**
     * 生成.other_task文件
     * @param outputDir 输出目录
     * @param nprocs 核数
     * @param maxcore 内存
     */
    static void createOtherTaskFile(const std::string& outputDir, int nprocs, int maxcore);
    
    /**
     * 读取ORCA配置文件
     * @return 配置键值对映射
     */
    static std::map<std::string, std::string> getOrcaConfig();
};

#endif // ORCA_INPUT_GENERATOR_H 