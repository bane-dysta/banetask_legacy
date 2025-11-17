#include "Updater.h"
#include "utils/StringUtils.h"

namespace btool {

void updateMode(const std::string& btFilePath) {
    std::string currentDir = PathUtils::getCurrentDirectory();
    std::string projbtFile = TaskUtils::findProjbtFile(currentDir);
    if (projbtFile.empty()) {
        std::cerr << "No projbt file found in current directory" << std::endl;
        return;
    }
    std::cout << "Found projbt file: " << PathUtils::getBasename(projbtFile) << std::endl;
    std::vector<std::string> taskBlocks = TaskUtils::parseTaskBlocks(projbtFile);
    if (taskBlocks.empty()) {
        std::cerr << "No task blocks found in projbt file" << std::endl;
        return;
    }
    std::cout << "\ntask blocks:" << std::endl;
    for (size_t i = 0; i < taskBlocks.size(); ++i) {
        std::cout << "  " << (i + 1) << ". $" << taskBlocks[i] << std::endl;
    }
    std::vector<int> selectedIndices = TaskUtils::getUserSelection(
        "\nSelect the task blocks to operate:",
        static_cast<int>(taskBlocks.size())
    );
    if (selectedIndices.empty()) {
        std::cout << "No task blocks selected, exiting." << std::endl;
        return;
    }
    std::vector<std::string> selectedBlocks;
    for (int index : selectedIndices) {
        selectedBlocks.push_back(taskBlocks[index]);
    }
    std::cout << "\nSelected task blocks:" << std::endl;
    for (const auto& block : selectedBlocks) {
        std::cout << "  $" << block << std::endl;
    }
    std::cout << "\nOperation:" << std::endl;
    std::cout << "  1 Redo banetask for the selected task blocks (optionally execute comd)" << std::endl;
    std::cout << "  2 Run custom scripts in the matching task directories" << std::endl;
    std::cout << "Choice(1/2): ";
    std::string choice;
    std::getline(std::cin, choice);
    if (choice == "1") {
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
        std::vector<std::string> matchingDirs = TaskUtils::findMatchingDirectories(currentDir, selectedBlocks);
        if (!TaskUtils::executeCommand(currentDir, "banetask " + currentDir)) {
            std::cerr << "Failed to execute banetask!" << std::endl;
            return;
        }
        std::cout << "banetask completed." << std::endl;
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
                        TaskUtils::executeCommand(taskBlockDir, "rm *.bwrk");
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
            std::cout << "\nskip comd." << std::endl;
        }
    } else if (choice == "2") {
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
        std::string finalCommand = commandTemplate;
        std::regex pattern(R"(\[(\d+)\])");
        std::smatch match;
        std::string tempCommand = commandTemplate;
        while (std::regex_search(tempCommand, match, pattern)) {
            int scriptIndex = std::stoi(match.str(1)) - 1;
            if (scriptIndex < 0 || scriptIndex >= static_cast<int>(scripts.size())) {
                std::cerr << "Invalid script number [" << (scriptIndex + 1) << "]" << std::endl;
                std::cout << "Available range: [1] - [" << scripts.size() << "]" << std::endl;
                return;
            }
            tempCommand = match.suffix();
        }
        while (std::regex_search(finalCommand, match, pattern)) {
            int scriptIndex = std::stoi(match.str(1)) - 1;
            std::string scriptPath = PathUtils::joinPath(scriptsPath, scripts[scriptIndex]);
            finalCommand = std::regex_replace(finalCommand, pattern, scriptPath, std::regex_constants::format_first_only);
        }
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
                    std::string taskSpecificCommand = finalCommand;
                    std::string taskDirName = PathUtils::getBasename(dir);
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

} // namespace btool


