#include <iostream>
#include <string>
#include <vector>
#include <map>
#include "utils/TaskUtils.h"
#include "utils/ConfigUtils.h"
#include "utils/EnvUtils.h"
#include "Test.h"
#include "Project.h"
#include "Templates.h"
#include "Interactive.h"
#include "Updater.h"

namespace btool {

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
    std::cout << "  -v, --variable 为 .bt 文件生成 define 部分（使用变量模板）" << std::endl;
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
    std::cout << "  " << programName << " -v task.bt mytemplate      # 为task.bt生成define部分（使用mytemplate变量模板）" << std::endl;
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

} // namespace btool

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
    } else if (arg == "-v" || arg == "--variable") {
        if (argc < 4) {
            std::cerr << "错误: -v/--variable 需要两个参数：一个 .bt 文件和一个变量模板名" << std::endl;
            return 1;
        }

        std::string btFile;
        std::string varTemplateName;

        // 识别两个参数：一个是 .bt 文件，另一个是变量模板名
        for (int i = 2; i < argc; i++) {
            std::string param = argv[i];
            if (param[0] == '-') {
                std::cerr << "错误: -v/--variable 的参数不能是选项" << std::endl;
                return 1;
            }
            
            // 检查是否是 .bt 文件
            if (param.length() >= 3 && param.substr(param.length() - 3) == ".bt") {
                if (!btFile.empty()) {
                    std::cerr << "错误: 只能指定一个 .bt 文件" << std::endl;
                    return 1;
                }
                btFile = param;
            } else {
                if (!varTemplateName.empty()) {
                    std::cerr << "错误: 只能指定一个变量模板名" << std::endl;
                    return 1;
                }
                varTemplateName = param;
            }
        }

        if (btFile.empty()) {
            std::cerr << "错误: 未找到 .bt 文件" << std::endl;
            return 1;
        }
        if (varTemplateName.empty()) {
            std::cerr << "错误: 未找到变量模板名" << std::endl;
            return 1;
        }

        btool::generateDefineForFile(btFile, varTemplateName);
        return 0;
    } else {
        std::cerr << "未知选项: " << arg << std::endl;
        btool::printUsage(argv[0]);
        return 1;
    }

    return 0;
}


