// 交互式模板选择模块
#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <regex>
#include <experimental/filesystem>
#include "utils/StringUtils.h"
#include "utils/PathUtils.h"
#include "utils/EnvUtils.h"
#include "utils/ConfigUtils.h"
#include "Templates.h"

namespace btool {

namespace fs = std::experimental::filesystem;

class TerminalUtils {
public:
    static void clearScreen();
    static void hideCursor();
    static void showCursor();
    static void moveCursor(int row, int col);
    static int getChar();
    static void updateScrollOffset(int currentIndex, int totalItems, int& displayOffset, int maxDisplayLines = 20);
};

class VariableTemplate {
private:
    std::string name;
    std::string description;
    std::map<std::string, std::string> variables;
    
public:
    VariableTemplate(const std::string& name = "", const std::string& description = "");
    
    const std::string& getName() const;
    const std::string& getDescription() const;
    const std::map<std::string, std::string>& getVariables() const;
    
    void setName(const std::string& n);
    void setDescription(const std::string& d);
    void addVariable(const std::string& key, const std::string& value);
    
    static VariableTemplate parseFromYaml(const std::string& content);
};

class VariableTemplateManager {
private:
    std::vector<VariableTemplate> templates;
    std::string templateDir;
    
public:
    VariableTemplateManager(const std::string& dir);
    
    const std::vector<VariableTemplate>& getTemplates() const;
    
    void loadTemplates();
};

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
    
    int displayOffset;
    int varDisplayOffset;
    static const int MAX_DISPLAY_LINES = 20;
    
    void updateDisplayOffset();
    void updateVarDisplayOffset();
    
public:
    InteractiveTemplateSelector(TemplateManager& mgr, const std::string& templateDir);
    
    void run();
    
private:
    void displayTemplateList();
    void displayPreview();
    void displayVariableTemplates();
    bool handleInput(int key);
    void toggleCurrentTemplate();
    void showPreview();
    void updatePreview();
    std::string generateDefineSection();
    void setVariables();
    void generateTaskFile();
    void applyVariableTemplate();
};

void startInteractiveMode();

} // namespace btool


