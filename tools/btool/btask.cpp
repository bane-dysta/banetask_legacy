#include <iostream>
#include <string>
#include <vector>
#include <map>
#include "utils/TaskUtils.h"
#include "utils/ConfigUtils.h"
#include "utils/EnvUtils.h"
#include "CLI.h"
#include "Test.h"
#include "Project.h"
#include "Templates.h"
#include "Interactive.h"
#include "Updater.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        btool::printUsage(argv[0]);
        return 1;
    }

    std::string arg = argv[1];

    if (arg == "-h" || arg == "--help") {
        btool::printUsage(argv[0]);
        return 0;
    } else if (arg == "-r" || arg == "--redo") {
        TaskUtils::redoAllTasks();
        return 0;
    } else if (arg == "-t" || arg == "--test") {
        btool::createTestFiles();
        return 0;
    } else if (arg == "-b" || arg == "--batch") {
        btool::batchProcess();
        return 0;
    } else if (arg == "-i" || arg == "--interactive") {
        btool::startInteractiveMode();
        return 0;
    }

    std::map<std::string, std::string> config = ConfigUtils::readConfigFile("banetask.conf");

    std::string templatePath = EnvUtils::get("BANETASK_TEMPLATE_PATH",
                              config.count("BANETASK_TEMPLATE_PATH") ? config["BANETASK_TEMPLATE_PATH"] : "./conf/bt_templates");

    btool::TemplateManager manager(templatePath);

    if (arg == "-l" || arg == "--list") {
        btool::listTemplates(manager);
        return 0;
    } else if (arg == "-c" || arg == "--category") {
        btool::listTemplatesByCategory(manager);
        return 0;
    } else if (arg == "-m" || arg == "--merge") {
        std::string outputFile = "merged_task.bt";
        std::vector<std::string> templateNames;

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
                    manager = btool::TemplateManager(templatePath);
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

        btool::mergeTemplates(templateNames, outputFile);
        return 0;
    } else if (arg == "-u" || arg == "--update") {
        std::string btFilePath;
        if (argc > 2 && argv[2][0] != '-') {
            btFilePath = argv[2];
        }

        btool::updateMode(btFilePath);
        return 0;
    } else {
        std::cerr << "未知选项: " << arg << std::endl;
        btool::printUsage(argv[0]);
        return 1;
    }

    return 0;
}


