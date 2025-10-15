#ifndef STRING_UTILS_H
#define STRING_UTILS_H

#include <string>
#include <vector>
#include <regex>

class StringUtils {
public:
    /**
     * 分割字符串
     * @param str 要分割的字符串
     * @param delimiter 分隔符
     * @return 分割后的字符串向量
     */
    static std::vector<std::string> split(const std::string& str, char delimiter);
    
    /**
     * 连接字符串向量
     * @param strings 要连接的字符串向量
     * @param delimiter 分隔符
     * @return 连接后的字符串
     */
    static std::string join(const std::vector<std::string>& strings, const std::string& delimiter);
    
    /**
     * 去除字符串前后的空白字符
     * @param str 输入字符串
     * @return 处理后的字符串
     */
    static std::string strip(const std::string& str);
    
    /**
     * 去除字符串前后的空白字符 (strip的别名)
     * @param str 输入字符串
     * @return 处理后的字符串
     */
    static std::string trim(const std::string& str);
    
    /**
     * 检查字符串是否以指定前缀开始
     * @param str 要检查的字符串
     * @param prefix 前缀
     * @return 如果字符串以prefix开始则返回true
     */
    static bool startsWith(const std::string& str, const std::string& prefix);
    
    /**
     * 检查字符串是否以指定后缀结束
     * @param str 要检查的字符串
     * @param suffix 后缀
     * @return 如果字符串以suffix结束则返回true
     */
    static bool endsWith(const std::string& str, const std::string& suffix);
    
    /**
     * 替换字符串中所有出现的子串
     * @param str 输入字符串
     * @param from 要替换的子串
     * @param to 替换为的子串
     * @return 替换后的字符串
     */
    static std::string replace(const std::string& str, const std::string& from, const std::string& to);
    
    /**
     * 使用正则表达式查找所有匹配项
     * @param str 输入字符串
     * @param pattern 正则表达式模式
     * @return 匹配的子串向量
     */
    static std::vector<std::string> findAllMatches(const std::string& str, const std::string& pattern);
    
    /**
     * 对JSON字符串进行转义处理
     * @param str 输入字符串
     * @return 转义后的字符串，适合在JSON中使用
     */
    static std::string escapeJson(const std::string& str);
};

#endif // STRING_UTILS_H
