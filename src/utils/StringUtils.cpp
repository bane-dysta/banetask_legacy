#include "utils/StringUtils.h"
#include <algorithm>
#include <sstream>
#include <iomanip>

std::vector<std::string> StringUtils::split(const std::string& str, char delimiter) {
    std::vector<std::string> result;
    std::stringstream ss(str);
    std::string item;
    
    while (std::getline(ss, item, delimiter)) {
        result.push_back(item);
    }
    
    return result;
    }
    
std::string StringUtils::join(const std::vector<std::string>& strings, const std::string& delimiter) {
    if (strings.empty()) return "";
    
    std::string result = strings[0];
    for (size_t i = 1; i < strings.size(); ++i) {
        result += delimiter + strings[i];
    }
    return result;
}

std::string StringUtils::strip(const std::string& str) {
    const auto strBegin = str.find_first_not_of(" \t\r\n");
    if (strBegin == std::string::npos) {
        return ""; // 如果字符串只包含空白字符，则返回空字符串
    }
    
    const auto strEnd = str.find_last_not_of(" \t\r\n");
    const auto strRange = strEnd - strBegin + 1;
    
    return str.substr(strBegin, strRange);
}

// trim作为strip的别名
std::string StringUtils::trim(const std::string& str) {
    return strip(str);
}

bool StringUtils::startsWith(const std::string& str, const std::string& prefix) {
    if (prefix.size() > str.size()) {
        return false;
    }
    return str.substr(0, prefix.size()) == prefix;
}

bool StringUtils::endsWith(const std::string& str, const std::string& suffix) {
    if (suffix.size() > str.size()) {
        return false;
    }
    return str.substr(str.size() - suffix.size()) == suffix;
}

std::string StringUtils::replace(const std::string& str, const std::string& from, const std::string& to) {
    std::string result = str;
    size_t start_pos = 0;
    
    while ((start_pos = result.find(from, start_pos)) != std::string::npos) {
        result.replace(start_pos, from.length(), to);
        start_pos += to.length();
    }
    
    return result;
}

std::vector<std::string> StringUtils::findAllMatches(const std::string& str, const std::string& pattern) {
    std::vector<std::string> matches;
    std::regex regex_pattern(pattern);
    
    auto words_begin = std::sregex_iterator(str.begin(), str.end(), regex_pattern);
    auto words_end = std::sregex_iterator();
    
    for (std::sregex_iterator i = words_begin; i != words_end; ++i) {
        std::smatch match = *i;
        if (match.size() > 1) {
            // 如果有分组，返回第一个捕获组
            matches.push_back(match[1].str());
        } else {
            // 否则返回整个匹配
            matches.push_back(match[0].str());
        }
    }
    
    return matches;
}

std::string StringUtils::escapeJson(const std::string& str) {
    std::ostringstream escaped;
    
    for (char c : str) {
        switch (c) {
            case '\"': escaped << "\\\""; break;
            case '\\': escaped << "\\\\"; break;
            case '\b': escaped << "\\b"; break;
            case '\f': escaped << "\\f"; break;
            case '\n': escaped << "\\n"; break;
            case '\r': escaped << "\\r"; break;
            case '\t': escaped << "\\t"; break;
            default:
                // 处理不可打印字符
                if (c < 32) {
                    // 使用\uXXXX格式
                    escaped << "\\u" 
                           << std::hex << std::setw(4) << std::setfill('0') 
                           << static_cast<int>(c);
                } else {
                    escaped << c;
                }
                break;
        }
    }
    
    return escaped.str();
}
