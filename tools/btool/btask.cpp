#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <sstream>
#include <experimental/filesystem>
#include <algorithm>
#include <fnmatch.h>
#include "utils/TaskUtils.h"
#include "utils/PathUtils.h"
#include "utils/ConfigUtils.h"
#include "utils/EnvUtils.h"
#include "utils/StringUtils.h"
#include "Test.h"
#include "Project.h"
#include "Templates.h"
#include "Interactive.h"
#include "Updater.h"

namespace btool {

namespace fs = std::experimental::filesystem;

// -----------------------------
// Projbt batch executor/collector
// -----------------------------

static bool endsWith(const std::string& s, const std::string& suffix) {
    if (suffix.size() > s.size()) return false;
    return s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

static std::string joinTokens(const std::vector<std::string>& tokens, const std::string& sep = " ") {
    std::ostringstream oss;
    for (size_t i = 0; i < tokens.size(); ++i) {
        if (i) oss << sep;
        oss << tokens[i];
    }
    return oss.str();
}

static std::string normalizeToSlash(std::string s) {
    for (auto& c : s) {
        if (c == '\\') c = '/';
    }
    // drop leading "./" (may appear in interactive input)
    while (s.size() >= 2 && s[0] == '.' && s[1] == '/') {
        s = s.substr(2);
    }
    // drop leading '/' (treat as relative)
    while (!s.empty() && s.front() == '/') {
        s.erase(s.begin());
    }
    return s;
}

// Like PathUtils::listFiles(), but supports patterns with path separators (e.g. "plot/*.png")
// relative to rootDir.
//
// Implementation detail:
//   - If pattern has no '/', fallback to PathUtils::listFiles(rootDir, pattern)
//   - If pattern has '/', we recursively walk rootDir and match each relative path by fnmatch()
//     with FNM_PATHNAME so '*' won't cross directory separators.
static std::vector<std::string> listFilesByGlob(const std::string& rootDir, const std::string& rawPattern) {
    std::vector<std::string> result;
    if (rawPattern.empty()) return result;

    std::string pat = normalizeToSlash(rawPattern);

    // trailing '/' means directory-only collect
    bool dirOnly = false;
    while (!pat.empty() && pat.back() == '/') {
        dirOnly = true;
        pat.pop_back();
    }
    if (pat.empty()) return result;

    bool needsRecursive = (pat.find('/') != std::string::npos);
    if (!needsRecursive) {
        result = PathUtils::listFiles(rootDir, pat);
        if (dirOnly) {
            std::vector<std::string> filtered;
            for (const auto& name : result) {
                std::string full = PathUtils::joinPath(rootDir, name);
                if (PathUtils::directoryExists(full)) {
                    filtered.push_back(name);
                }
            }
            result.swap(filtered);
        }
        return result;
    }

    fs::path root(rootDir);
    if (!fs::exists(root) || !fs::is_directory(root)) {
        return result;
    }

    std::string rootPrefix = root.string();
    if (!rootPrefix.empty() && rootPrefix.back() != fs::path::preferred_separator) {
        rootPrefix.push_back(fs::path::preferred_separator);
    }

    try {
        for (auto it = fs::recursive_directory_iterator(root); it != fs::recursive_directory_iterator(); ++it) {
            const fs::path& p = it->path();
            std::string pStr = p.string();

            std::string relStr;
            if (pStr.rfind(rootPrefix, 0) == 0) {
                relStr = pStr.substr(rootPrefix.size());
            } else {
                relStr = p.filename().string();
            }
            relStr = normalizeToSlash(relStr);

            if (fnmatch(pat.c_str(), relStr.c_str(), FNM_PATHNAME) != 0) {
                continue;
            }
            if (dirOnly && !fs::is_directory(p)) {
                continue;
            }
            result.push_back(relStr);
        }
    } catch (const std::exception&) {
        // Best-effort: ignore traversal errors
    }

    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

static std::string addSuffixToFilename(const std::string& name, const std::string& suffix) {
    fs::path p(name);
    std::string ext = p.extension().string();
    // For files without extension (or dotfiles like .bashrc), extension() is empty.
    if (ext.empty()) {
        return p.filename().string() + suffix;
    }
    return p.stem().string() + suffix + ext;
}

static bool copyRecursive(const fs::path& src, const fs::path& dst, bool overwrite) {
    try {
        if (!fs::exists(src)) {
            return false;
        }
        // Handle file/symlink
        if (fs::is_regular_file(src) || fs::is_symlink(src)) {
            if (overwrite && fs::exists(dst)) {
                fs::remove(dst);
            }
            fs::create_directories(dst.parent_path());
            fs::copy_file(src, dst, fs::copy_options::overwrite_existing);
            return true;
        }

        // Handle directory
        if (fs::is_directory(src)) {
            if (overwrite && fs::exists(dst)) {
                fs::remove_all(dst);
            }
            fs::create_directories(dst);

            // std::experimental::filesystem::path 在部分编译器/标准库实现中缺少 lexically_relative()
            // 这里用字符串前缀裁剪的方式构造相对路径。
            std::string srcPrefix = src.string();
            if (!srcPrefix.empty() && srcPrefix.back() != fs::path::preferred_separator) {
                srcPrefix.push_back(fs::path::preferred_separator);
            }

            for (auto it = fs::recursive_directory_iterator(src); it != fs::recursive_directory_iterator(); ++it) {
                const fs::path& p = it->path();
                std::string pStr = p.string();
                std::string relStr;
                if (pStr.rfind(srcPrefix, 0) == 0) {
                    relStr = pStr.substr(srcPrefix.size());
                } else {
                    relStr = p.filename().string();
                }
                fs::path target = dst / fs::path(relStr);
                if (fs::is_directory(p)) {
                    fs::create_directories(target);
                } else if (fs::is_regular_file(p)) {
                    fs::create_directories(target.parent_path());
                    fs::copy_file(p, target, fs::copy_options::overwrite_existing);
                } else if (fs::is_symlink(p)) {
                    // Best-effort: copy symlink as symlink
                    try {
                        fs::path linkTarget = fs::read_symlink(p);
                        fs::create_directories(target.parent_path());
                        fs::create_symlink(linkTarget, target);
                    } catch (...) {
                        // ignore symlink copy failures
                    }
                }
            }
            return true;
        }
    } catch (const std::exception&) {
        return false;
    }
    return false;
}

struct ProjbtCliOptions {
    std::string projbtFile;
    std::string taskName;                 // block directory name (e.g. opt/soc)
    std::string execCommand;              // command to execute inside each block dir
    std::vector<std::string> collectPatterns; // glob patterns (e.g. soc*.png)
    bool dryRun = false;
};

static bool isProjbtFlag(const std::string& a) {
    static const std::set<std::string> kFlags = {
        "-n", "--name", "--exec", "--collect", "--dry-run", "-h", "--help"
    };
    return kFlags.count(a) > 0;
}

static void printProjbtUsage(const std::string& programName) {
    std::cout << "\nProjBT 批处理模式:\n";
    std::cout << "  " << programName << " <xxx.projbt> -n <taskname> [--exec <cmd>] [--collect <glob...>] [--dry-run]\n";
    std::cout << "\n说明:\n";
    std::cout << "  - 读取 .projbt，定位其所在目录为项目根目录。\n";
    std::cout << "  - 自动遍历项目根目录下每个分子(包含 .bt 的子目录)。\n";
    std::cout << "  - 在每个分子目录下进入对应 block 目录(<taskname>)执行命令或收集文件。\n";
    std::cout << "\n选项:\n";
    std::cout << "  -n, --name <taskname>     指定任务块/目录名，例如 opt, soc\n";
    std::cout << "  --exec <cmd>              在每个分子/<taskname> 目录中执行命令\n";
    std::cout << "  --collect <glob...>       收集匹配的文件/目录到 <projbt_dir>/results，并自动追加 _<moleculename> 后缀\n";
    std::cout << "                           glob 支持相对路径（含路径分隔符），例如：\n";
    std::cout << "                           --collect 'plot/*.png'\n";
    std::cout << "                           可一次给多个 glob（空格分隔），建议用引号包裹：\n";
    std::cout << "                           --collect 'soc*.png plot/*.png *.txt'\n";
    std::cout << "  --dry-run                 只打印将要执行/收集的内容，不实际执行\n";
    std::cout << "\n示例:\n";
    std::cout << "  " << programName << " 123.projbt -n opt --exec 'cat opt*.log'\n";
    std::cout << "  " << programName << " 123.projbt -n soc --collect 'soc*.png'\n";
    std::cout << "  " << programName << " 123.projbt -n soc --collect 'plot/*.png'\n";
    std::cout << std::endl;
}

static bool parseProjbtArgs(int argc, char* argv[], ProjbtCliOptions& opt) {
    if (argc < 2) return false;
    opt.projbtFile = argv[1];

    for (int i = 2; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "-h" || a == "--help") {
            return false;
        } else if (a == "--dry-run") {
            opt.dryRun = true;
        } else if (a == "-n" || a == "--name") {
            if (i + 1 >= argc) {
                std::cerr << "错误: -n/--name 需要一个参数" << std::endl;
                return false;
            }
            opt.taskName = argv[++i];
        } else if (a == "--exec") {
            if (i + 1 >= argc) {
                std::cerr << "错误: --exec 需要一个参数" << std::endl;
                return false;
            }
            std::vector<std::string> tokens;
            tokens.push_back(argv[++i]);
            while (i + 1 < argc) {
                std::string next = argv[i + 1];
                if (isProjbtFlag(next)) break;
                tokens.push_back(next);
                ++i;
            }
            opt.execCommand = joinTokens(tokens, " ");
        } else if (a == "--collect") {
            if (i + 1 >= argc) {
                std::cerr << "错误: --collect 需要一个参数" << std::endl;
                return false;
            }
            std::vector<std::string> tokens;
            tokens.push_back(argv[++i]);
            while (i + 1 < argc) {
                std::string next = argv[i + 1];
                if (isProjbtFlag(next)) break;
                tokens.push_back(next);
                ++i;
            }
            // allow multiple globs split by whitespace
            std::string joined = joinTokens(tokens, " ");
            std::vector<std::string> pats = StringUtils::split(joined, ' ');
            for (const auto& p : pats) {
                std::string t = StringUtils::trim(p);
                if (!t.empty()) opt.collectPatterns.push_back(t);
            }
        } else {
            std::cerr << "未知参数: " << a << std::endl;
            return false;
        }
    }

    return true;
}

static int runProjbtMode(ProjbtCliOptions opt, const std::string& programName) {
    // normalize paths
    std::string projbtAbs = PathUtils::getAbsolutePath(opt.projbtFile);
    if (!PathUtils::fileExists(projbtAbs)) {
        std::cerr << "错误: .projbt 文件不存在: " << projbtAbs << std::endl;
        return 1;
    }
    std::string projectDir = PathUtils::getDirname(projbtAbs);

    if (opt.taskName.empty()) {
        std::cerr << "错误: 需要 -n/--name 指定任务块名称" << std::endl;
        printProjbtUsage(programName);
        return 1;
    }

    // validate task name exists in projbt
    std::vector<std::string> blocks = TaskUtils::parseTaskBlocks(projbtAbs);
    bool found = false;
    for (const auto& b : blocks) {
        if (b == opt.taskName) { found = true; break; }
    }
    if (!found) {
        std::cerr << "错误: 在 .projbt 中未找到任务块 $" << opt.taskName << std::endl;
        if (!blocks.empty()) {
            std::cerr << "可用任务块: ";
            for (size_t i = 0; i < blocks.size(); ++i) {
                if (i) std::cerr << ", ";
                std::cerr << blocks[i];
            }
            std::cerr << std::endl;
        }
        return 1;
    }

    // interactive if neither exec nor collect specified
    if (opt.execCommand.empty() && opt.collectPatterns.empty()) {
        std::cout << "\nOperation:" << std::endl;
        std::cout << "  1. Exec some command" << std::endl;
        std::cout << "  2. Collect results" << std::endl;
        std::cout << "Choice(1/2): ";
        std::string choice;
        std::getline(std::cin, choice);
        if (choice == "1") {
            std::cout << "Command? ";
            std::getline(std::cin, opt.execCommand);
        } else if (choice == "2") {
            std::cout << "Collect glob(s)? (e.g. 'soc*.png plot/*.png *.txt'): ";
            std::string pats;
            std::getline(std::cin, pats);
            std::vector<std::string> sp = StringUtils::split(pats, ' ');
            for (const auto& p : sp) {
                std::string t = StringUtils::trim(p);
                if (!t.empty()) opt.collectPatterns.push_back(t);
            }
        } else {
            std::cerr << "Invalid choice, exiting." << std::endl;
            return 1;
        }
    }

    if (!opt.execCommand.empty() && !opt.collectPatterns.empty()) {
        std::cerr << "错误: --exec 和 --collect 不能同时使用（请二选一）" << std::endl;
        return 1;
    }
    if (opt.execCommand.empty() && opt.collectPatterns.empty()) {
        std::cerr << "错误: 未提供 --exec 或 --collect" << std::endl;
        return 1;
    }

    std::vector<std::string> taskDirs = TaskUtils::findTaskDirectories(projectDir);
    if (taskDirs.empty()) {
        std::cerr << "错误: 在项目目录中未找到任何分子任务目录: " << projectDir << std::endl;
        return 1;
    }

    if (!opt.execCommand.empty()) {
        std::cout << "\n[ProjBT Exec]" << std::endl;
        std::cout << "  projbt : " << projbtAbs << std::endl;
        std::cout << "  task   : " << opt.taskName << std::endl;
        std::cout << "  command: " << opt.execCommand << (opt.dryRun ? "  (dry-run)" : "") << std::endl;
        std::cout << std::endl;

        int successCount = 0;
        int totalCount = 0;
        for (const auto& dir : taskDirs) {
            std::string molName = PathUtils::getBasename(dir);
            std::string blockDir = PathUtils::joinPath(dir, opt.taskName);
            totalCount++;
            if (!PathUtils::directoryExists(blockDir)) {
                std::cout << "[skip] " << molName << " : " << blockDir << " (not found)" << std::endl;
                continue;
            }
            std::cout << "\n>>> [" << molName << "] " << blockDir << std::endl;
            if (opt.dryRun) {
                std::cout << "$ " << opt.execCommand << std::endl;
                successCount++;
                continue;
            }
            std::cout << "$ " << opt.execCommand << std::endl;
            if (TaskUtils::executeCommand(blockDir, opt.execCommand)) {
                successCount++;
            } else {
                std::cerr << "Warning: command failed in " << blockDir << std::endl;
            }
        }
        std::cout << "\nSuccessfully executed " << successCount << "/" << totalCount << " blocks." << std::endl;
        return (successCount == totalCount) ? 0 : 2;
    }

    // collect mode
    std::string resultsDir = PathUtils::joinPath(projectDir, "results");
    if (!PathUtils::directoryExists(resultsDir)) {
        if (!PathUtils::createDirectory(resultsDir, true)) {
            std::cerr << "错误: 无法创建 results 目录: " << resultsDir << std::endl;
            return 1;
        }
    }

    std::cout << "\n[ProjBT Collect]" << std::endl;
    std::cout << "  projbt  : " << projbtAbs << std::endl;
    std::cout << "  task    : " << opt.taskName << std::endl;
    std::cout << "  patterns: " << joinTokens(opt.collectPatterns, " ") << (opt.dryRun ? "  (dry-run)" : "") << std::endl;
    std::cout << "  results : " << resultsDir << std::endl;
    std::cout << std::endl;

    int copied = 0;
    int missed = 0;

    for (const auto& dir : taskDirs) {
        std::string molName = PathUtils::getBasename(dir);
        std::string blockDir = PathUtils::joinPath(dir, opt.taskName);
        if (!PathUtils::directoryExists(blockDir)) {
            std::cout << "[skip] " << molName << " : " << blockDir << " (not found)" << std::endl;
            missed++;
            continue;
        }

        for (const auto& pat : opt.collectPatterns) {
            std::vector<std::string> matches = listFilesByGlob(blockDir, pat);
            if (matches.empty()) {
                std::cout << "[miss] " << molName << " : " << blockDir << " / " << pat << std::endl;
                continue;
            }
            for (const auto& m : matches) {
                std::string srcPath = PathUtils::joinPath(blockDir, m);
                fs::path src(srcPath);
                std::string suffix = "_" + molName;

                std::string outName;
                if (fs::is_directory(src)) {
                    outName = fs::path(m).filename().string() + suffix;
                } else {
                    outName = addSuffixToFilename(fs::path(m).filename().string(), suffix);
                }

                fs::path dst = fs::path(resultsDir) / outName;
                std::cout << "[copy] " << srcPath << " -> " << dst.string() << std::endl;
                if (!opt.dryRun) {
                    if (copyRecursive(src, dst, true)) {
                        copied++;
                    } else {
                        std::cerr << "Warning: failed to copy " << srcPath << std::endl;
                    }
                } else {
                    copied++;
                }
            }
        }
    }

    std::cout << "\nCollected " << copied << " item(s) into " << resultsDir << "." << std::endl;
    if (missed > 0) {
        std::cout << "Note: " << missed << " molecule(s) missing block directory '" << opt.taskName << "'." << std::endl;
    }
    return 0;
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

    // 新增：基于 .projbt 的批处理执行/收集
    printProjbtUsage(programName);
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
    }

    // --- New: projbt batch mode ---
    // Usage: btask xxx.projbt -n <taskname> [--exec <cmd>] [--collect <glob...>]
    if (!arg.empty() && arg[0] != '-' && btool::endsWith(arg, ".projbt")) {
        btool::ProjbtCliOptions opt;
        bool ok = btool::parseProjbtArgs(argc, argv, opt);
        bool wantsHelp = false;
        for (int i = 2; i < argc; ++i) {
            std::string a = argv[i];
            if (a == "-h" || a == "--help") {
                wantsHelp = true;
                break;
            }
        }
        if (!ok) {
            btool::printProjbtUsage(argv[0]);
            return wantsHelp ? 0 : 1;
        }
        return btool::runProjbtMode(opt, argv[0]);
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


