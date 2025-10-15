#ifndef ENV_UTILS_H
#define ENV_UTILS_H

#include <string>
#include <map>
#include <vector>

/**
 * 环境变量工具类
 * 提供获取、设置和检查环境变量的静态方法
 */
class EnvUtils {
public:
    /**
     * 获取环境变量值
     * @param name 环境变量名
     * @param defaultValue 默认值，如果环境变量不存在则返回此值
     * @return 环境变量的值或默认值
     */
    static std::string get(const std::string& name, const std::string& defaultValue = "");
    
    /**
     * 设置环境变量
     * @param name 环境变量名
     * @param value 要设置的值
     * @param overwrite 是否覆盖已存在的值
     * @return 是否设置成功
     */
    static bool set(const std::string& name, const std::string& value, bool overwrite = true);
    
    /**
     * 检查环境变量是否存在
     * @param name 环境变量名
     * @return 如果环境变量存在则返回true
     */
    static bool exists(const std::string& name);
    
    /**
     * 从配置文件和环境变量加载配置
     * 按优先级顺序：环境变量 > 配置文件 > 默认值
     * @param configMap 配置文件中的键值对
     * @param envPrefix 环境变量前缀，例如"BANETASK_"
     * @param defaultValues 默认值映射
     * @return 合并后的配置映射
     */
    static std::map<std::string, std::string> loadConfig(
        const std::map<std::string, std::string>& configMap,
        const std::string& envPrefix,
        const std::map<std::string, std::string>& defaultValues
    );
    
    /**
     * 获取包含指定前缀的所有环境变量
     * @param prefix 环境变量前缀，例如"BANETASK_"
     * @return 匹配的环境变量映射（不含前缀的变量名和值）
     */
    static std::map<std::string, std::string> getWithPrefix(const std::string& prefix);
    
    /**
     * 获取程序可执行文件所在目录
     * @return 程序可执行文件的目录路径
     */
    static std::string getExecutableDir();
    
    /**
     * 获取HOME目录
     * @return 当前用户的HOME目录
     */
    static std::string getHomeDir();
    
    /**
     * 获取临时目录
     * @return 系统临时目录路径
     */
    static std::string getTempDir();
    
    /**
     * 展开字符串中的环境变量
     * @param value 包含环境变量的字符串（如：$HOME/path）
     * @return 展开环境变量后的字符串
     */
    static std::string expandVariables(const std::string& value);
};

#endif // ENV_UTILS_H 