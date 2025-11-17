// 模板与合并模块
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

namespace btool {

namespace fs = std::experimental::filesystem;

class TaskTemplate {
private:
    std::string name;
    std::string content;
    std::string category;
    std::vector<std::string> variables;
    std::map<std::string, std::string> taskBlocks;
    
    std::string joinStrings(const std::vector<std::string>& strings, const std::string& delimiter) const;
    std::vector<std::string> extractVariables() const;
    std::map<std::string, std::string> parseTaskBlocks() const;
    
public:
    TaskTemplate(const std::string& name, const std::string& content, const std::string& category = "");
    
    const std::string& getName() const;
    const std::string& getContent() const;
    const std::string& getCategory() const;
    const std::vector<std::string>& getVariables() const;
    const std::map<std::string, std::string>& getTaskBlocks() const;
    
    std::string render() const;
};

class TaskBlockMerger {
private:
    static std::string joinStrings(const std::vector<std::string>& strings, const std::string& delimiter);
    static std::vector<std::string> splitString(const std::string& str, const std::string& delimiter);
    static std::vector<std::string> parseTaskBlocks(const std::string& content);
    static std::string extractSource(const std::vector<std::string>& lines);
    static std::string extractKeywords(const std::vector<std::string>& lines);
    static bool canMergeBlocks(const std::vector<std::string>& block1, const std::vector<std::string>& block2);
    static std::vector<std::string> mergeTwoBlocks(const std::vector<std::string>& block1, const std::vector<std::string>& block2);
    
    // SCS merge helpers for ordered sections like %process and %preprocess
    static std::vector<std::string> mergeSequences(const std::vector<std::string>& a, const std::vector<std::string>& b);
    static bool findSectionRange(const std::vector<std::string>& block, const std::string& sectionTag, size_t& startIdx, size_t& endIdx);
    static std::vector<std::string> getSectionElements(const std::vector<std::string>& block, size_t startIdx, size_t endIdx);
    static void replaceSection(std::vector<std::string>& block, size_t startIdx, size_t endIdx, const std::string& headerLine, const std::vector<std::string>& elements);
    
public:
    static std::string mergeBlocks(const std::vector<std::string>& blocks);
};

class TemplateManager {
private:
    fs::path templateDir;
    std::vector<TaskTemplate> templates;
    
    void loadTemplates();
    
public:
    TemplateManager(const std::string& templateDir);
    
    const std::vector<TaskTemplate>& getTemplates() const;
    
    std::vector<std::string> getAllVariables() const;
    std::vector<std::string> getCategories() const;
    std::vector<TaskTemplate> getTemplatesByCategory(const std::string& category) const;
};

void listTemplates(TemplateManager& manager);
void listTemplatesByCategory(TemplateManager& manager);
void mergeTemplates(const std::vector<std::string>& templateNames, const std::string& outputFile);
void generateDefineForFile(const std::string& btFile, const std::string& varTemplateName);

} // namespace btool


