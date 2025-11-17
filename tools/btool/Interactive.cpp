#include "Interactive.h"

#include <algorithm>
#include <cstdlib>
#include <unistd.h>
#ifndef _WIN32
#include <termios.h>
#else
#include <conio.h>
#endif

namespace btool {

void TerminalUtils::clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void TerminalUtils::hideCursor() {
    std::cout << "\033[?25l" << std::flush;
}

void TerminalUtils::showCursor() {
    std::cout << "\033[?25h" << std::flush;
}

void TerminalUtils::moveCursor(int row, int col) {
    std::cout << "\033[" << row << ";" << col << "H" << std::flush;
}

int TerminalUtils::getChar() {
#ifdef _WIN32
    return _getch();
#else
    struct termios old, new_;
    tcgetattr(STDIN_FILENO, &old);
    new_ = old;
    new_.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &new_);

    int ch = getchar();

    if (ch == 27) {
        ch = getchar();
        if (ch == 91) {
            ch = getchar();
            switch (ch) {
                case 65: ch = 1001; break;
                case 66: ch = 1002; break;
                case 67: ch = 1003; break;
                case 68: ch = 1004; break;
                default: ch = 27; break;
            }
        } else {
            ch = 27;
        }
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &old);
    return ch;
#endif
}

void TerminalUtils::updateScrollOffset(int currentIndex, int totalItems, int& displayOffset, int maxDisplayLines) {
    if (currentIndex < displayOffset) {
        displayOffset = currentIndex;
    } else if (currentIndex >= displayOffset + maxDisplayLines) {
        displayOffset = currentIndex - maxDisplayLines + 1;
    }
    if (displayOffset < 0) displayOffset = 0;
    int maxOffset = totalItems - maxDisplayLines;
    if (maxOffset < 0) maxOffset = 0;
    if (displayOffset > maxOffset) displayOffset = maxOffset;
}

VariableTemplate::VariableTemplate(const std::string& name, const std::string& description)
    : name(name), description(description) {}

const std::string& VariableTemplate::getName() const {
    return name;
}

const std::string& VariableTemplate::getDescription() const {
    return description;
}

const std::map<std::string, std::string>& VariableTemplate::getVariables() const {
    return variables;
}

void VariableTemplate::setName(const std::string& n) {
    name = n;
}

void VariableTemplate::setDescription(const std::string& d) {
    description = d;
}

void VariableTemplate::addVariable(const std::string& key, const std::string& value) {
    variables[key] = value;
}

VariableTemplate VariableTemplate::parseFromYaml(const std::string& content) {
    VariableTemplate tmpl;
    std::vector<std::string> lines = StringUtils::split(content, '\n');

    bool inVariables = false;
    for (const auto& line : lines) {
        std::string trimmed = StringUtils::strip(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        if (!inVariables) {
            if (trimmed.find("name:") == 0) {
                std::string value = StringUtils::strip(trimmed.substr(5));
                if (value.size() >= 2) {
                    if ((value[0] == '"' && value.back() == '"') ||
                        (value[0] == '\'' && value.back() == '\'')) {
                        value = value.substr(1, value.size() - 2);
                    }
                }
                tmpl.setName(value);
            } else if (trimmed.find("description:") == 0) {
                std::string value = StringUtils::strip(trimmed.substr(12));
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
            if (trimmed.empty()) continue;
            if (!line.empty() && (line[0] == ' ' || line[0] == '\t')) {
                size_t colonPos = trimmed.find(':');
                if (colonPos != std::string::npos) {
                    std::string key = StringUtils::strip(trimmed.substr(0, colonPos));
                    std::string value = StringUtils::strip(trimmed.substr(colonPos + 1));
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
                inVariables = false;
            }
        }
    }
    return tmpl;
}

VariableTemplateManager::VariableTemplateManager(const std::string& dir) : templateDir(dir) {
    loadTemplates();
}

const std::vector<VariableTemplate>& VariableTemplateManager::getTemplates() const {
    return templates;
}

void VariableTemplateManager::loadTemplates() {
    templates.clear();
    if (!fs::exists(templateDir) || !fs::is_directory(templateDir)) {
        return;
    }
    for (const auto& entry : fs::recursive_directory_iterator(templateDir)) {
        if (entry.path().extension() == ".yaml" || entry.path().extension() == ".yml") {
            try {
                std::string content;
                if (PathUtils::readFileToString(entry.path().string(), content)) {
                    VariableTemplate tmpl = VariableTemplate::parseFromYaml(content);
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

InteractiveTemplateSelector::InteractiveTemplateSelector(TemplateManager& mgr, const std::string& templateDir)
    : manager(mgr), varTemplateManager(templateDir), currentIndex(0), currentCategory(0),
      categories(manager.getCategories()), showingPreview(false), showingVariableTemplates(false),
      currentVarTemplateIndex(0), displayOffset(0), varDisplayOffset(0) {
    for (const auto& category : categories) {
        auto categoryTemplates = manager.getTemplatesByCategory(category);
        allTemplates.insert(allTemplates.end(), categoryTemplates.begin(), categoryTemplates.end());
    }
}

void InteractiveTemplateSelector::run() {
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

void InteractiveTemplateSelector::updateDisplayOffset() {
    TerminalUtils::updateScrollOffset(currentIndex, allTemplates.size(), displayOffset, MAX_DISPLAY_LINES);
}

void InteractiveTemplateSelector::updateVarDisplayOffset() {
    const auto& varTemplates = varTemplateManager.getTemplates();
    TerminalUtils::updateScrollOffset(currentVarTemplateIndex, varTemplates.size(), varDisplayOffset, MAX_DISPLAY_LINES);
}

void InteractiveTemplateSelector::displayTemplateList() {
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
    int startIndex = displayOffset;
    int endIndex = std::min(displayOffset + MAX_DISPLAY_LINES, static_cast<int>(allTemplates.size()));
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
        if (!tmpl.getVariables().empty()) {
            std::cout << " [变量: " << tmpl.getVariables().size() << "]";
        }
        std::cout << "\n";
    }
    if (displayOffset > 0) {
        std::cout << "  ↑ 还有更多项目\n";
    }
    if (endIndex < static_cast<int>(allTemplates.size())) {
        std::cout << "  ↓ 还有更多项目\n";
    }
    std::cout << "\n操作说明:\n";
    std::cout << "  ↑/↓  移动光标\n";
    std::cout << "  Space 选择/取消模板\n";
    std::cout << "  p     预览已选模板\n";
    std::cout << "  v     设置变量\n";
    std::cout << "  t     选择变量模板\n";
    std::cout << "  Enter 生成任务文件\n";
    std::cout << "  q     退出\n";
}

void InteractiveTemplateSelector::displayPreview() {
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
    std::cout << "  t     选择变量模板\n";
    std::cout << "  Enter 生成任务文件\n";
    std::cout << "  q     退出\n";
}

void InteractiveTemplateSelector::displayVariableTemplates() {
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
        int endIndex = std::min(varDisplayOffset + MAX_DISPLAY_LINES, static_cast<int>(varTemplates.size()));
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
        if (varDisplayOffset > 0) {
            std::cout << "\n  ↑ 还有更多项目\n";
        }
        if (endIndex < static_cast<int>(varTemplates.size())) {
            std::cout << "  ↓ 还有更多项目\n";
        }
    }
    std::cout << "\n操作说明:\n";
    std::cout << "  ↑/↓  移动光标\n";
    std::cout << "  Enter 应用选中的变量模板\n";
    std::cout << "  Esc   返回主界面\n";
    std::cout << "  q     退出\n";
}

bool InteractiveTemplateSelector::handleInput(int key) {
    if (showingPreview) {
        switch (key) {
            case 27:
                showingPreview = false;
                return true;
            case 'v':
            case 'V':
                setVariables();
                return true;
            case 't':
            case 'T':
                showingVariableTemplates = true;
                return true;
            case 13:
            case 10:
                generateTaskFile();
                return true;
            case 'q':
            case 'Q':
                return false;
            default:
                break;
        }
    } else if (showingVariableTemplates) {
        switch (key) {
            case 27:
                showingVariableTemplates = false;
                return true;
            case 1001:
            case 'k': {
                const auto& varTemplates = varTemplateManager.getTemplates();
                if (currentVarTemplateIndex > 0) {
                    currentVarTemplateIndex--;
                    updateVarDisplayOffset();
                }
                return true;
            }
            case 1002:
            case 'j': {
                const auto& varTemplates = varTemplateManager.getTemplates();
                if (currentVarTemplateIndex < static_cast<int>(varTemplates.size()) - 1) {
                    currentVarTemplateIndex++;
                    updateVarDisplayOffset();
                }
                return true;
            }
            case 13:
            case 10:
                applyVariableTemplate();
                return true;
            case 'q':
            case 'Q':
                return false;
            default:
                break;
        }
    } else {
        switch (key) {
            case 1001:
            case 'k':
                if (currentIndex > 0) {
                    currentIndex--;
                    updateDisplayOffset();
                }
                return true;
            case 1002:
            case 'j':
                if (currentIndex < static_cast<int>(allTemplates.size()) - 1) {
                    currentIndex++;
                    updateDisplayOffset();
                }
                return true;
            case ' ':
                toggleCurrentTemplate();
                return true;
            case 'p':
            case 'P':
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
            case 13:
            case 10:
                generateTaskFile();
                return true;
            case 'q':
            case 'Q':
                return false;
            default:
                break;
        }
    }
    return true;
}

void InteractiveTemplateSelector::toggleCurrentTemplate() {
    if (currentIndex >= 0 && currentIndex < static_cast<int>(allTemplates.size())) {
        const std::string& templateName = allTemplates[currentIndex].getName();
        auto it = std::find(selectedTemplates.begin(), selectedTemplates.end(), templateName);
        if (it != selectedTemplates.end()) {
            selectedTemplates.erase(it);
        } else {
            selectedTemplates.push_back(templateName);
        }
    }
}

void InteractiveTemplateSelector::showPreview() {
    updatePreview();
    showingPreview = true;
}

void InteractiveTemplateSelector::updatePreview() {
    if (selectedTemplates.empty()) {
        previewContent = "没有选择任何模板";
        return;
    }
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
    std::string defineSection = generateDefineSection();
    if (!defineSection.empty()) {
        previewContent = defineSection + "\n\n" + mergedContent;
    } else {
        previewContent = mergedContent;
    }
}

std::string InteractiveTemplateSelector::generateDefineSection() {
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
    std::regex pattern(R"(\[([^\]]+)\])");
    std::set<std::string> usedVariables;
    std::sregex_iterator iter(mergedContent.begin(), mergedContent.end(), pattern);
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
        return "";
    }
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
    return StringUtils::join(defineLines, "\n");
}

void InteractiveTemplateSelector::setVariables() {
    TerminalUtils::showCursor();
    TerminalUtils::clearScreen();
    std::cout << "=== 设置变量 ===\n\n";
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
    updatePreview();
    TerminalUtils::hideCursor();
}

void InteractiveTemplateSelector::generateTaskFile() {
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
    if (filename.find(".bt") == std::string::npos) {
        filename += ".bt";
    }
    updatePreview();
    if (PathUtils::writeStringToFile(filename, previewContent)) {
        std::cout << "\n任务文件已生成: " << filename << "\n";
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
        TerminalUtils::showCursor();
        exit(0);
    }
    TerminalUtils::hideCursor();
}

void InteractiveTemplateSelector::applyVariableTemplate() {
    const auto& varTemplates = varTemplateManager.getTemplates();
    if (currentVarTemplateIndex >= 0 && currentVarTemplateIndex < static_cast<int>(varTemplates.size())) {
        const auto& tmpl = varTemplates[currentVarTemplateIndex];
        const auto& templateVars = tmpl.getVariables();
        for (const auto& var : templateVars) {
            variables[var.first] = var.second;
        }
        updatePreview();
        showingVariableTemplates = false;
    }
}

void startInteractiveMode() {
    std::map<std::string, std::string> config = ConfigUtils::readConfigFile("banetask.conf");
    std::string templatePath = EnvUtils::get("BANETASK_TEMPLATE_PATH",
                              config.count("BANETASK_TEMPLATE_PATH") ? config["BANETASK_TEMPLATE_PATH"] : "./conf/bt_templates");
    TemplateManager manager(templatePath);
    if (manager.getTemplates().empty()) {
        std::cerr << "错误: 在目录 " << templatePath << " 中未找到任何模板文件" << std::endl;
        return;
    }
    InteractiveTemplateSelector selector(manager, templatePath);
    selector.run();
}

} // namespace btool


