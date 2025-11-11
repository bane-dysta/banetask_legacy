#include "Project.h"

namespace btool {

void batchProcess() {
    std::map<std::string, std::string> config = ConfigUtils::readConfigFile("banetask.conf");
    std::string taskPath = EnvUtils::get("BANETASK_TASK_PATH",
                          config.count("BANETASK_TASK_PATH") ? config["BANETASK_TASK_PATH"] : ".");
    if (taskPath.empty()) {
        std::cerr << "错误：未设置 BANETASK_TASK_PATH 环境变量或配置文件" << std::endl;
        return;
    }
    std::cout << "请输入项目名: ";
    std::string projectName;
    std::getline(std::cin, projectName);
    if (projectName.empty()) {
        std::cerr << "错误：项目名不能为空" << std::endl;
        return;
    }
    fs::path projectPath = fs::path(taskPath) / projectName;
    std::string workDir = fs::current_path().string();
    std::string taskFile = TaskUtils::selectTaskFile(workDir);
    if (taskFile.empty()) {
        return;
    }
    std::cout << "\n使用bt文件: " << fs::path(taskFile).filename().string() << std::endl;
    std::vector<std::string> geomFiles = TaskUtils::collectGeometryFiles(workDir);
    if (geomFiles.empty()) {
        return;
    }
    std::cout << "\n找到 " << geomFiles.size() << " 个几何文件" << std::endl;
    try {
        if (fs::exists(projectPath)) {
            std::cout << "警告：项目目录已存在 " << projectPath.string() << std::endl;
        } else {
            fs::create_directories(projectPath);
            std::cout << "已创建项目目录: " << projectPath.string() << std::endl;
        }
        fs::path projbtFile = projectPath / (projectName + ".projbt");
        if (!fs::exists(projbtFile)) {
            fs::copy(taskFile, projbtFile);
            std::cout << "已创建项目模板文件: " << projbtFile.filename().string() << std::endl;
        } else {
            std::cout << "项目模板文件已存在: " << projbtFile.filename().string() << std::endl;
        }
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

} // namespace btool


