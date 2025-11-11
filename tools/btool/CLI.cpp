#include "CLI.h"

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

} // namespace btool


