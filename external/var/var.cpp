#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <algorithm>
#include <regex>
#include <yaml-cpp/yaml.h>

namespace fs = std::filesystem;

// 全局配置
std::string g_yaml_file;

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
    
    // 创建临时文件
    std::string temp_file = "/tmp/var_bt_" + std::to_string(time(nullptr)) + ".yaml";
    
    std::ifstream input(file);
    if (!input.is_open()) {
        std::cerr << "错误: 无法打开.bt文件: " << file << std::endl;
        exit(1);
    }
    
    std::ofstream output(temp_file);
    if (!output.is_open()) {
        std::cerr << "错误: 无法创建临时文件" << std::endl;
        exit(1);
    }
    
    // 提取YAML部分（从开始到第一个$之前）
    std::string line;
    while (std::getline(input, line)) {
        if (line.find('$') != std::string::npos && line.find("$\"") != std::string::npos) {
            break;
        }
        output << line << std::endl;
    }
    
    input.close();
    output.close();
    
    is_temp = true;
    return temp_file;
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

// 从YAML节点获取嵌套值
YAML::Node get_nested_value(const YAML::Node& node, const std::vector<std::string>& path) {
    YAML::Node current = node;
    for (const auto& key : path) {
        if (!current[key]) {
            return YAML::Node();
        }
        current = current[key];
    }
    return current;
}

// 设置YAML节点的嵌套值
void set_nested_value(YAML::Node& node, const std::vector<std::string>& path, const std::string& value) {
    YAML::Node current = node;
    for (size_t i = 0; i < path.size() - 1; ++i) {
        if (!current[path[i]]) {
            current[path[i]] = YAML::Node(YAML::NodeType::Map);
        }
        current = current[path[i]];
    }
    current[path.back()] = value;
}

// 删除嵌套值
void delete_nested_value(YAML::Node& node, const std::vector<std::string>& path) {
    if (path.empty()) return;
    
    if (path.size() == 1) {
        node.remove(path[0]);
        return;
    }
    
    YAML::Node current = node;
    for (size_t i = 0; i < path.size() - 1; ++i) {
        if (!current[path[i]]) {
            return;
        }
        current = current[path[i]];
    }
    current.remove(path.back());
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
    
    // 移除末尾的换行符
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
    
    // 检查是否尝试写入.bt文件
    if (file.size() >= 3 && file.substr(file.size() - 3) == ".bt") {
        std::cerr << "错误: 不能直接写入.bt文件。请编辑源.bt文件或导出到单独的YAML文件" << std::endl;
        exit(1);
    }
    
    ensure_yaml_file(file);
    
    // 如果指定了exec，执行命令获取值
    if (!exec_cmd.empty()) {
        value = exec_command(exec_cmd);
    }
    
    if (value.empty()) {
        std::cerr << "错误: 缺少值（--value 或 --exec）" << std::endl;
        exit(1);
    }
    
    // 加载YAML文件
    YAML::Node root = YAML::LoadFile(file);
    
    // 解析键路径
    auto path = parse_key_path(key);
    
    // 检查是否存在
    YAML::Node existing = get_nested_value(root, path);
    if (existing) {
        std::cerr << "警告: 变量 '" << key << "' 已存在，将被覆盖" << std::endl;
    }
    
    // 写入值
    set_nested_value(root, path, value);
    
    // 保存文件
    std::ofstream out(file);
    out << root;
    out.close();
    
    std::cout << "已保存: " << key << " = " << value << std::endl;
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
    
    // 加载YAML文件
    YAML::Node root = YAML::LoadFile(actual_file);
    
    // 解析键路径
    auto path = parse_key_path(key);
    YAML::Node result = get_nested_value(root, path);
    
    if (is_temp) fs::remove(actual_file);
    
    if (!result || result.IsNull()) {
        std::cerr << "错误: 变量 '" << key << "' 不存在" << std::endl;
        exit(1);
    }
    
    std::cout << result.as<std::string>() << std::endl;
}

// 读取并删除变量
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
    
    // 检查是否尝试修改.bt文件
    if (file.size() >= 3 && file.substr(file.size() - 3) == ".bt") {
        std::cerr << "错误: 不能从.bt文件删除变量。请编辑源.bt文件" << std::endl;
        exit(1);
    }
    
    if (!fs::exists(file)) {
        std::cerr << "错误: 文件不存在: " << file << std::endl;
        exit(1);
    }
    
    // 加载YAML文件
    YAML::Node root = YAML::LoadFile(file);
    
    // 解析键路径
    auto path = parse_key_path(key);
    YAML::Node result = get_nested_value(root, path);
    
    if (!result || result.IsNull()) {
        std::cerr << "错误: 变量 '" << key << "' 不存在" << std::endl;
        exit(1);
    }
    
    // 输出值
    std::cout << result.as<std::string>() << std::endl;
    
    // 删除变量
    delete_nested_value(root, path);
    
    // 保存文件
    std::ofstream out(file);
    out << root;
    out.close();
}

// 递归收集所有键值对
void collect_key_values(const YAML::Node& node, const std::string& prefix, 
                        std::vector<std::pair<std::string, std::string>>& results) {
    if (node.IsMap()) {
        for (auto it = node.begin(); it != node.end(); ++it) {
            std::string key = it->first.as<std::string>();
            std::string full_key = prefix.empty() ? key : prefix + ":" + key;
            
            if (it->second.IsScalar()) {
                results.push_back({full_key, it->second.as<std::string>()});
            } else if (it->second.IsMap()) {
                collect_key_values(it->second, full_key, results);
            }
        }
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
    
    // 加载YAML文件
    YAML::Node root = YAML::LoadFile(actual_file);
    
    std::vector<std::pair<std::string, std::string>> results;
    collect_key_values(root, "", results);
    
    if (is_temp) fs::remove(actual_file);
    
    for (const auto& pair : results) {
        std::cout << pair.first << "=" << pair.second << std::endl;
    }
}

// 查询变量（支持通配符和键值对匹配）
void grep_vars(const std::vector<std::string>& args) {
    std::string pattern, file, value_pattern;
    
    for (size_t i = 0; i < args.size(); ++i) {
        if ((args[i] == "--file" || args[i] == "-f") && i + 1 < args.size()) {
            file = args[++i];
        } else if ((args[i] == "--value" || args[i] == "-v") && i + 1 < args.size()) {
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
    
    // 加载YAML文件
    YAML::Node root = YAML::LoadFile(actual_file);
    
    std::vector<std::pair<std::string, std::string>> results;
    collect_key_values(root, "", results);
    
    if (is_temp) fs::remove(actual_file);
    
    // 转换键模式通配符为正则表达式
    std::string regex_pattern = wildcard_to_regex(pattern);
    std::regex key_re(regex_pattern);
    
    // 转换值模式通配符为正则表达式（如果指定了值模式）
    std::regex value_re;
    if (!value_pattern.empty()) {
        std::string value_regex_pattern = wildcard_to_regex(value_pattern);
        value_re = std::regex(value_regex_pattern);
    }
    
    for (const auto& pair : results) {
        bool key_matches = std::regex_match(pair.first, key_re);
        bool value_matches = value_pattern.empty() || std::regex_match(pair.second, value_re);
        
        if (key_matches && value_matches) {
            std::cout << pair.first << "=" << pair.second << std::endl;
        }
    }
}

// 导出region模式的CSV
void export_region_csv(const std::string& file, const std::string& output, const std::string& pattern) {
    YAML::Node root = YAML::LoadFile(file);
    
    std::vector<std::string> regions;
    std::vector<std::string> all_fields;
    std::map<std::string, std::map<std::string, std::string>> data;
    
    // 获取所有region
    for (auto it = root.begin(); it != root.end(); ++it) {
        std::string region = it->first.as<std::string>();
        
        // 如果有模式，进行匹配
        if (!pattern.empty()) {
            std::string regex_pattern = wildcard_to_regex(pattern);
            std::regex re(regex_pattern);
            if (!std::regex_match(region, re)) {
                continue;
            }
        }
        
        regions.push_back(region);
        
        // 获取该region下的所有字段
        if (it->second.IsMap()) {
            for (auto field_it = it->second.begin(); field_it != it->second.end(); ++field_it) {
                std::string field = field_it->first.as<std::string>();
                
                // 添加到all_fields（如果不存在）
                if (std::find(all_fields.begin(), all_fields.end(), field) == all_fields.end()) {
                    all_fields.push_back(field);
                }
                
                // 保存数据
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
    
    // 创建CSV文件
    std::ofstream csv_file(output);
    
    // 写入标题行
    csv_file << "Region";
    for (const auto& field : all_fields) {
        csv_file << "," << field;
    }
    csv_file << std::endl;
    
    // 打印表格到屏幕
    std::cout << "导出的数据表格：" << std::endl;
    std::cout << "Region";
    for (const auto& field : all_fields) {
        std::cout << "\t" << field;
    }
    std::cout << std::endl;
    
    // 写入数据行
    for (const auto& region : regions) {
        csv_file << region;
        std::cout << region;
        
        for (const auto& field : all_fields) {
            std::string value = "";
            if (data[region].count(field)) {
                value = data[region][field];
            }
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
    
    // 获取所有顶级键值对（非对象）
    for (auto it = root.begin(); it != root.end(); ++it) {
        std::string key = it->first.as<std::string>();
        
        if (it->second.IsScalar()) {
            // 如果有模式，进行匹配
            if (!pattern.empty()) {
                std::string regex_pattern = wildcard_to_regex(pattern);
                std::regex re(regex_pattern);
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
    
    // 创建CSV文件
    std::ofstream csv_file(output);
    
    // 写入标题行
    csv_file << "Variable,Value" << std::endl;
    
    // 打印表格到屏幕
    std::cout << "导出的数据表格：" << std::endl;
    std::cout << "Variable\tValue" << std::endl;
    
    // 写入数据行
    for (const auto& pair : vars) {
        csv_file << pair.first << "," << pair.second << std::endl;
        std::cout << pair.first << "\t" << pair.second << std::endl;
    }
    
    csv_file.close();
}

// CSV导出功能
void csv_export(const std::vector<std::string>& args) {
    std::string file, output, pattern;
    std::string mode;
    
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
    
    // 生成默认输出文件名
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
  注意：不支持写入或修改.bt文件，仅支持读取操作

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
  
  # .bt文件读取示例
  var read "define[0].func" --file SO4_TM.bt
  var list --file SO4_TM.bt
  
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
