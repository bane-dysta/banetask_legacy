// banetask的前后处理工具
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <experimental/filesystem>
#include <fstream>
#include <regex>
#include <set>
#include <algorithm>
#include <sstream>
#include <unistd.h>
#include <linux/limits.h>
#ifndef _WIN32
#include <termios.h>
#else
#include <conio.h>
#endif
#include "utils/StringUtils.h"
#include "utils/PathUtils.h"
#include "utils/EnvUtils.h"
#include "utils/TaskUtils.h"
#include "utils/ConfigUtils.h"
#include "utils/TerminalUtils.h"
#include "Logger.h"

namespace fs = std::experimental::filesystem;

// 创建测试文件夹
void createTestFiles() {
    fs::create_directories("test");

    std::string btContent = 
        "#!/home/bane/scripts/programs/banetask2/build/banetask\n"
        "# 可以使用shebang作为脚本执行；文件头可以写yaml风格define来定义变量\n"
        "# inputname是预设占位符，将被替换为输入文件名(无后缀)\n"
        "autorun: true\n"
        "define: \n"
        "  func: B3LYP\n"
        "  func_orca: B3LYP/G\n"
        "  bset: 6-31G(d)\n"
        "  basis_orca: def2-svp\n"
        "  scrf: scrf\n"
        "  solvent_orca: SMD(water)\n"
        "  DFT-D: em=gd3bj\n"
        "\n"
        "# 几何优化\n"
        "$opt\n"
        "    %source origin  # 从原始文件获取几何结构\n"
        "    %control \n"
        "        totcore 32\n"
        "        totmem 96000 \n"
        "    %keywords \"opt freq [func]/[bset] [scrf] [DFT-D] out=wfn\"\n"
        "    %preprocess   # 预处理命令，写入pre_comd\n"
        "        benv xtb\n"
        "        scripts pregxss -i [inputname].gjf\n"
        "    %process        # 后处理命令，写入comd\n"
        "        scripts fchk \n"
        "        echo pwd\n"
        "        pwd\n"
        "        mkdir -p ../CDFT\n"
        "        cp last_[inputname].xyz ../CDFT\n"
        "    %archive\n"
        "        strucid opt\n"
        "    %extrakeywords  # 额外关键词，将追加到坐标后\n"
        "N.wfn\n"
        "    end exkwd\n"
        "\n"
        "$N-1\n"
        "    %source opt\n"
        "    %preprocess         # 预处理命令，写入pre_comd\n"
        "        cat [inputname].gjf > origin\n"
        "    %keywords \"[func]/[bset] [scrf] [DFT-D] out=wfn\"\n"
        "    %process\n"
        "        scripts fchk\n"
        "    %mod                # 修改电荷/自旋     \n"
        "        spin add 1\n"
        "        charge add 1    # 失1电子，电荷+1\n"
        "    %archive\n"
        "        strucid opt\n"
        "    %extrakeywords\n"
        "N-1.wfn\n"
        "    end exkwd\n"
        "\n"
        "$N+1\n"
        "    %source opt\n"
        "    %keywords \"[func]/[bset] [scrf] [DFT-D] out=wfn\"\n"
        "    %process\n"
        "        scripts fchk\n"
        "    %mod\n"
        "        spin add 1\n"
        "        charge subtract 1\n"
        "    %archive\n"
        "        strucid opt\n"
        "    %extrakeywords\n"
        "N+1.wfn\n"
        "    end exkwd\n"
        "\n"
        "$CDFT\n"
        "    %source opt,N+1,N-1\n"
        "    %program script\n"
        "    %keywords \"/usr/bin/env banewfn\"\n"
        "    %preprocess\n"
        "        benv banewfn\n"
        "        cp ../opt/*.fchk ../opt/*.wfn ../N-1/*.wfn ../N+1/*.wfn .\n"
        "    %process\n"
        "        scripts CDFTfakeG\n"
        "        cp *.log *.txt cdft\n"
        "        mv cdft ../Results\n"
        "    %extrakeywords\n"
        "        wfn=opt_[originname].fchk\n"
        "        core=32\n"
        "        [cdft]\n"
        "        %process\n"
        "            ow\n"
        "            fukui\n"
        "        %command\n"
        "            mv f+.cub ${input}_f+.cub\n"
        "            mv OW_f+.cub ${input}_OW_f+.cub \n"
        "            mv f-.cub ${input}_f-.cub \n"
        "            mv OW_f-.cub ${input}_OW_f-.cub \n"
        "            mv DD.cub ${input}_DD.cub \n"
        "            mv OW_DD.cub ${input}_OW_DD.cub \n"
        "            baneov -l *.log\n"
        "            cat << EOF > orb_viewer.bat\n"
        "            \"D:\\FMBA\\VSscripts\\.conda\\python.exe\" \"D:\\ChemicalPrograms\\Orb_Viewer\\quick_start.py\" -c orb-viewer-config.json\n"
        "            orb_viewer.bat\n"
        "            EOF\n"
        "            mkdir -p cdft ../Results\n"
        "            mv *.cub orb-viewer-config.json *.bat cdft\n"
        "        end\n"
        "    end exkwd\n"
        "\n"
        "$orcatest\n"
        "    %program orca   # orca任务，keywords按照orca风格书写\n"
        "    %source opt\n"
        "    %control\n"
        "        totcore 31\n"
        "        totmem 91000 \n"
        "    %keywords \"[func_orca] def2-svp tightSCF RIJCOSX def2/J [solvent_orca]\"\n"
        "    %extrakeywords\n"
        "%tddft\n"
        "  nroots      3\n"
        "  dosoc       true\n"
        "  printlevel  3\n"
        "end\n"
        "    end exkwd\n"
        "\n"
        "\n";

    std::string xyzContent = 
        "3\n"
        "0 1\n"
        "O                 0.00000000 0.00000000 0.22039400\n"
        "H                 -0.00000000 0.75585400 -0.48157700\n"
        "H                 -0.00000000 -0.75585400 -0.48157700";

    PathUtils::writeStringToFile("test/test.bt", btContent);
    PathUtils::writeStringToFile("test/test.xyz", xyzContent);
    
    std::cout << "已创建测试文件夹 test/" << std::endl;
}

// 批处理模式
void batchProcess() {
    // 读取配置文件 - 使用ConfigUtils
    std::map<std::string, std::string> config = ConfigUtils::readConfigFile("banetask.conf");
    
    // 获取任务路径 (环境变量优先于配置文件) - 用于创建项目
    std::string taskPath = EnvUtils::get("BANETASK_TASK_PATH", 
                          config.count("BANETASK_TASK_PATH") ? config["BANETASK_TASK_PATH"] : ".");
    if (taskPath.empty()) {
        std::cerr << "错误：未设置 BANETASK_TASK_PATH 环境变量或配置文件" << std::endl;
        return;
    }
    
    // 请求项目名
    std::cout << "请输入项目名: ";
    std::string projectName;
    std::getline(std::cin, projectName);
    
    if (projectName.empty()) {
        std::cerr << "错误：项目名不能为空" << std::endl;
        return;
    }
    
    // 创建项目路径 - 使用任务路径而不是模板路径
    fs::path projectPath = fs::path(taskPath) / projectName;
    
    // 获取工作目录
    std::string workDir = fs::current_path().string();
    
    // 选择task文件 - 使用TaskUtils
    std::string taskFile = TaskUtils::selectTaskFile(workDir);
    if (taskFile.empty()) {
        return;
    }
    std::cout << "\n使用bt文件: " << fs::path(taskFile).filename().string() << std::endl;
    
    // 收集几何文件 - 使用TaskUtils
    std::vector<std::string> geomFiles = TaskUtils::collectGeometryFiles(workDir);
    if (geomFiles.empty()) {
        return;
    }
    std::cout << "\n找到 " << geomFiles.size() << " 个几何文件" << std::endl;
    
    // 创建项目目录
    try {
        if (fs::exists(projectPath)) {
            std::cout << "警告：项目目录已存在 " << projectPath.string() << std::endl;
        } else {
            fs::create_directories(projectPath);
            std::cout << "已创建项目目录: " << projectPath.string() << std::endl;
        }
        
        // 创建.projbt模板文件（以项目名命名）
        fs::path projbtFile = projectPath / (projectName + ".projbt");
        
        if (!fs::exists(projbtFile)) {
            fs::copy(taskFile, projbtFile);
            std::cout << "已创建项目模板文件: " << projbtFile.filename().string() << std::endl;
        } else {
            std::cout << "项目模板文件已存在: " << projbtFile.filename().string() << std::endl;
        }
        
        // 为每个几何文件创建任务 - 使用TaskUtils
        for (const auto& geomFile : geomFiles) {
            TaskUtils::createTaskDirectory(projectPath.string(), geomFile, projbtFile.string());
        }
        
        std::cout << "\n项目创建完成！" << std::endl;
        std::cout << "项目路径: " << projectPath.string() << std::endl;
        std::cout << "项目模板文件: " << projbtFile.string() << std::endl;
        
    } catch (const fs::filesystem_error& e) {
        std::cerr << "错误：创建项目失败 - " << e.what() << std::endl;
    }
}

// 任务模板类
class TaskTemplate {
private:
    std::string name;
    std::string content;
    std::string category;
    std::vector<std::string> variables;
    std::map<std::string, std::string> taskBlocks;
    
    // 实现简单的字符串join功能
    std::string joinStrings(const std::vector<std::string>& strings, const std::string& delimiter) const {
        if (strings.empty()) return "";
        
        std::string result = strings[0];
        for (size_t i = 1; i < strings.size(); ++i) {
            result += delimiter + strings[i];
        }
        return result;
    }
    
    // 提取模板中的所有变量
    std::vector<std::string> extractVariables() const {
        std::regex pattern(R"(\[([^\]]+)\])");
        std::set<std::string> varSet;
        std::sregex_iterator iter(content.begin(), content.end(), pattern);
        std::sregex_iterator end;
        
        // 系统预留关键词，不应该被收集为用户变量
        std::set<std::string> reservedKeywords = {
            "inputname", "taskname", "rootname", "originname"
        };
        
        for (; iter != end; ++iter) {
            std::string varName = StringUtils::strip(iter->str(1));
            if (!varName.empty() && reservedKeywords.find(varName) == reservedKeywords.end()) {
                varSet.insert(varName);
            }
        }
        
        return std::vector<std::string>(varSet.begin(), varSet.end());
    }
    
    // 解析任务块
    std::map<std::string, std::string> parseTaskBlocks() const {
        std::map<std::string, std::string> blocks;
        std::vector<std::string> lines = StringUtils::split(content, '\n');
        
        std::string currentName;
        std::vector<std::string> currentBlock;
        
        for (const auto& line : lines) {
            if (line.empty() || line[0] == '#') continue;
            
            if (line[0] == '$') {
                if (!currentName.empty()) {
                    blocks[currentName] = joinStrings(currentBlock, "\n");
                }
                currentName = StringUtils::strip(line.substr(1));
                currentBlock.clear();
                currentBlock.push_back(line);
            } else if (!currentName.empty()) {
                currentBlock.push_back(line);
            }
        }
        
        if (!currentName.empty()) {
            blocks[currentName] = joinStrings(currentBlock, "\n");
        }
        
        return blocks;
    }
    
public:
    TaskTemplate(const std::string& name, const std::string& content, const std::string& category = "")
        : name(name), content(content), category(category) {
        variables = extractVariables();
        taskBlocks = parseTaskBlocks();
    }
    
    const std::string& getName() const { return name; }
    const std::string& getContent() const { return content; }
    const std::string& getCategory() const { return category; }
    const std::vector<std::string>& getVariables() const { return variables; }
    const std::map<std::string, std::string>& getTaskBlocks() const { return taskBlocks; }
    
    std::string render() const {
        return content; // 不替换变量，返回原始内容
    }
};

// 任务块合并器
class TaskBlockMerger {
private:
    // 实现简单的字符串join功能
    static std::string joinStrings(const std::vector<std::string>& strings, const std::string& delimiter) {
        if (strings.empty()) return "";
        
        std::string result = strings[0];
        for (size_t i = 1; i < strings.size(); ++i) {
            result += delimiter + strings[i];
        }
        return result;
    }
    
    // 分割字符串（支持多字符分隔符）
    static std::vector<std::string> splitString(const std::string& str, const std::string& delimiter) {
        std::vector<std::string> result;
        size_t start = 0;
        size_t end = str.find(delimiter);
        
        while (end != std::string::npos) {
            result.push_back(str.substr(start, end - start));
            start = end + delimiter.length();
            end = str.find(delimiter, start);
        }
        result.push_back(str.substr(start));
        
        return result;
    }
    
    // 正确解析任务块（按$开头的行分割）
    static std::vector<std::string> parseTaskBlocks(const std::string& content) {
        std::vector<std::string> blocks;
        std::vector<std::string> lines = StringUtils::split(content, '\n');
        
        std::string currentBlock;
        for (const auto& line : lines) {
            if (line.empty() || line[0] == '#') continue;
            
            if (line[0] == '$') {
                // 找到新的任务块
                if (!currentBlock.empty()) {
                    blocks.push_back(StringUtils::strip(currentBlock));
                }
                currentBlock = line;
            } else {
                if (!currentBlock.empty()) {
                    currentBlock += "\n" + line;
                }
            }
        }
        
        if (!currentBlock.empty()) {
            blocks.push_back(StringUtils::strip(currentBlock));
        }
        
        return blocks;
    }
    
    // 提取任务块中的%source值
    static std::string extractSource(const std::vector<std::string>& lines) {
        for (const auto& line : lines) {
            std::string trimmed = StringUtils::strip(line);
            if (trimmed.find("%source") == 0) {
                size_t spacePos = trimmed.find(' ');
                if (spacePos != std::string::npos) {
                    return StringUtils::strip(trimmed.substr(spacePos + 1));
                }
            }
        }
        return "";
    }
    
    // 提取任务块中的%keywords值
    static std::string extractKeywords(const std::vector<std::string>& lines) {
        for (const auto& line : lines) {
            std::string trimmed = StringUtils::strip(line);
            if (trimmed.find("%keywords") == 0) {
                size_t spacePos = trimmed.find(' ');
                if (spacePos != std::string::npos) {
                    return StringUtils::strip(trimmed.substr(spacePos + 1));
                }
            }
        }
        return "";
    }
    
    // 检查两个任务块是否可以合并（%source和%keywords相同）
    static bool canMergeBlocks(const std::vector<std::string>& block1, const std::vector<std::string>& block2) {
        std::string source1 = extractSource(block1);
        std::string source2 = extractSource(block2);
        std::string keywords1 = extractKeywords(block1);
        std::string keywords2 = extractKeywords(block2);
        
        return (source1 == source2) && (keywords1 == keywords2);
    }
    
    // 合并两个可合并的任务块
    static std::vector<std::string> mergeTwoBlocks(const std::vector<std::string>& block1, const std::vector<std::string>& block2) {
        std::vector<std::string> result = block1;
        
        // 收集block1中已有的节
        std::set<std::string> existingSections;
        for (const auto& line : block1) {
            if (line.empty()) continue;
            if (line[0] == '%') {
                std::string sectionName = StringUtils::strip(line);
                size_t spacePos = sectionName.find(' ');
                if (spacePos != std::string::npos) {
                    sectionName = sectionName.substr(0, spacePos);
                }
                existingSections.insert(sectionName);
            }
        }
        
        // 添加block2中新的节
        for (size_t i = 1; i < block2.size(); ++i) {
            const auto& line = block2[i];
            if (line.empty()) continue;
            
            if (line[0] == '%') {
                std::string sectionName = StringUtils::strip(line);
                size_t spacePos = sectionName.find(' ');
                if (spacePos != std::string::npos) {
                    sectionName = sectionName.substr(0, spacePos);
                }
                
                // 如果是新的节，则添加
                if (existingSections.find(sectionName) == existingSections.end()) {
                    result.push_back(line);
                    existingSections.insert(sectionName);
                    
                    // 添加该节的内容
                    for (size_t j = i + 1; j < block2.size(); ++j) {
                        const auto& contentLine = block2[j];
                        if (contentLine.empty()) continue;
                        if (contentLine[0] == '%') break; // 遇到下一个节
                        result.push_back(contentLine);
                    }
                }
            }
        }
        
        return result;
    }
    
    
    // 检查任务块是否包含指定节
    static bool hasSection(const std::vector<std::string>& lines, const std::string& sectionMarker) {
        for (const auto& line : lines) {
            if (StringUtils::strip(line).find(sectionMarker) == 0) {
                return true;
            }
        }
        return false;
    }
    
public:
    // 合并多个任务块（新的逻辑：检查%source和%keywords是否相同）
    static std::string mergeBlocks(const std::vector<std::string>& blocks) {
        // 存储所有解析出的任务块
        std::vector<std::pair<std::string, std::vector<std::string>>> allTasks;
        
        // 解析每个模板文件中的任务块
        for (const auto& block : blocks) {
            std::vector<std::string> tasks = parseTaskBlocks(block);
            
            for (const auto& task : tasks) {
                std::vector<std::string> lines = StringUtils::split(task, '\n');
                if (lines.empty() || lines[0].empty() || lines[0][0] != '$') continue;
                
                std::string taskName = StringUtils::strip(lines[0].substr(1));
                allTasks.push_back({taskName, lines});
            }
        }
        
        // 合并逻辑：对于同名任务块，检查%source和%keywords是否相同
        std::map<std::string, std::vector<std::vector<std::string>>> groupedTasks;
        std::vector<std::string> taskOrder;
        
        for (const auto& task : allTasks) {
            const std::string& taskName = task.first;
            const std::vector<std::string>& taskLines = task.second;
            
            // 记录任务顺序
            if (std::find(taskOrder.begin(), taskOrder.end(), taskName) == taskOrder.end()) {
                taskOrder.push_back(taskName);
            }
            
            // 检查是否存在相同名称的任务块
            bool merged = false;
            if (groupedTasks.find(taskName) != groupedTasks.end()) {
                auto& existingGroups = groupedTasks[taskName];
                
                // 尝试与现有的任务块合并
                for (auto& existingGroup : existingGroups) {
                    if (canMergeBlocks(existingGroup, taskLines)) {
                        // 可以合并
                        existingGroup = mergeTwoBlocks(existingGroup, taskLines);
                        merged = true;
                        break;
                    }
                }
                
                // 如果无法合并，则作为新的变体
                if (!merged) {
                    existingGroups.push_back(taskLines);
                }
            } else {
                // 第一次遇到这个任务名称
                groupedTasks[taskName].push_back(taskLines);
            }
        }
        
        // 构建结果
        std::vector<std::string> result;
        for (const auto& taskName : taskOrder) {
            if (groupedTasks.find(taskName) != groupedTasks.end()) {
                const auto& taskGroups = groupedTasks[taskName];
                
                for (size_t i = 0; i < taskGroups.size(); ++i) {
                    const auto& taskGroup = taskGroups[i];
                    
                    // 如果有多个变体，需要重命名
                    if (taskGroups.size() > 1) {
                        // 修改任务名称
                        std::string modifiedTaskName = "$" + taskName;
                        if (i > 0) {
                            modifiedTaskName += "_" + std::to_string(i + 1);
                        }
                        result.push_back(modifiedTaskName);
                        
                        // 添加其余行
                        for (size_t j = 1; j < taskGroup.size(); ++j) {
                            result.push_back(taskGroup[j]);
                        }
                    } else {
                        // 只有一个变体，直接添加
                        for (const auto& line : taskGroup) {
                            result.push_back(line);
                        }
                    }
                    
                    result.push_back(""); // 空行分隔
                }
            }
        }
        
        return joinStrings(result, "\n");
    }
};

// 模板管理器
class TemplateManager {
private:
    fs::path templateDir;
    std::vector<TaskTemplate> templates;
    
    // 加载所有模板文件
    void loadTemplates() {
        if (!fs::exists(templateDir) || !fs::is_directory(templateDir)) {
            std::cerr << "模板目录不存在: " << templateDir << std::endl;
            return;
        }
        
        for (const auto& entry : fs::recursive_directory_iterator(templateDir)) {
            if (entry.path().extension() == ".bt") {
                try {
                    std::string category = entry.path().parent_path().filename().string();
                    if (category == templateDir.filename().string()) {
                        category = "General";
                    }
                    
                    std::string content;
                    if (PathUtils::readFileToString(entry.path().string(), content)) {
                        TaskTemplate tmpl(entry.path().stem().string(), content, category);
                        templates.push_back(tmpl);
                    }
                } catch (const std::exception& e) {
                    std::cerr << "加载模板失败 " << entry.path() << ": " << e.what() << std::endl;
                }
            }
        }
    }
    
public:
    TemplateManager(const std::string& templateDir) : templateDir(templateDir) {
        loadTemplates();
    }
    
    const std::vector<TaskTemplate>& getTemplates() const { return templates; }
    
    std::vector<std::string> getAllVariables() const {
        std::set<std::string> variableSet;
        for (const auto& tmpl : templates) {
            const auto& vars = tmpl.getVariables();
            variableSet.insert(vars.begin(), vars.end());
        }
        return std::vector<std::string>(variableSet.begin(), variableSet.end());
    }
    
    std::vector<std::string> getCategories() const {
        std::set<std::string> categorySet;
        for (const auto& tmpl : templates) {
            categorySet.insert(tmpl.getCategory());
        }
        return std::vector<std::string>(categorySet.begin(), categorySet.end());
    }
    
    std::vector<TaskTemplate> getTemplatesByCategory(const std::string& category) const {
        std::vector<TaskTemplate> result;
        for (const auto& tmpl : templates) {
            if (tmpl.getCategory() == category) {
                result.push_back(tmpl);
            }
        }
        return result;
    }
};

// 模板相关功能
void listTemplates(TemplateManager& manager) {
    const auto& templates = manager.getTemplates();
    
    if (templates.empty()) {
        std::cout << "未找到任何模板文件。" << std::endl;
        return;
    }
    
    std::cout << "可用模板:" << std::endl;
    for (const auto& tmpl : templates) {
        std::cout << "  " << tmpl.getName();
        if (!tmpl.getCategory().empty()) {
            std::cout << " (" << tmpl.getCategory() << ")";
        }
        std::cout << std::endl;
    }
}

void listTemplatesByCategory(TemplateManager& manager) {
    auto categories = manager.getCategories();
    
    if (categories.empty()) {
        std::cout << "未找到任何模板文件。" << std::endl;
        return;
    }
    
    for (const auto& category : categories) {
        std::cout << category << ":" << std::endl;
        auto templates = manager.getTemplatesByCategory(category);
        for (const auto& tmpl : templates) {
            std::cout << "  " << tmpl.getName() << std::endl;
        }
        std::cout << std::endl;
    }
}

void mergeTemplates(const std::vector<std::string>& templateNames, const std::string& outputFile) {
    // 读取配置文件 - 使用ConfigUtils
    std::map<std::string, std::string> config = ConfigUtils::readConfigFile("banetask.conf");
    
    // 获取模板目录配置
    std::string templatePath = EnvUtils::get("BANETASK_TEMPLATE_PATH", 
                              config.count("BANETASK_TEMPLATE_PATH") ? config["BANETASK_TEMPLATE_PATH"] : "./conf/bt_templates");
    
    // 创建模板管理器
    TemplateManager manager(templatePath);
    
    // 查找指定的模板
    std::vector<std::string> templateContents;
    for (const auto& name : templateNames) {
        bool found = false;
        for (const auto& tmpl : manager.getTemplates()) {
            if (tmpl.getName() == name) {
                templateContents.push_back(tmpl.getContent());
                found = true;
                break;
            }
        }
        
        if (!found) {
            std::cerr << "错误: 未找到模板 '" << name << "'" << std::endl;
            return;
        }
    }
    
    // 合并模板
    std::string mergedContent = TaskBlockMerger::mergeBlocks(templateContents);
    
    // 输出结果
    if (outputFile == "-") {
        std::cout << mergedContent << std::endl;
    } else {
        if (PathUtils::writeStringToFile(outputFile, mergedContent)) {
            std::cout << "任务文件已生成: " << outputFile << std::endl;
        } else {
            std::cerr << "错误: 无法写入输出文件 " << outputFile << std::endl;
        }
    }
}

void printUsage(const std::string& programName) {
    std::cout << "用法: " << programName << " [选项] [模板名称列表]" << std::endl;
    std::cout << "选项:" << std::endl;
    std::cout << "  -r, --redo     删除当前目录及子目录下的所有bt.status文件" << std::endl;
    std::cout << "  -t, --test     创建测试文件夹和示例文件" << std::endl;
    std::cout << "  -b, --batch    项目批处理模式，在$BANETASK_TASK_PATH下创建项目" << std::endl;
    std::cout << "                 创建.projbt项目模板文件，各任务使用指向.projbt的符号链接" << std::endl;
    std::cout << "  -u, --update   项目更新模式，基于.projbt文件提供两种操作：" << std::endl;
    std::cout << "                 1. 清除任务块完成标记并重新执行banetask，可选择是否执行comd" << std::endl;
    std::cout << "                 2. 执行自定义脚本" << std::endl;
    std::cout << "  -l, --list     列出所有可用模板" << std::endl;
    std::cout << "  -c, --category 按分类列出模板" << std::endl;
    std::cout << "  -m, --merge    合并指定模板" << std::endl;
    std::cout << "  -i, --interactive 交互式模板选择器" << std::endl;
    std::cout << "  -o, --output   指定输出文件名 (默认: merged_task.bt)" << std::endl;
    std::cout << "  -d, --dir      指定模板目录" << std::endl;
    std::cout << std::endl;
    std::cout << "  -h, --help     显示此帮助信息" << std::endl;
    std::cout << std::endl;
    std::cout << "示例:" << std::endl;
    std::cout << "  " << programName << " -r                         # 重置任务完成状态" << std::endl;
    std::cout << "  " << programName << " -t                         # 创建测试文件" << std::endl;
    std::cout << "  " << programName << " -b                         # 项目批处理模式" << std::endl;
    std::cout << "                                       # 创建项目目录，生成.projbt模板文件" << std::endl;
    std::cout << "                                       # 各任务目录使用符号链接" << std::endl;
    std::cout << "  " << programName << " -u                         # 项目更新模式" << std::endl;
    std::cout << "                                       # 在包含.projbt的目录中运行" << std::endl;
    std::cout << "                                       # 选择任务块和操作类型" << std::endl;
    std::cout << "  " << programName << " -l                         # 列出所有模板" << std::endl;
    std::cout << "  " << programName << " -c                         # 按分类列出模板" << std::endl;
    std::cout << "  " << programName << " -i                         # 交互式模板选择" << std::endl;
    std::cout << "  " << programName << " -m opt freq                # 合并opt和freq模板" << std::endl;
    std::cout << "  " << programName << " -m -o result.bt opt freq   # 合并并输出到result.bt" << std::endl;
    std::cout << std::endl;
    std::cout << "项目模式说明:" << std::endl;
    std::cout << "  批处理模式(-b)会要求输入项目名，然后在 $BANETASK_TASK_PATH/项目名" << std::endl;
    std::cout << "  目录下创建项目结构。会创建一个.projbt项目模板文件，每个任务目录" << std::endl;
    std::cout << "  中的bt文件都是指向.projbt的符号链接，修改.projbt会同步到所有任务。" << std::endl;
    std::cout << std::endl;
    std::cout << "更新模式说明:" << std::endl;
    std::cout << "  更新模式(-u)需要在包含.projbt文件的项目目录中运行。" << std::endl;
    std::cout << "  程序会自动加载.projbt模板文件，让用户选择要操作的任务块，" << std::endl;
    std::cout << "  然后提供两种操作选择：" << std::endl;
    std::cout << "  1. 清除任务块完成标记并重新执行banetask，可选择是否执行comd" << std::endl;
    std::cout << "     - 使用符号链接后，修改.projbt会直接同步到所有任务" << std::endl;
    std::cout << "     - 清除选中任务块的完成标记" << std::endl;
    std::cout << "     - 重新运行banetask生成输入文件" << std::endl;
    std::cout << "     - 可选择是否立即执行comd开始计算" << std::endl;
    std::cout << "  2. 执行自定义脚本 - 在匹配的任务目录中执行指定脚本" << std::endl;
}

// ===================== 交互式模板选择功能 =====================

// 变量模板类
class VariableTemplate {
private:
    std::string name;
    std::string description;
    std::map<std::string, std::string> variables;
    
public:
    VariableTemplate(const std::string& name = "", const std::string& description = "")
        : name(name), description(description) {}
    
    const std::string& getName() const { return name; }
    const std::string& getDescription() const { return description; }
    const std::map<std::string, std::string>& getVariables() const { return variables; }
    
    void setName(const std::string& n) { name = n; }
    void setDescription(const std::string& d) { description = d; }
    void addVariable(const std::string& key, const std::string& value) {
        variables[key] = value;
    }
    
    // 从YAML内容解析变量模板
    static VariableTemplate parseFromYaml(const std::string& content) {
        VariableTemplate tmpl;
        std::vector<std::string> lines = StringUtils::split(content, '\n');
        
        bool inVariables = false;
        for (const auto& line : lines) {
            std::string trimmed = StringUtils::strip(line);
            if (trimmed.empty() || trimmed[0] == '#') continue;
            
            if (!inVariables) {
                if (trimmed.find("name:") == 0) {
                    std::string value = StringUtils::strip(trimmed.substr(5));
                    // 移除引号（双引号或单引号）
                    if (value.size() >= 2) {
                        if ((value[0] == '"' && value.back() == '"') ||
                            (value[0] == '\'' && value.back() == '\'')) {
                            value = value.substr(1, value.size() - 2);
                        }
                    }
                    tmpl.setName(value);
                } else if (trimmed.find("description:") == 0) {
                    std::string value = StringUtils::strip(trimmed.substr(12));
                    // 移除引号（双引号或单引号）
                    if (value.size() >= 2) {
                        if ((value[0] == '"' && value.back() == '"') ||
                            (value[0] == '\'' && value.back() == '\'')) {
                            value = value.substr(1, value.size() - 2);
                        }
                    }
                    tmpl.setDescription(value);
                } else if (trimmed == "variables:") {
                    inVariables = true;
                }
            } else {
                // 在variables部分
                if (trimmed.empty()) continue;
                
                // 检查是否有缩进（表示是变量项）
                if (line.size() > 0 && (line[0] == ' ' || line[0] == '\t')) {
                    // 解析变量行
                    size_t colonPos = trimmed.find(':');
                    if (colonPos != std::string::npos) {
                        std::string key = StringUtils::strip(trimmed.substr(0, colonPos));
                        std::string value = StringUtils::strip(trimmed.substr(colonPos + 1));
                        
                        // 移除引号（双引号或单引号）
                        if (value.size() >= 2) {
                            if ((value[0] == '"' && value.back() == '"') ||
                                (value[0] == '\'' && value.back() == '\'')) {
                                value = value.substr(1, value.size() - 2);
                            }
                        }
                        
                        if (!key.empty()) {
                            tmpl.addVariable(key, value);
                        }
                    }
                } else {
                    // 没有缩进，退出variables部分
                    inVariables = false;
                }
            }
        }
        
        return tmpl;
    }
};

// 变量模板管理器
class VariableTemplateManager {
private:
    std::vector<VariableTemplate> templates;
    std::string templateDir;
    
public:
    VariableTemplateManager(const std::string& dir) : templateDir(dir) {
        loadTemplates();
    }
    
    const std::vector<VariableTemplate>& getTemplates() const { return templates; }
    
    void loadTemplates() {
        templates.clear();
        
        if (!fs::exists(templateDir) || !fs::is_directory(templateDir)) {
            return;
        }
        
        // 查找.yaml和.yml文件
        for (const auto& entry : fs::recursive_directory_iterator(templateDir)) {
            if (entry.path().extension() == ".yaml" || entry.path().extension() == ".yml") {
                try {
                    std::string content;
                    if (PathUtils::readFileToString(entry.path().string(), content)) {
                        VariableTemplate tmpl = VariableTemplate::parseFromYaml(content);
                        
                        // 如果没有设置名称，使用文件名
                        if (tmpl.getName().empty()) {
                            tmpl.setName(entry.path().stem().string());
                        }
                        
                        templates.push_back(tmpl);
                    }
                } catch (const std::exception& e) {
                    std::cerr << "加载变量模板失败 " << entry.path() << ": " << e.what() << std::endl;
                }
            }
        }
    }
};

// 交互式模板选择器类
class InteractiveTemplateSelector {
private:
    TemplateManager& manager;
    VariableTemplateManager varTemplateManager;
    std::vector<TaskTemplate> allTemplates;
    std::vector<std::string> selectedTemplates;
    std::map<std::string, std::string> variables;
    int currentIndex;
    int currentCategory;
    std::vector<std::string> categories;
    bool showingPreview;
    bool showingVariableTemplates;
    int currentVarTemplateIndex;
    std::string previewContent;
    
    // 滚动支持
    int displayOffset;        // 模板列表显示偏移
    int varDisplayOffset;     // 变量模板列表显示偏移
    static const int MAX_DISPLAY_LINES = 20;  // 可显示的最大行数
    
    // 更新模板列表的显示偏移
    void updateDisplayOffset() {
        TerminalUtils::updateScrollOffset(currentIndex, allTemplates.size(), displayOffset, MAX_DISPLAY_LINES);
    }
    
    // 更新变量模板列表的显示偏移
    void updateVarDisplayOffset() {
        const auto& varTemplates = varTemplateManager.getTemplates();
        TerminalUtils::updateScrollOffset(currentVarTemplateIndex, varTemplates.size(), varDisplayOffset, MAX_DISPLAY_LINES);
    }
    
public:
    InteractiveTemplateSelector(TemplateManager& mgr, const std::string& templateDir) 
        : manager(mgr), varTemplateManager(templateDir), currentIndex(0), currentCategory(0), 
          showingPreview(false), showingVariableTemplates(false), currentVarTemplateIndex(0),
          displayOffset(0), varDisplayOffset(0) {
        // 收集所有模板和分类
        categories = manager.getCategories();
        for (const auto& category : categories) {
            auto categoryTemplates = manager.getTemplatesByCategory(category);
            allTemplates.insert(allTemplates.end(), categoryTemplates.begin(), categoryTemplates.end());
        }
    }
    
    void run() {
        TerminalUtils::hideCursor();
        
        while (true) {
            if (showingPreview) {
                displayPreview();
            } else if (showingVariableTemplates) {
                displayVariableTemplates();
            } else {
                displayTemplateList();
            }
            
            int key = TerminalUtils::getChar();
            
            if (!handleInput(key)) {
                break;
            }
        }
        
        TerminalUtils::showCursor();
    }
    
private:
    void displayTemplateList() {
        TerminalUtils::clearScreen();
        updateDisplayOffset();
        
        std::cout << "=== BaneTask 交互式模板选择器 ===\n\n";
        std::cout << "已选择的模板 (" << selectedTemplates.size() << "):\n";
        
        if (selectedTemplates.empty()) {
            std::cout << "  (无)\n";
        } else {
            for (const auto& name : selectedTemplates) {
                std::cout << "  ✓ " << name << "\n";
            }
        }
        
        std::cout << "\n可用模板 (" << (currentIndex + 1) << "/" << allTemplates.size() << "):\n";
        
        // 简化的显示逻辑：只显示模板，不显示分类
        int startIndex = displayOffset;
        int endIndex = std::min(displayOffset + MAX_DISPLAY_LINES, (int)allTemplates.size());
        
        for (int i = startIndex; i < endIndex; ++i) {
            const auto& tmpl = allTemplates[i];
            std::string prefix = "  ";
            if (i == currentIndex) {
                prefix = "→ ";
            }
            
            bool isSelected = std::find(selectedTemplates.begin(), selectedTemplates.end(), tmpl.getName()) != selectedTemplates.end();
            if (isSelected) {
                prefix += "✓ ";
            } else {
                prefix += "  ";
            }
            
            std::cout << prefix << tmpl.getName();
            if (!tmpl.getCategory().empty()) {
                std::cout << " (" << tmpl.getCategory() << ")";
            }
            if (tmpl.getVariables().size() > 0) {
                std::cout << " [变量: " << tmpl.getVariables().size() << "]";
            }
            std::cout << "\n";
        }
        
        // 显示滚动指示符
        if (displayOffset > 0) {
            std::cout << "  ↑ 还有更多项目\n";
        }
        if (endIndex < (int)allTemplates.size()) {
            std::cout << "  ↓ 还有更多项目\n";
        }
        
        std::cout << "\n操作说明:\n";
        std::cout << "  ↑/↓  移动光标\n";
        std::cout << "  Space 选择/取消模板\n";
        std::cout << "  Enter 预览已选模板\n";
        std::cout << "  v     设置变量\n";
        std::cout << "  t     选择变量模板\n";
        std::cout << "  g     生成任务文件\n";
        std::cout << "  q     退出\n";
    }
    
    void displayPreview() {
        TerminalUtils::clearScreen();
        
        std::cout << "=== 模板预览 ===\n\n";
        
        if (selectedTemplates.empty()) {
            std::cout << "没有选择任何模板\n";
        } else {
            std::cout << "已选模板: ";
            for (size_t i = 0; i < selectedTemplates.size(); ++i) {
                if (i > 0) std::cout << ", ";
                std::cout << selectedTemplates[i];
            }
            std::cout << "\n\n";
            
            std::cout << "预览内容:\n";
            std::cout << "----------------------------------------\n";
            std::cout << previewContent;
            std::cout << "\n----------------------------------------\n";
        }
        
        std::cout << "\n操作说明:\n";
        std::cout << "  Esc   返回模板选择\n";
        std::cout << "  v     设置变量\n";
        std::cout << "  g     生成任务文件\n";
        std::cout << "  q     退出\n";
    }
    
    void displayVariableTemplates() {
        TerminalUtils::clearScreen();
        updateVarDisplayOffset();
        
        std::cout << "=== 变量模板选择 ===\n\n";
        
        const auto& varTemplates = varTemplateManager.getTemplates();
        
        if (varTemplates.empty()) {
            std::cout << "没有找到变量模板文件（.yaml/.yml）\n\n";
            std::cout << "变量模板示例格式:\n";
            std::cout << "name: \"DFT基础设置\"\n";
            std::cout << "description: \"用于DFT计算的基本变量\"\n";
            std::cout << "variables:\n";
            std::cout << "  func: \"B3LYP\"\n";
            std::cout << "  basis: \"6-31G(d)\"\n";
        } else {
            std::cout << "可用变量模板 (" << (currentVarTemplateIndex + 1) << "/" << varTemplates.size() << "):\n\n";
            
            int startIndex = varDisplayOffset;
            int endIndex = std::min(varDisplayOffset + MAX_DISPLAY_LINES, (int)varTemplates.size());
            
            for (int i = startIndex; i < endIndex; ++i) {
                const auto& tmpl = varTemplates[i];
                std::string prefix = (i == currentVarTemplateIndex) ? "→ " : "  ";
                
                std::cout << prefix << tmpl.getName();
                if (!tmpl.getDescription().empty()) {
                    std::cout << " - " << tmpl.getDescription();
                }
                std::cout << "\n";
                
                if (i == currentVarTemplateIndex) {
                    std::cout << "    变量: ";
                    const auto& vars = tmpl.getVariables();
                    if (vars.empty()) {
                        std::cout << "(无)";
                    } else {
                        bool first = true;
                        for (const auto& var : vars) {
                            if (!first) std::cout << ", ";
                            std::cout << var.first << "=" << var.second;
                            first = false;
                        }
                    }
                    std::cout << "\n";
                }
            }
            
            // 显示滚动指示符
            if (varDisplayOffset > 0) {
                std::cout << "\n  ↑ 还有更多项目\n";
            }
            if (endIndex < (int)varTemplates.size()) {
                std::cout << "  ↓ 还有更多项目\n";
            }
        }
        
        std::cout << "\n操作说明:\n";
        std::cout << "  ↑/↓  移动光标\n";
        std::cout << "  Enter 应用选中的变量模板\n";
        std::cout << "  Esc   返回主界面\n";
        std::cout << "  q     退出\n";
    }
    
    bool handleInput(int key) {
        if (showingPreview) {
            switch (key) {
                case 27: // Esc
                    showingPreview = false;
                    return true;
                case 'v':
                case 'V':
                    setVariables();
                    return true;
                case 'g':
                case 'G':
                    generateTaskFile();
                    return true;
                case 'q':
                case 'Q':
                    return false;
            }
        } else if (showingVariableTemplates) {
            switch (key) {
                case 27: // Esc
                    showingVariableTemplates = false;
                    return true;
                case 1001: // Up arrow
                case 'k': {
                    const auto& varTemplates = varTemplateManager.getTemplates();
                    if (currentVarTemplateIndex > 0) {
                        currentVarTemplateIndex--;
                        updateVarDisplayOffset();
                    }
                    return true;
                }
                case 1002: // Down arrow
                case 'j': {
                    const auto& varTemplates = varTemplateManager.getTemplates();
                    if (currentVarTemplateIndex < (int)varTemplates.size() - 1) {
                        currentVarTemplateIndex++;
                        updateVarDisplayOffset();
                    }
                    return true;
                }
                case 13: // Enter
                case 10: // Enter (Linux)
                    applyVariableTemplate();
                    return true;
                case 'q':
                case 'Q':
                    return false;
            }
        } else {
            switch (key) {
                case 1001: // Up arrow
                case 'k':
                    if (currentIndex > 0) {
                        currentIndex--;
                        updateDisplayOffset();
                    }
                    return true;
                case 1002: // Down arrow
                case 'j':
                    if (currentIndex < (int)allTemplates.size() - 1) {
                        currentIndex++;
                        updateDisplayOffset();
                    }
                    return true;
                case ' ': // Space
                    toggleCurrentTemplate();
                    return true;
                case 13: // Enter
                case 10: // Enter (Linux)
                    showPreview();
                    return true;
                case 'v':
                case 'V':
                    setVariables();
                    return true;
                case 't':
                case 'T':
                    showingVariableTemplates = true;
                    return true;
                case 'g':
                case 'G':
                    generateTaskFile();
                    return true;
                case 'q':
                case 'Q':
                    return false;
            }
        }
        return true;
    }
    
    void toggleCurrentTemplate() {
        if (currentIndex >= 0 && currentIndex < (int)allTemplates.size()) {
            const std::string& templateName = allTemplates[currentIndex].getName();
            auto it = std::find(selectedTemplates.begin(), selectedTemplates.end(), templateName);
            
            if (it != selectedTemplates.end()) {
                selectedTemplates.erase(it);
            } else {
                selectedTemplates.push_back(templateName);
            }
        }
    }
    
    void showPreview() {
        updatePreview();
        showingPreview = true;
    }
    
    void updatePreview() {
        if (selectedTemplates.empty()) {
            previewContent = "没有选择任何模板";
            return;
        }
        
        // 收集模板内容
        std::vector<std::string> templateContents;
        for (const auto& name : selectedTemplates) {
            for (const auto& tmpl : allTemplates) {
                if (tmpl.getName() == name) {
                    templateContents.push_back(tmpl.getContent());
                    break;
                }
            }
        }
        
        // 合并模板
        std::string mergedContent = TaskBlockMerger::mergeBlocks(templateContents);
        
        // 生成 define 字段
        std::string defineSection = generateDefineSection();
        
        if (!defineSection.empty()) {
            previewContent = defineSection + "\n\n" + mergedContent;
        } else {
            previewContent = mergedContent;
        }
    }
    
    std::string generateDefineSection() {
        // 先生成合并后的内容
        std::vector<std::string> templateContents;
        for (const auto& name : selectedTemplates) {
            for (const auto& tmpl : allTemplates) {
                if (tmpl.getName() == name) {
                    templateContents.push_back(tmpl.getContent());
                    break;
                }
            }
        }
        
        std::string mergedContent = TaskBlockMerger::mergeBlocks(templateContents);
        
        // 从合并后的内容中提取实际使用的变量
        std::regex pattern(R"(\[([^\]]+)\])");
        std::set<std::string> usedVariables;
        std::sregex_iterator iter(mergedContent.begin(), mergedContent.end(), pattern);
        std::sregex_iterator end;
        
        // 系统预留关键词，不应该被收集为用户变量
        std::set<std::string> reservedKeywords = {
            "inputname", "taskname", "rootname", "originname"
        };
        
        for (; iter != end; ++iter) {
            std::string varName = StringUtils::strip(iter->str(1));
            if (!varName.empty() && reservedKeywords.find(varName) == reservedKeywords.end()) {
                usedVariables.insert(varName);
            }
        }
        
        if (usedVariables.empty()) {
            return "";
        }
        
        std::vector<std::string> defineLines;
        defineLines.push_back("define:");
        
        for (const auto& var : usedVariables) {
            std::string value = variables.count(var) ? variables[var] : "";
            if (value.empty()) {
                defineLines.push_back("  " + var + ": ");
            } else if (value.find('\n') != std::string::npos) {
                // 多行值
                defineLines.push_back("  " + var + ": |");
                std::vector<std::string> lines = StringUtils::split(value, '\n');
                for (const auto& line : lines) {
                    defineLines.push_back("    " + line);
                }
            } else if (value.find_first_of(":{}[]#,&*!|>'\"%@`") != std::string::npos) {
                // 包含特殊字符，加引号
                defineLines.push_back("  " + var + ": \"" + value + "\"");
            } else {
                defineLines.push_back("  " + var + ": " + value);
            }
        }
        
        return StringUtils::join(defineLines, "\n");
    }
    
    void setVariables() {
        TerminalUtils::showCursor();
        TerminalUtils::clearScreen();
        
        std::cout << "=== 设置变量 ===\n\n";
        
        // 收集所有需要的变量
        std::set<std::string> neededVariables;
        for (const auto& templateName : selectedTemplates) {
            for (const auto& tmpl : allTemplates) {
                if (tmpl.getName() == templateName) {
                    const auto& vars = tmpl.getVariables();
                    neededVariables.insert(vars.begin(), vars.end());
                    break;
                }
            }
        }
        
        if (neededVariables.empty()) {
            std::cout << "所选模板不需要任何变量\n\n";
            std::cout << "按任意键继续...";
            TerminalUtils::getChar();
            TerminalUtils::hideCursor();
            return;
        }
        
        for (const auto& var : neededVariables) {
            std::cout << "变量 " << var << " (当前值: " << (variables.count(var) ? variables[var] : "未设置") << ")\n";
            std::cout << "新值 (回车保持不变): ";
            
            std::string input;
            std::getline(std::cin, input);
            
            if (!input.empty()) {
                variables[var] = input;
            }
            std::cout << "\n";
        }
        
        std::cout << "变量设置完成，按任意键继续...";
        TerminalUtils::getChar();
        
        // 更新预览
        updatePreview();
        
        TerminalUtils::hideCursor();
    }
    
    void generateTaskFile() {
        TerminalUtils::showCursor();
        TerminalUtils::clearScreen();
        
        std::cout << "=== 生成任务文件 ===\n\n";
        
        if (selectedTemplates.empty()) {
            std::cout << "错误: 没有选择任何模板\n\n";
            std::cout << "按任意键继续...";
            TerminalUtils::getChar();
            TerminalUtils::hideCursor();
            return;
        }
        
        std::cout << "请输入输出文件名 (默认: generated_task.bt): ";
        std::string filename;
        std::getline(std::cin, filename);
        
        if (filename.empty()) {
            filename = "generated_task.bt";
        }
        
        // 确保有 .bt 扩展名
        if (filename.find(".bt") == std::string::npos) {
            filename += ".bt";
        }
        
        // 更新预览内容
        updatePreview();
        
        // 写入文件
        if (PathUtils::writeStringToFile(filename, previewContent)) {
            std::cout << "\n任务文件已生成: " << filename << "\n";
            
            // 显示包含的变量信息
            std::set<std::string> usedVariables;
            for (const auto& templateName : selectedTemplates) {
                for (const auto& tmpl : allTemplates) {
                    if (tmpl.getName() == templateName) {
                        const auto& vars = tmpl.getVariables();
                        usedVariables.insert(vars.begin(), vars.end());
                        break;
                    }
                }
            }
            
            if (!usedVariables.empty()) {
                std::cout << "\n包含的变量:\n";
                for (const auto& var : usedVariables) {
                    std::cout << "  - " << var << ": " << (variables.count(var) ? variables[var] : "(未设置)") << "\n";
                }
            }
        } else {
            std::cout << "\n错误: 无法写入文件 " << filename << "\n";
        }
        
        std::cout << "\n按 q 退出，按任意键继续编辑...";
        int key = TerminalUtils::getChar();
        
        if (key == 'q' || key == 'Q') {
            TerminalUtils::hideCursor();
            exit(0);
        }
        
        TerminalUtils::hideCursor();
    }
    
    void applyVariableTemplate() {
        const auto& varTemplates = varTemplateManager.getTemplates();
        if (currentVarTemplateIndex >= 0 && currentVarTemplateIndex < (int)varTemplates.size()) {
            const auto& tmpl = varTemplates[currentVarTemplateIndex];
            const auto& templateVars = tmpl.getVariables();
            
            // 应用变量模板中的所有变量
            for (const auto& var : templateVars) {
                variables[var.first] = var.second;
            }
            
            // 更新预览
            updatePreview();
            
            // 返回主界面
            showingVariableTemplates = false;
        }
    }
};

// 启动交互式模板选择器
void startInteractiveMode() {
    // 读取配置文件
    std::map<std::string, std::string> config = ConfigUtils::readConfigFile("banetask.conf");
    
    // 获取模板目录配置
    std::string templatePath = EnvUtils::get("BANETASK_TEMPLATE_PATH", 
                              config.count("BANETASK_TEMPLATE_PATH") ? config["BANETASK_TEMPLATE_PATH"] : "./conf/bt_templates");
    
    // 创建模板管理器
    TemplateManager manager(templatePath);
    
    if (manager.getTemplates().empty()) {
        std::cerr << "错误: 在目录 " << templatePath << " 中未找到任何模板文件" << std::endl;
        return;
    }
    
    // 启动交互式选择器
    InteractiveTemplateSelector selector(manager, templatePath);
    selector.run();
}

// 更新模式 - 项目模板更新
void updateMode(const std::string& btFilePath) {
    std::string currentDir = PathUtils::getCurrentDirectory();
    
    // 查找.projbt文件
    std::string projbtFile = TaskUtils::findProjbtFile(currentDir);
    if (projbtFile.empty()) {
        std::cerr << "No projbt file found in current directory" << std::endl;
        return;
    }
    
    std::cout << "Found projbt file: " << PathUtils::getBasename(projbtFile) << std::endl;
    
    // 解析.projbt文件中的任务块
    std::vector<std::string> taskBlocks = TaskUtils::parseTaskBlocks(projbtFile);
    
    if (taskBlocks.empty()) {
        std::cerr << "No task blocks found in projbt file" << std::endl;
        return;
    }
    
    // 显示任务块列表
    std::cout << "\ntask blocks:" << std::endl;
    for (size_t i = 0; i < taskBlocks.size(); ++i) {
        std::cout << "  " << (i + 1) << ". $" << taskBlocks[i] << std::endl;
    }
    
    // 获取用户选择的任务块
    std::vector<int> selectedIndices = TaskUtils::getUserSelection(
        "\nSelect the task blocks to operate:", 
        static_cast<int>(taskBlocks.size())
    );
    
    if (selectedIndices.empty()) {
        std::cout << "No task blocks selected, exiting." << std::endl;
        return;
    }
    
    // 构建选中的任务块列表
    std::vector<std::string> selectedBlocks;
    for (int index : selectedIndices) {
        selectedBlocks.push_back(taskBlocks[index]);
    }
    
    std::cout << "\nSelected task blocks:" << std::endl;
    for (const auto& block : selectedBlocks) {
        std::cout << "  $" << block << std::endl;
    }
    
    // 提供操作选择
    std::cout << "\nOperation:" << std::endl;
    std::cout << "  1 Redo banetask for the selected task blocks (optionally execute comd)" << std::endl;
    std::cout << "  2 Run custom scripts in the matching task directories" << std::endl;
    std::cout << "Choice(1/2): ";
    
    std::string choice;
    std::getline(std::cin, choice);
    
    if (choice == "1") {
        // 查找所有任务目录
        std::vector<std::string> taskDirs = TaskUtils::findTaskDirectories(currentDir);
        
        if (taskDirs.empty()) {
            std::cout << "No task directories found in the project" << std::endl;
            return;
        }
        
        int successCount = 0;
        for (const auto& taskDir : taskDirs) {
            if (TaskUtils::clearTaskStatus(taskDir, selectedBlocks)) {
                successCount++;
                std::cout << "Directory " << taskDir << " cleared." << std::endl;
            }
        }
        
        // 查找匹配的任务目录
        std::vector<std::string> matchingDirs = TaskUtils::findMatchingDirectories(currentDir, selectedBlocks);
        
        if (!TaskUtils::executeCommand(currentDir, "banetask " + currentDir)) {
            std::cerr << "Failed to execute banetask!" << std::endl;
            return;
        }
        std::cout << "banetask completed." << std::endl;
        
        // 步骤3：询问是否立即执行comd
        std::cout << "\nbanetask completed, run comd now? (y/n): ";
        
        std::string comdChoice;
        std::getline(std::cin, comdChoice);
        
        if (comdChoice == "y" || comdChoice == "Y" || comdChoice == "yes" || comdChoice == "Yes") {
            int successCount = 0;
            int totalTasks = 0;
            
            for (const auto& dir : matchingDirs) {
                for (const auto& block : selectedBlocks) {
                    std::string taskBlockDir = PathUtils::joinPath(dir, block);
                    std::string comdPath = PathUtils::joinPath(taskBlockDir, "comd");
                    
                    totalTasks++;
                    
                    if (PathUtils::fileExists(comdPath)) {
                        std::cout << "Executing bash comd in directory " << taskBlockDir << std::endl;
                        if (TaskUtils::executeCommand(taskBlockDir, "bash comd")) {
                            successCount++;
                        } else {
                            std::cerr << "    Warning: Failed to execute bash comd in directory " << taskBlockDir << std::endl;
                        }
                    } else {
                        std::cout << "  comd file not found in " << taskBlockDir << " , skipping." << std::endl;
                    }
                }
            }
            
            std::cout << "\nSuccessfully executed " << successCount << "/" << totalTasks << " tasks." << std::endl;
        } else {
            // 用户选择不立即执行comd
            std::cout << "\nskip comd." << std::endl;
        }
        
    } else if (choice == "2") {
        // 选项2：执行自定义脚本
        // 读取配置获取脚本目录
        std::map<std::string, std::string> config = ConfigUtils::readConfigFile("banetask.conf");
        std::string scriptsPath = EnvUtils::get("BANETASK_SCRIPTS_PATH", 
                                  config.count("BANETASK_SCRIPTS_PATH") ? config["BANETASK_SCRIPTS_PATH"] : "./conf/scripts");
        
        std::vector<std::string> scripts = TaskUtils::listScripts(scriptsPath);
        
        if (scripts.empty()) {
            std::cerr << "No available scripts found in " << scriptsPath << std::endl;
            return;
        }
        
        std::cout << "\nAvailable scripts:" << std::endl;
        for (size_t i = 0; i < scripts.size(); ++i) {
            std::cout << "  [" << (i + 1) << "] " << scripts[i] << std::endl;
        }
        
        std::cout << "\nEnter the command to execute (using [1], [2], [3] etc. to represent the corresponding script):" << std::endl;
        std::cout << "Script placeholders: [1], [2], [3] etc. represent the corresponding script" << std::endl;
        std::cout << "System placeholders: [taskname] = task block name, [inputname] = task block name_original file name" << std::endl;
        std::cout << "e.g. bash [2] -i [inputname]" << std::endl;
        std::cout << "e.g. [5] --task [taskname] --output [inputname].out" << std::endl;
        std::cout << "Command? ";
        
        std::string commandTemplate;
        std::getline(std::cin, commandTemplate);
        
        if (commandTemplate.empty()) {
            std::cout << "No command entered, exiting." << std::endl;
            return;
        }
        
        // 解析并替换命令中的占位符
        std::string finalCommand = commandTemplate;
        std::regex pattern(R"(\[(\d+)\])");
        std::smatch match;
        
        // 验证所有占位符是否有效
        std::string tempCommand = commandTemplate;
        while (std::regex_search(tempCommand, match, pattern)) {
            int scriptIndex = std::stoi(match.str(1)) - 1; // 转换为0-based索引
            if (scriptIndex < 0 || scriptIndex >= static_cast<int>(scripts.size())) {
                std::cerr << "Invalid script number [" << (scriptIndex + 1) << "]" << std::endl;
                std::cout << "Available range: [1] - [" << scripts.size() << "]" << std::endl;
                return;
            }
            tempCommand = match.suffix();
        }
        
        // 替换占位符为实际脚本路径
        while (std::regex_search(finalCommand, match, pattern)) {
            int scriptIndex = std::stoi(match.str(1)) - 1; // 转换为0-based索引
            std::string scriptPath = PathUtils::joinPath(scriptsPath, scripts[scriptIndex]);
            finalCommand = std::regex_replace(finalCommand, pattern, scriptPath, std::regex_constants::format_first_only);
        }
        
        // 查找匹配的任务目录
        std::vector<std::string> matchingDirs = TaskUtils::findMatchingDirectories(currentDir, selectedBlocks);
        
        if (matchingDirs.empty()) {
            std::cout << "No matching task directories found." << std::endl;
            return;
        }
        
        std::cout << "\nExecuting command in the following task block directories: " << finalCommand << std::endl;
        
        int successCount = 0;
        int totalTasks = 0;
        
        for (const auto& dir : matchingDirs) {
            for (const auto& block : selectedBlocks) {
                std::string taskBlockDir = PathUtils::joinPath(dir, block);
                
                totalTasks++;
                
                if (PathUtils::directoryExists(taskBlockDir)) {
                    // 为每个任务块目录生成特定的命令
                    std::string taskSpecificCommand = finalCommand;
                    
                    // 提取原始输入文件名（任务目录的basename）
                    std::string taskDirName = PathUtils::getBasename(dir);
                    
                    // 替换系统占位符
                    std::string taskname = block;
                    std::string inputname = taskname + "_" + taskDirName;
                    
                    taskSpecificCommand = StringUtils::replace(taskSpecificCommand, "[taskname]", taskname);
                    taskSpecificCommand = StringUtils::replace(taskSpecificCommand, "[inputname]", inputname);
                    
                    std::cout << "  Executing command in directory " << taskBlockDir << ": " << taskSpecificCommand << std::endl;
                    if (TaskUtils::executeCommand(taskBlockDir, taskSpecificCommand)) {
                        successCount++;
                    } else {
                        std::cerr << "    Warning: Failed to execute command in directory " << taskBlockDir << std::endl;
                    }
                } else {
                    std::cout << "  Directory not found " << taskBlockDir << " , skipping" << std::endl;
                }
            }
        }
        
        std::cout << "\nSuccessfully executed " << successCount << "/" << totalTasks << " tasks." << std::endl;
    } else {
        std::cout << "Invalid choice, exiting." << std::endl;
        return;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }
    
    std::string arg = argv[1];
    
    // 处理原有功能
    if (arg == "-h" || arg == "--help") {
        printUsage(argv[0]);
        return 0;
    } else if (arg == "-r" || arg == "--redo") {
        TaskUtils::redoAllTasks();
        return 0;
    } else if (arg == "-t" || arg == "--test") {
        createTestFiles();
        return 0;
    } else if (arg == "-b" || arg == "--batch") {
        batchProcess();
        return 0;
    } else if (arg == "-i" || arg == "--interactive") {
        startInteractiveMode();
        return 0;
    }
    
    // 处理模板功能
    // 读取配置文件
    std::map<std::string, std::string> config = ConfigUtils::readConfigFile("banetask.conf");
    
    // 获取模板目录配置
    std::string templatePath = EnvUtils::get("BANETASK_TEMPLATE_PATH", 
                              config.count("BANETASK_TEMPLATE_PATH") ? config["BANETASK_TEMPLATE_PATH"] : "./conf/bt_templates");
    
    // 创建模板管理器
    TemplateManager manager(templatePath);
    
    if (arg == "-l" || arg == "--list") {
        listTemplates(manager);
        return 0;
    } else if (arg == "-c" || arg == "--category") {
        listTemplatesByCategory(manager);
        return 0;
    } else if (arg == "-m" || arg == "--merge") {
        std::string outputFile = "merged_task.bt";
        std::vector<std::string> templateNames;
        
        // 解析剩余参数
        for (int i = 2; i < argc; i++) {
            std::string param = argv[i];
            
            if (param == "-o" || param == "--output") {
                if (i + 1 < argc) {
                    outputFile = argv[++i];
                } else {
                    std::cerr << "错误: -o/--output 需要一个参数" << std::endl;
                    return 1;
                }
            } else if (param == "-d" || param == "--dir") {
                if (i + 1 < argc) {
                    templatePath = argv[++i];
                    // 重新创建模板管理器
                    manager = TemplateManager(templatePath);
                } else {
                    std::cerr << "错误: -d/--dir 需要一个参数" << std::endl;
                    return 1;
                }
            } else if (param[0] != '-') {
                templateNames.push_back(param);
            }
        }
        
        if (templateNames.empty()) {
            std::cerr << "错误: 请指定要合并的模板名称" << std::endl;
            return 1;
        }
        
        mergeTemplates(templateNames, outputFile);
        return 0;
    } else if (arg == "-u" || arg == "--update") {
        std::string btFilePath;
        // -u参数的bt文件路径是可选的
        if (argc > 2 && argv[2][0] != '-') {
            btFilePath = argv[2];
        }
        
        updateMode(btFilePath);
        return 0;
    } else {
        std::cerr << "未知选项: " << arg << std::endl;
        printUsage(argv[0]);
        return 1;
    }
    
    return 0;
} 