#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <regex>
#include <yaml-cpp/yaml.h>
#ifndef __has_include
#  define __has_include(x) 0
#endif

#if __has_include(<filesystem>)
#  include <filesystem>
namespace fs = std::filesystem;
#elif __has_include(<experimental/filesystem>)
#  include <experimental/filesystem>
namespace fs = std::experimental::filesystem;
#else
#  error "No filesystem support: need <filesystem> or <experimental/filesystem>"
#endif

// 工具函数：分割字符串
std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;
    while (std::getline(ss, token, delimiter)) {
        tokens.push_back(token);
    }
    return tokens;
}

// 工具函数：替换字符串
std::string replace_all(std::string str, const std::string& from, const std::string& to) {
    size_t pos = 0;
    while ((pos = str.find(from, pos)) != std::string::npos) {
        str.replace(pos, from.length(), to);
        pos += to.length();
    }
    return str;
}

// 工具函数：通配符转正则表达式
std::string wildcard_to_regex(const std::string& pattern) {
    std::string regex_pattern = pattern;
    regex_pattern = replace_all(regex_pattern, "[]", ".*");
    regex_pattern = replace_all(regex_pattern, "*", ".*");
    return "^" + regex_pattern + "$";
}

// 获取YAML文件路径
std::string get_yaml_file(const std::string& file) {
    if (!file.empty()) {
        return file;
    }
    const char* env_file = std::getenv("BANEVAR_YAMLFILE");
    if (env_file && strlen(env_file) > 0) {
        return env_file;
    }
    std::cerr << "错误: 未指定文件路径，请使用 --file 参数或设置 $BANEVAR_YAMLFILE 环境变量" << std::endl;
    exit(1);
}

// 处理.bt文件，提取YAML头部
std::string process_bt_file(const std::string& file, bool& is_temp) {
    is_temp = false;
    if (file.size() < 3 || file.substr(file.size() - 3) != ".bt") {
        return file;
    }
    
    std::string temp_file = "/tmp/var_bt_" + std::to_string(time(nullptr)) + ".yaml";
    std::ifstream input(file);
    if (!input.is_open()) {
        std::cerr << "错误: 无法打开.bt文件: " << file << std::endl;
        exit(1);
    }
    
    std::ofstream output(temp_file);
    std::string line;
    while (std::getline(input, line)) {
        std::string trimmed = line;
        trimmed.erase(0, trimmed.find_first_not_of(" \t"));
        if (!trimmed.empty() && trimmed[0] == '$') {
            break;
        }
        output << line << std::endl;
    }
    input.close();
    output.close();
    is_temp = true;
    return temp_file;
}

// 将修改后的YAML内容写回.bt文件
void write_bt_file(const std::string& file, const YAML::Node& updated_yaml) {
    std::ifstream input(file);
    if (!input.is_open()) {
        std::cerr << "错误: 无法打开.bt文件: " << file << std::endl;
        exit(1);
    }
    
    std::vector<std::string> before_yaml;
    std::vector<std::string> after_dollar;
    std::string line;
    bool found_dollar = false;
    
    while (std::getline(input, line)) {
        if (!found_dollar) {
            std::string trimmed = line;
            trimmed.erase(0, trimmed.find_first_not_of(" \t"));
            if (!trimmed.empty() && trimmed[0] == '$') {
                found_dollar = true;
                after_dollar.push_back(line);
            } else {
                before_yaml.push_back(line);
            }
        } else {
            after_dollar.push_back(line);
        }
    }
    input.close();
    
    size_t yaml_start = before_yaml.size();
    for (size_t i = 0; i < before_yaml.size(); ++i) {
        std::string trimmed = before_yaml[i];
        trimmed.erase(0, trimmed.find_first_not_of(" \t"));
        if (!trimmed.empty() && trimmed[0] != '#' && trimmed.find(':') != std::string::npos) {
            yaml_start = i;
            break;
        }
    }
    
    std::ofstream output(file);
    for (size_t i = 0; i < yaml_start; ++i) {
        output << before_yaml[i] << std::endl;
    }
    
    std::stringstream yaml_stream;
    yaml_stream << updated_yaml;
    std::string yaml_line;
    while (std::getline(yaml_stream, yaml_line)) {
        output << yaml_line << std::endl;
    }
    
    for (const auto& line : after_dollar) {
        output << line << std::endl;
    }
    output.close();
}

// 确保YAML文件存在
void ensure_yaml_file(const std::string& file) {
    if (!fs::exists(file)) {
        fs::create_directories(fs::path(file).parent_path());
        std::ofstream out(file);
        out << "{}" << std::endl;
        out.close();
    }
}

// 解析键路径（处理region:key格式）
std::vector<std::string> parse_key_path(const std::string& key) {
    std::string processed_key = replace_all(key, ":", ".");
    return split(processed_key, '.');
}

// 递归提取所有键值对（扁平化）
void extract_all_kvs(const YAML::Node& node, const std::string& prefix, 
                     std::map<std::string, std::string>& kvs) {
    if (node.IsMap()) {
        for (auto it = node.begin(); it != node.end(); ++it) {
            std::string key = it->first.as<std::string>();
            std::string full_key = prefix.empty() ? key : prefix + ":" + key;
            
            if (it->second.IsScalar()) {
                kvs[full_key] = it->second.as<std::string>();
            } else if (it->second.IsMap()) {
                extract_all_kvs(it->second, full_key, kvs);
            }
        }
    } else if (node.IsScalar()) {
        kvs[prefix] = node.as<std::string>();
    }
}

// 从键值对重建YAML节点
YAML::Node rebuild_yaml_from_kvs(const std::map<std::string, std::string>& kvs) {
    YAML::Node root(YAML::NodeType::Map);
    
    for (const auto& kv : kvs) {
        auto path = parse_key_path(kv.first);
        if (path.empty()) continue;
        
        if (path.size() == 1) {
            root[path[0]] = kv.second;
        } else if (path.size() == 2) {
            if (!root[path[0]].IsDefined()) {
                root[path[0]] = YAML::Node(YAML::NodeType::Map);
            }
            root[path[0]][path[1]] = kv.second;
        } else if (path.size() == 3) {
            if (!root[path[0]].IsDefined()) {
                root[path[0]] = YAML::Node(YAML::NodeType::Map);
            }
            if (!root[path[0]][path[1]].IsDefined()) {
                root[path[0]][path[1]] = YAML::Node(YAML::NodeType::Map);
            }
            root[path[0]][path[1]][path[2]] = kv.second;
        } else if (path.size() == 4) {
            if (!root[path[0]].IsDefined()) {
                root[path[0]] = YAML::Node(YAML::NodeType::Map);
            }
            if (!root[path[0]][path[1]].IsDefined()) {
                root[path[0]][path[1]] = YAML::Node(YAML::NodeType::Map);
            }
            if (!root[path[0]][path[1]][path[2]].IsDefined()) {
                root[path[0]][path[1]][path[2]] = YAML::Node(YAML::NodeType::Map);
            }
            root[path[0]][path[1]][path[2]][path[3]] = kv.second;
        } else {
            std::cerr << "错误: 路径深度 " << path.size() << " 超过支持的最大深度4: " << kv.first << std::endl;
        }
    }
    return root;
}

// 执行命令并获取输出
std::string exec_command(const std::string& cmd) {
    std::array<char, 128> buffer;
    std::string result;
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) {
        std::cerr << "错误: 命令执行失败: " << cmd << std::endl;
        exit(1);
    }
    while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
        result += buffer.data();
    }
    int status = pclose(pipe);
    if (status != 0) {
        std::cerr << "错误: 命令执行失败: " << cmd << std::endl;
        exit(1);
    }
    if (!result.empty() && result.back() == '\n') {
        result.pop_back();
    }
    return result;
}

// 写入变量
void write_var(const std::vector<std::string>& args) {
    std::string key, value, exec_cmd, file;
    
    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--value" && i + 1 < args.size()) {
            value = args[++i];
        } else if (args[i] == "--exec" && i + 1 < args.size()) {
            exec_cmd = args[++i];
        } else if ((args[i] == "--file" || args[i] == "-f") && i + 1 < args.size()) {
            file = args[++i];
        } else if (key.empty()) {
            key = args[i];
        }
    }
    
    if (key.empty()) {
        std::cerr << "错误: 缺少变量名" << std::endl;
        exit(1);
    }
    
    file = get_yaml_file(file);
    bool is_bt_file = (file.size() >= 3 && file.substr(file.size() - 3) == ".bt");
    
    if (!is_bt_file) {
        ensure_yaml_file(file);
    } else if (!fs::exists(file)) {
        std::cerr << "错误: 文件不存在: " << file << std::endl;
        exit(1);
    }
    
    if (!exec_cmd.empty()) {
        value = exec_command(exec_cmd);
    }
    
    if (value.empty()) {
        std::cerr << "错误: 缺少值（--value 或 --exec）" << std::endl;
        exit(1);
    }
    
    YAML::Node root;
    if (is_bt_file) {
        bool is_temp = false;
        std::string actual_file = process_bt_file(file, is_temp);
        root = YAML::LoadFile(actual_file);
        if (is_temp) fs::remove(actual_file);
    } else {
        root = YAML::LoadFile(file);
    }
    
    std::map<std::string, std::string> all_kvs;
    extract_all_kvs(root, "", all_kvs);
    
    // Convert dots to colons for consistency (support both formats)
    std::string lookup_key = replace_all(key, ".", ":");
    
    if (all_kvs.find(lookup_key) != all_kvs.end()) {
        std::cerr << "警告: 变量 '" << key << "' 已存在，将被覆盖" << std::endl;
    }
    
    all_kvs[lookup_key] = value;
    YAML::Node new_root = rebuild_yaml_from_kvs(all_kvs);
    
    if (is_bt_file) {
        write_bt_file(file, new_root);
    } else {
        std::ofstream out(file);
        out << new_root;
        out.close();
    }
    
    std::cout << "已保存: " << lookup_key << " = " << value << std::endl;
}

// 读取变量
void read_var(const std::vector<std::string>& args) {
    std::string key, file;
    
    for (size_t i = 0; i < args.size(); ++i) {
        if ((args[i] == "--file" || args[i] == "-f") && i + 1 < args.size()) {
            file = args[++i];
        } else if (key.empty()) {
            key = args[i];
        }
    }
    
    if (key.empty()) {
        std::cerr << "错误: 缺少变量名" << std::endl;
        exit(1);
    }
    
    file = get_yaml_file(file);
    bool is_temp = false;
    std::string actual_file = process_bt_file(file, is_temp);
    
    if (!fs::exists(actual_file)) {
        std::cerr << "错误: 文件不存在: " << file << std::endl;
        if (is_temp) fs::remove(actual_file);
        exit(1);
    }
    
    YAML::Node root = YAML::LoadFile(actual_file);
    if (is_temp) fs::remove(actual_file);
    
    std::map<std::string, std::string> all_kvs;
    extract_all_kvs(root, "", all_kvs);
    
    // Convert dots to colons for lookup (support both formats)
    std::string lookup_key = replace_all(key, ".", ":");
    
    if (all_kvs.find(lookup_key) == all_kvs.end()) {
        std::cerr << "错误: 变量不存在: " << key << std::endl;
        exit(1);
    }
    
    std::cout << all_kvs[lookup_key] << std::endl;
}

// 读取变量并删除（take）
void take_var(const std::vector<std::string>& args) {
    std::string key, file;
    
    for (size_t i = 0; i < args.size(); ++i) {
        if ((args[i] == "--file" || args[i] == "-f") && i + 1 < args.size()) {
            file = args[++i];
        } else if (key.empty()) {
            key = args[i];
        }
    }
    
    if (key.empty()) {
        std::cerr << "错误: 缺少变量名" << std::endl;
        exit(1);
    }
    
    file = get_yaml_file(file);
    bool is_bt_file = (file.size() >= 3 && file.substr(file.size() - 3) == ".bt");
    
    YAML::Node root;
    if (is_bt_file) {
        bool is_temp = false;
        std::string actual_file = process_bt_file(file, is_temp);
        root = YAML::LoadFile(actual_file);
        if (is_temp) fs::remove(actual_file);
    } else {
        if (!fs::exists(file)) {
            std::cerr << "错误: 文件不存在: " << file << std::endl;
            exit(1);
        }
        root = YAML::LoadFile(file);
    }
    
    std::map<std::string, std::string> all_kvs;
    extract_all_kvs(root, "", all_kvs);
    
    // Convert dots to colons for lookup (support both formats)
    std::string lookup_key = replace_all(key, ".", ":");
    
    if (all_kvs.find(lookup_key) == all_kvs.end()) {
        std::cerr << "错误: 变量不存在: " << key << std::endl;
        exit(1);
    }
    
    std::cout << all_kvs[lookup_key] << std::endl;
    
    all_kvs.erase(lookup_key);
    YAML::Node new_root = rebuild_yaml_from_kvs(all_kvs);
    
    if (is_bt_file) {
        write_bt_file(file, new_root);
    } else {
        std::ofstream out(file);
        out << new_root;
        out.close();
    }
}

// 列出所有变量
void list_vars(const std::vector<std::string>& args) {
    std::string file;
    
    for (size_t i = 0; i < args.size(); ++i) {
        if ((args[i] == "--file" || args[i] == "-f") && i + 1 < args.size()) {
            file = args[++i];
        }
    }
    
    file = get_yaml_file(file);
    bool is_temp = false;
    std::string actual_file = process_bt_file(file, is_temp);
    
    if (!fs::exists(actual_file)) {
        std::cerr << "错误: 文件不存在: " << file << std::endl;
        if (is_temp) fs::remove(actual_file);
        exit(1);
    }
    
    YAML::Node root = YAML::LoadFile(actual_file);
    if (is_temp) fs::remove(actual_file);
    
    std::map<std::string, std::string> all_kvs;
    extract_all_kvs(root, "", all_kvs);
    
    for (const auto& kv : all_kvs) {
        std::cout << kv.first << "=" << kv.second << std::endl;
    }
}

// 查询变量（支持通配符）
void grep_vars(const std::vector<std::string>& args) {
    std::string pattern, value_pattern, file;
    
    for (size_t i = 0; i < args.size(); ++i) {
        if ((args[i] == "--file" || args[i] == "-f") && i + 1 < args.size()) {
            file = args[++i];
        } else if (args[i] == "--value" && i + 1 < args.size()) {
            value_pattern = args[++i];
        } else if (pattern.empty()) {
            pattern = args[i];
        }
    }
    
    if (pattern.empty()) {
        std::cerr << "错误: 缺少查询模式" << std::endl;
        exit(1);
    }
    
    file = get_yaml_file(file);
    bool is_temp = false;
    std::string actual_file = process_bt_file(file, is_temp);
    
    if (!fs::exists(actual_file)) {
        std::cerr << "错误: 文件不存在: " << file << std::endl;
        if (is_temp) fs::remove(actual_file);
        exit(1);
    }
    
    YAML::Node root = YAML::LoadFile(actual_file);
    if (is_temp) fs::remove(actual_file);
    
    std::map<std::string, std::string> all_kvs;
    extract_all_kvs(root, "", all_kvs);
    
    std::regex key_re(wildcard_to_regex(pattern));
    std::regex value_re;
    bool has_value_pattern = !value_pattern.empty();
    if (has_value_pattern) {
        value_re = std::regex(wildcard_to_regex(value_pattern));
    }
    
    bool found = false;
    for (const auto& kv : all_kvs) {
        if (!std::regex_match(kv.first, key_re)) {
            continue;
        }
        if (has_value_pattern && !std::regex_match(kv.second, value_re)) {
            continue;
        }
        std::cout << kv.first << "=" << kv.second << std::endl;
        found = true;
    }
    
    if (!found) {
        std::cerr << "没有找到匹配的变量" << std::endl;
    }
}

// 导出region模式的CSV
void export_region_csv(const std::string& file, const std::string& output, const std::string& pattern) {
    YAML::Node root = YAML::LoadFile(file);
    
    std::vector<std::string> regions;
    std::vector<std::string> all_fields;
    std::map<std::string, std::map<std::string, std::string>> data;
    
    for (auto it = root.begin(); it != root.end(); ++it) {
        std::string region = it->first.as<std::string>();
        
        if (!pattern.empty()) {
            std::regex re(wildcard_to_regex(pattern));
            if (!std::regex_match(region, re)) {
                continue;
            }
        }
        
        regions.push_back(region);
        
        if (it->second.IsMap()) {
            for (auto field_it = it->second.begin(); field_it != it->second.end(); ++field_it) {
                std::string field = field_it->first.as<std::string>();
                if (std::find(all_fields.begin(), all_fields.end(), field) == all_fields.end()) {
                    all_fields.push_back(field);
                }
                if (field_it->second.IsScalar()) {
                    data[region][field] = field_it->second.as<std::string>();
                }
            }
        }
    }
    
    if (regions.empty()) {
        std::cerr << "没有找到匹配的region" << std::endl;
        return;
    }
    
    std::ofstream csv_file(output);
    csv_file << "Region";
    for (const auto& field : all_fields) {
        csv_file << "," << field;
    }
    csv_file << std::endl;
    
    std::cout << "导出的数据表格：" << std::endl;
    std::cout << "Region";
    for (const auto& field : all_fields) {
        std::cout << "\t" << field;
    }
    std::cout << std::endl;
    
    for (const auto& region : regions) {
        csv_file << region;
        std::cout << region;
        for (const auto& field : all_fields) {
            std::string value = data[region].count(field) ? data[region][field] : "";
            csv_file << "," << value;
            std::cout << "\t" << value;
        }
        csv_file << std::endl;
        std::cout << std::endl;
    }
    csv_file.close();
}

// 导出normal模式的CSV
void export_normal_csv(const std::string& file, const std::string& output, const std::string& pattern) {
    YAML::Node root = YAML::LoadFile(file);
    std::vector<std::pair<std::string, std::string>> vars;
    
    for (auto it = root.begin(); it != root.end(); ++it) {
        std::string key = it->first.as<std::string>();
        if (it->second.IsScalar()) {
            if (!pattern.empty()) {
                std::regex re(wildcard_to_regex(pattern));
                if (!std::regex_match(key, re)) {
                    continue;
                }
            }
            vars.push_back({key, it->second.as<std::string>()});
        }
    }
    
    if (vars.empty()) {
        std::cerr << "没有找到匹配的普通变量" << std::endl;
        return;
    }
    
    std::ofstream csv_file(output);
    csv_file << "Variable,Value" << std::endl;
    std::cout << "导出的数据表格：" << std::endl;
    std::cout << "Variable\tValue" << std::endl;
    
    for (const auto& pair : vars) {
        csv_file << pair.first << "," << pair.second << std::endl;
        std::cout << pair.first << "\t" << pair.second << std::endl;
    }
    csv_file.close();
}

// CSV导出功能
void csv_export(const std::vector<std::string>& args) {
    std::string file, output, pattern, mode;
    
    for (size_t i = 0; i < args.size(); ++i) {
        if ((args[i] == "--file" || args[i] == "-f") && i + 1 < args.size()) {
            file = args[++i];
        } else if ((args[i] == "--output" || args[i] == "-o") && i + 1 < args.size()) {
            output = args[++i];
        } else if (args[i] == "--region" || args[i] == "-r") {
            mode = "region";
            if (i + 1 < args.size() && args[i + 1][0] != '-') {
                pattern = args[++i];
            }
        } else if (args[i] == "--normal" || args[i] == "-n") {
            mode = "normal";
            if (i + 1 < args.size() && args[i + 1][0] != '-') {
                pattern = args[++i];
            }
        }
    }
    
    if (mode.empty()) {
        std::cerr << "错误: 必须指定 --region 或 --normal 模式" << std::endl;
        exit(1);
    }
    
    file = get_yaml_file(file);
    std::string original_file = file;
    bool is_temp = false;
    std::string actual_file = process_bt_file(file, is_temp);
    
    if (!fs::exists(actual_file)) {
        std::cerr << "错误: 文件不存在: " << file << std::endl;
        if (is_temp) fs::remove(actual_file);
        exit(1);
    }
    
    if (output.empty()) {
        std::time_t now = std::time(nullptr);
        char timestamp[32];
        std::strftime(timestamp, sizeof(timestamp), "%Y%m%d_%H%M%S", std::localtime(&now));
        std::string base_name = fs::path(original_file).stem().string();
        output = base_name + "_" + mode + "_" + timestamp + ".csv";
    }
    
    if (mode == "region") {
        export_region_csv(actual_file, output, pattern);
    } else {
        export_normal_csv(actual_file, output, pattern);
    }
    
    if (is_temp) fs::remove(actual_file);
    std::cout << std::endl << "CSV已保存到: " << output << std::endl;
}

// 显示帮助信息
void show_help() {
    std::cout << R"(YAML变量管理工具 var (C++版本)

用法:
  var write <key> --value <value> [--file <file>]
      写入值到YAML文件
      
  var write <key> --exec <command> [--file <file>]
      执行命令并将结果作为值写入
      
  var read <key> [--file <file>]
      读取变量值
      
  var take <key> [--file <file>]
      读取变量值并将其从文件中删除
      
  var list [--file <file>]
      列出所有变量（格式: key=value）
      
  var grep <pattern> [--value <value_pattern>] [--file <file>]
      查询匹配的变量（支持通配符，用[]代替*）
      支持键值对匹配，使用 --value 指定值模式
      
  var csv --region [pattern] [--file <file>] [--output <o>]
      导出region模式的CSV（region为行，字段为列）
      
  var csv --normal [pattern] [--file <file>] [--output <o>]
      导出普通变量的CSV（变量名和值的两列表格）

选项:
  --file, -f    指定YAML文件路径
  --output, -o  指定输出CSV文件路径
  --value       指定要写入的值（write命令）或值匹配模式（grep命令）
  --exec        指定要执行的命令
  --region, -r  导出region模式CSV（可选接模式参数）
  --normal, -n  导出普通变量CSV（可选接模式参数）

环境变量:
  BANEVAR_YAMLFILE    默认的YAML文件路径

.bt文件支持:
  当指定.bt文件时，会自动提取YAML头部（第一个$之前的部分）进行处理
  支持读取、写入和修改操作，会保持文件原有结构（shebang、注释、$之后的内容）

示例:
  var write a --value 1 --file ../var.yaml
  var write a --exec "echo 1 + 1 | bc" --file ../var.yaml
  var write region1:a --value 1 --file ../var.yaml
  var read a --file ../var.yaml
  var take a --file ../var.yaml
  var list --file ../var.yaml
  var grep a[] --file ../var.yaml
  var grep region[]:a[] --file ../var.yaml
  var grep ISC_properties[]:T[]:needs_kisc_calculation --value true --file soc.yaml
  
  # .bt文件示例
  var read "define:func" --file SO4_TM.bt
  var write "define:func" --value B3LYP --file SO4_TM.bt
  var list --file SO4_TM.bt
  var take "define:func" --file SO4_TM.bt
  
  # CSV导出示例
  var csv --region --file var.yaml
  var csv --region rodft_0[] --file var.yaml
  var csv --normal --file var.yaml
  var csv --normal var[] --file var.yaml --output result.csv
)" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        show_help();
        return 0;
    }
    
    std::string command = argv[1];
    std::vector<std::string> args;
    for (int i = 2; i < argc; ++i) {
        args.push_back(argv[i]);
    }
    
    try {
        if (command == "write") {
            write_var(args);
        } else if (command == "read") {
            read_var(args);
        } else if (command == "take") {
            take_var(args);
        } else if (command == "list") {
            list_vars(args);
        } else if (command == "grep") {
            grep_vars(args);
        } else if (command == "csv") {
            csv_export(args);
        } else if (command == "help" || command == "--help" || command == "-h") {
            show_help();
        } else {
            std::cerr << "错误: 未知命令 '" << command << "'" << std::endl;
            std::cerr << "使用 'var help' 查看帮助信息" << std::endl;
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "错误: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}