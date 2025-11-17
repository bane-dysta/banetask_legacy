#include "Templates.h"
#include "Interactive.h"

#include <algorithm>

namespace btool {

TaskTemplate::TaskTemplate(const std::string& name, const std::string& content, const std::string& category)
    : name(name), content(content), category(category) {
    variables = extractVariables();
    taskBlocks = parseTaskBlocks();
}

const std::string& TaskTemplate::getName() const {
    return name;
}

const std::string& TaskTemplate::getContent() const {
    return content;
}

const std::string& TaskTemplate::getCategory() const {
    return category;
}

const std::vector<std::string>& TaskTemplate::getVariables() const {
    return variables;
}

const std::map<std::string, std::string>& TaskTemplate::getTaskBlocks() const {
    return taskBlocks;
}

std::string TaskTemplate::render() const {
    return content;
}

std::string TaskTemplate::joinStrings(const std::vector<std::string>& strings, const std::string& delimiter) const {
    if (strings.empty()) return "";
    std::string result = strings[0];
    for (size_t i = 1; i < strings.size(); ++i) {
        result += delimiter + strings[i];
    }
    return result;
}

std::vector<std::string> TaskTemplate::extractVariables() const {
    std::regex pattern(R"(\[([^\]]+)\])");
    std::set<std::string> varSet;
    std::sregex_iterator iter(content.begin(), content.end(), pattern);
    std::sregex_iterator end;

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

std::map<std::string, std::string> TaskTemplate::parseTaskBlocks() const {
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

std::string TaskBlockMerger::joinStrings(const std::vector<std::string>& strings, const std::string& delimiter) {
    if (strings.empty()) return "";
    std::string result = strings[0];
    for (size_t i = 1; i < strings.size(); ++i) {
        result += delimiter + strings[i];
    }
    return result;
}

std::vector<std::string> TaskBlockMerger::splitString(const std::string& str, const std::string& delimiter) {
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

std::vector<std::string> TaskBlockMerger::parseTaskBlocks(const std::string& content) {
    std::vector<std::string> blocks;
    std::vector<std::string> lines = StringUtils::split(content, '\n');

    std::string currentBlock;
    for (const auto& line : lines) {
        if (line.empty() || line[0] == '#') continue;

        if (line[0] == '$') {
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

std::string TaskBlockMerger::extractSource(const std::vector<std::string>& lines) {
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

std::string TaskBlockMerger::extractKeywords(const std::vector<std::string>& lines) {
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

bool TaskBlockMerger::canMergeBlocks(const std::vector<std::string>& block1, const std::vector<std::string>& block2) {
    std::string source1 = extractSource(block1);
    std::string source2 = extractSource(block2);
    std::string keywords1 = extractKeywords(block1);
    std::string keywords2 = extractKeywords(block2);
    return (source1 == source2) && (keywords1 == keywords2);
}

// --- Helpers for SCS-based section merging (%process, %preprocess) ---
std::vector<std::string> TaskBlockMerger::mergeSequences(const std::vector<std::string>& a, const std::vector<std::string>& b) {
    const int m = static_cast<int>(a.size());
    const int n = static_cast<int>(b.size());
    std::vector<std::vector<int>> dp(m + 1, std::vector<int>(n + 1, 0));
    for (int i = 0; i <= m; ++i) dp[i][0] = i;
    for (int j = 0; j <= n; ++j) dp[0][j] = j;
    for (int i = 1; i <= m; ++i) {
        for (int j = 1; j <= n; ++j) {
            if (a[i - 1] == b[j - 1]) {
                dp[i][j] = dp[i - 1][j - 1] + 1;
            } else {
                dp[i][j] = std::min(dp[i - 1][j] + 1, dp[i][j - 1] + 1);
            }
        }
    }
    std::vector<std::string> result;
    int i = m, j = n;
    while (i > 0 || j > 0) {
        if (i == 0) {
            result.push_back(b[--j]);
        } else if (j == 0) {
            result.push_back(a[--i]);
        } else if (a[i - 1] == b[j - 1]) {
            result.push_back(a[i - 1]);
            --i; --j;
        } else if (dp[i - 1][j] < dp[i][j - 1]) {
            result.push_back(a[--i]);
        } else {
            result.push_back(b[--j]);
        }
    }
    std::reverse(result.begin(), result.end());
    return result;
}

bool TaskBlockMerger::findSectionRange(const std::vector<std::string>& block, const std::string& sectionTag, size_t& startIdx, size_t& endIdx) {
    startIdx = static_cast<size_t>(-1);
    endIdx = static_cast<size_t>(-1);
    for (size_t i = 0; i < block.size(); ++i) {
        std::string trimmed = StringUtils::strip(block[i]);
        if (!trimmed.empty() && trimmed[0] == '%') {
            std::string name = trimmed;
            size_t spacePos = name.find(' ');
            if (spacePos != std::string::npos) {
                name = name.substr(0, spacePos);
            }
            if (name == sectionTag) {
                startIdx = i;
                size_t j = i + 1;
                for (; j < block.size(); ++j) {
                    std::string t2 = StringUtils::strip(block[j]);
                    if (!t2.empty() && t2[0] == '%') break;
                }
                endIdx = j; // exclusive
                return true;
            }
        }
    }
    return false;
}

std::vector<std::string> TaskBlockMerger::getSectionElements(const std::vector<std::string>& block, size_t startIdx, size_t endIdx) {
    std::vector<std::string> elems;
    if (startIdx == static_cast<size_t>(-1) || endIdx == static_cast<size_t>(-1) || startIdx >= block.size()) {
        return elems;
    }
    for (size_t i = startIdx + 1; i < endIdx && i < block.size(); ++i) {
        std::string trimmed = StringUtils::strip(block[i]);
        if (!trimmed.empty()) {
            elems.push_back(trimmed);
        }
    }
    return elems;
}

void TaskBlockMerger::replaceSection(std::vector<std::string>& block, size_t startIdx, size_t endIdx, const std::string& headerLine, const std::vector<std::string>& elements) {
    std::vector<std::string> newSection;
    newSection.push_back(headerLine);
    std::string trimmedHeader = StringUtils::strip(headerLine);
    std::string headerTag = trimmedHeader.substr(0, trimmedHeader.find(' ') == std::string::npos ? trimmedHeader.size() : trimmedHeader.find(' '));
    const bool isIndentedSection = (headerTag == "%process" || headerTag == "%preprocess");
    for (const auto& el : elements) {
        if (isIndentedSection) {
            newSection.push_back(std::string("        ") + el);
        } else {
            newSection.push_back(el);
        }
    }
    // Erase old section [startIdx, endIdx)
    if (startIdx != static_cast<size_t>(-1) && endIdx != static_cast<size_t>(-1) && startIdx < endIdx && endIdx <= block.size()) {
        block.erase(block.begin() + static_cast<long>(startIdx), block.begin() + static_cast<long>(endIdx));
        block.insert(block.begin() + static_cast<long>(startIdx), newSection.begin(), newSection.end());
    } else {
        // If no valid old section range, append a new one at the end
        block.insert(block.end(), newSection.begin(), newSection.end());
    }
}

std::vector<std::string> TaskBlockMerger::mergeTwoBlocks(const std::vector<std::string>& block1, const std::vector<std::string>& block2) {
    std::vector<std::string> result = block1;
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
    for (size_t i = 1; i < block2.size(); ++i) {
        const auto& line = block2[i];
        if (line.empty()) continue;
        if (line[0] == '%') {
            std::string sectionName = StringUtils::strip(line);
            size_t spacePos = sectionName.find(' ');
            if (spacePos != std::string::npos) {
                sectionName = sectionName.substr(0, spacePos);
            }
            if (existingSections.find(sectionName) == existingSections.end()) {
                result.push_back(line);
                existingSections.insert(sectionName);
                for (size_t j = i + 1; j < block2.size(); ++j) {
                    const auto& contentLine = block2[j];
                    std::string trimmed = StringUtils::strip(contentLine);
                    if (trimmed.empty()) continue;
                    if (trimmed[0] == '%') break;
                    result.push_back(contentLine);
                }
            }
        }
    }
    // SCS merge for ordered sections
    const std::vector<std::string> orderedTags = {"%process", "%preprocess"};
    for (const auto& tag : orderedTags) {
        size_t s1, e1, s2, e2;
        bool has1 = findSectionRange(result, tag, s1, e1);
        bool has2 = findSectionRange(block2, tag, s2, e2);
        if (has1 && has2) {
            // header preference: keep header line from result (block1)
            std::string header = result[s1];
            auto seq1 = getSectionElements(result, s1, e1);
            auto seq2 = getSectionElements(block2, s2, e2);
            auto mergedSeq = mergeSequences(seq1, seq2);
            replaceSection(result, s1, e1, header, mergedSeq);
        } else if (!has1 && has2) {
            // result lacks the section; append block2's section
            std::string header = block2[s2];
            auto seq = getSectionElements(block2, s2, e2);
            replaceSection(result, static_cast<size_t>(-1), static_cast<size_t>(-1), header, seq);
        }
        // if only has1, keep as-is
    }
    return result;
}

std::string TaskBlockMerger::mergeBlocks(const std::vector<std::string>& blocks) {
    std::vector<std::pair<std::string, std::vector<std::string>>> allTasks;
    for (const auto& block : blocks) {
        std::vector<std::string> tasks = parseTaskBlocks(block);
        for (const auto& task : tasks) {
            std::vector<std::string> lines = StringUtils::split(task, '\n');
            if (lines.empty() || lines[0].empty() || lines[0][0] != '$') continue;
            std::string taskName = StringUtils::strip(lines[0].substr(1));
            allTasks.push_back({taskName, lines});
        }
    }
    std::map<std::string, std::vector<std::vector<std::string>>> groupedTasks;
    std::vector<std::string> taskOrder;
    for (const auto& task : allTasks) {
        const std::string& taskName = task.first;
        const std::vector<std::string>& taskLines = task.second;
        if (std::find(taskOrder.begin(), taskOrder.end(), taskName) == taskOrder.end()) {
            taskOrder.push_back(taskName);
        }
        bool merged = false;
        if (groupedTasks.find(taskName) != groupedTasks.end()) {
            auto& existingGroups = groupedTasks[taskName];
            for (auto& existingGroup : existingGroups) {
                if (canMergeBlocks(existingGroup, taskLines)) {
                    existingGroup = mergeTwoBlocks(existingGroup, taskLines);
                    merged = true;
                    break;
                }
            }
            if (!merged) {
                existingGroups.push_back(taskLines);
            }
        } else {
            groupedTasks[taskName].push_back(taskLines);
        }
    }
    std::vector<std::string> result;
    for (const auto& taskName : taskOrder) {
        if (groupedTasks.find(taskName) != groupedTasks.end()) {
            const auto& taskGroups = groupedTasks[taskName];
            for (size_t i = 0; i < taskGroups.size(); ++i) {
                const auto& taskGroup = taskGroups[i];
                if (taskGroups.size() > 1) {
                    std::string modifiedTaskName = "$" + taskName;
                    if (i > 0) {
                        modifiedTaskName += "_" + std::to_string(i + 1);
                    }
                    result.push_back(modifiedTaskName);
                    for (size_t j = 1; j < taskGroup.size(); ++j) {
                        result.push_back(taskGroup[j]);
                    }
                } else {
                    for (const auto& line : taskGroup) {
                        result.push_back(line);
                    }
                }
                result.push_back("");
            }
        }
    }
    return joinStrings(result, "\n");
}

TemplateManager::TemplateManager(const std::string& templateDir) : templateDir(templateDir) {
    loadTemplates();
}

const std::vector<TaskTemplate>& TemplateManager::getTemplates() const {
    return templates;
}

std::vector<std::string> TemplateManager::getAllVariables() const {
    std::set<std::string> variableSet;
    for (const auto& tmpl : templates) {
        const auto& vars = tmpl.getVariables();
        variableSet.insert(vars.begin(), vars.end());
    }
    return std::vector<std::string>(variableSet.begin(), variableSet.end());
}

std::vector<std::string> TemplateManager::getCategories() const {
    std::set<std::string> categorySet;
    for (const auto& tmpl : templates) {
        categorySet.insert(tmpl.getCategory());
    }
    return std::vector<std::string>(categorySet.begin(), categorySet.end());
}

std::vector<TaskTemplate> TemplateManager::getTemplatesByCategory(const std::string& category) const {
    std::vector<TaskTemplate> result;
    for (const auto& tmpl : templates) {
        if (tmpl.getCategory() == category) {
            result.push_back(tmpl);
        }
    }
    return result;
}

void TemplateManager::loadTemplates() {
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
    std::map<std::string, std::string> config = ConfigUtils::readConfigFile("banetask.conf");
    std::string templatePath = EnvUtils::get("BANETASK_TEMPLATE_PATH",
                              config.count("BANETASK_TEMPLATE_PATH") ? config["BANETASK_TEMPLATE_PATH"] : "./conf/bt_templates");
    TemplateManager manager(templatePath);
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
    std::string mergedContent = TaskBlockMerger::mergeBlocks(templateContents);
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

void generateDefineForFile(const std::string& btFile, const std::string& varTemplateName) {
    // 读取 bt 文件
    std::string btContent;
    if (!PathUtils::readFileToString(btFile, btContent)) {
        std::cerr << "错误: 无法读取文件 " << btFile << std::endl;
        return;
    }

    // 提取变量
    std::regex pattern(R"(\[([^\]]+)\])");
    std::set<std::string> usedVariables;
    std::sregex_iterator iter(btContent.begin(), btContent.end(), pattern);
    std::sregex_iterator end;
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
        std::cout << "文件 " << btFile << " 中没有需要定义的变量" << std::endl;
        return;
    }

    // 加载变量模板
    std::map<std::string, std::string> config = ConfigUtils::readConfigFile("banetask.conf");
    std::string templatePath = EnvUtils::get("BANETASK_TEMPLATE_PATH",
                              config.count("BANETASK_TEMPLATE_PATH") ? config["BANETASK_TEMPLATE_PATH"] : "./conf/bt_templates");
    
    VariableTemplateManager varTemplateManager(templatePath);
    const auto& varTemplates = varTemplateManager.getTemplates();
    
    // 查找指定的变量模板
    const VariableTemplate* targetTemplate = nullptr;
    for (const auto& tmpl : varTemplates) {
        if (tmpl.getName() == varTemplateName) {
            targetTemplate = &tmpl;
            break;
        }
    }

    if (!targetTemplate) {
        std::cerr << "错误: 未找到变量模板 '" << varTemplateName << "'" << std::endl;
        return;
    }

    // 获取变量值
    const auto& templateVars = targetTemplate->getVariables();
    std::map<std::string, std::string> variables;
    for (const auto& var : usedVariables) {
        if (templateVars.count(var)) {
            variables[var] = templateVars.at(var);
        } else {
            variables[var] = "";
        }
    }

    // 生成 define 部分
    std::vector<std::string> defineLines;
    defineLines.push_back("define:");
    for (const auto& var : usedVariables) {
        std::string value = variables.count(var) ? variables[var] : "";
        if (value.empty()) {
            defineLines.push_back("  " + var + ": ");
        } else if (value.find('\n') != std::string::npos) {
            defineLines.push_back("  " + var + ": |");
            std::vector<std::string> lines = StringUtils::split(value, '\n');
            for (const auto& line : lines) {
                defineLines.push_back("    " + line);
            }
        } else if (value.find_first_of(":{}[]#,&*!|>'\"%@`") != std::string::npos) {
            defineLines.push_back("  " + var + ": \"" + value + "\"");
        } else {
            defineLines.push_back("  " + var + ": " + value);
        }
    }
    std::string defineSection = StringUtils::join(defineLines, "\n");

    // 检查文件是否已经有 define 部分
    std::vector<std::string> lines = StringUtils::split(btContent, '\n');
    size_t defineLineIdx = std::string::npos;
    
    // 查找 define: 所在的行
    for (size_t i = 0; i < lines.size(); i++) {
        std::string line = StringUtils::strip(lines[i]);
        if (line == "define:") {
            defineLineIdx = i;
            break;
        }
    }
    
    std::string newContent;
    if (defineLineIdx != std::string::npos) {
        // 如果已有 define 部分，替换它
        // 从 define: 行之后查找结束位置（空行或 $ 开头的任务块）
        size_t endLineIdx = defineLineIdx + 1;
        for (; endLineIdx < lines.size(); endLineIdx++) {
            std::string line = StringUtils::strip(lines[endLineIdx]);
            if (line.empty() || (line.length() > 0 && line[0] == '$')) {
                break;
            }
        }
        
        // 重建文件内容
        std::vector<std::string> newLines;
        // 添加 define 之前的内容
        for (size_t i = 0; i < defineLineIdx; i++) {
            newLines.push_back(lines[i]);
        }
        // 添加新的 define 部分
        std::vector<std::string> defineLines = StringUtils::split(defineSection, '\n');
        newLines.insert(newLines.end(), defineLines.begin(), defineLines.end());
        // 添加空行
        newLines.push_back("");
        // 添加 define 之后的内容（跳过原来的 define 部分）
        for (size_t i = endLineIdx; i < lines.size(); i++) {
            newLines.push_back(lines[i]);
        }
        
        newContent = StringUtils::join(newLines, "\n");
    } else {
        // 如果没有 define 部分，添加到文件开头
        newContent = defineSection + "\n\n" + btContent;
    }

    // 写入文件
    if (PathUtils::writeStringToFile(btFile, newContent)) {
        std::cout << "已为文件 " << btFile << " 生成 define 部分（使用变量模板: " << varTemplateName << "）" << std::endl;
    } else {
        std::cerr << "错误: 无法写入文件 " << btFile << std::endl;
    }
}

} // namespace btool


