#include "orb_config_generator.h"
#include <iostream>
#include <cstring>

void printUsage(const char* programName) {
    std::cout << "用法: " << programName << " [选项]\n\n";
    std::cout << "选项:\n";
    std::cout << "  -d <目录>       指定扫描.cub文件的目录 (默认: 当前目录)\n";
    std::cout << "  -o <输出文件>   指定输出JSON文件名 (默认: orb-viewer-config.json)\n";
    std::cout << "  -l <log文件>    指定Gaussian log文件 (默认: 自动查找)\n";
    std::cout << "  -t <阈值>       设置最小系数阈值 (默认: 0.1)\n";
    std::cout << "  -c1 <颜色>      设置color1 (默认: #0000FF)\n";
    std::cout << "  -c2 <颜色>      设置color2 (默认: #FF0000)\n";
    std::cout << "  -h, --help     显示此帮助信息\n";
    std::cout << "\n示例:\n";
    std::cout << "  " << programName << " -d . -o config.json -l molecule.log\n";
    std::cout << "  " << programName << " -t 0.15 -l calculation.log\n";
}

int main(int argc, char* argv[]) {
    std::string directory = ".";
    std::string outputFile = "orb-viewer-config.json";
    std::string logFile = "";
    double threshold = 0.1;
    std::string color1 = "#0000FF";
    std::string color2 = "#FF0000";
    
    // 解析命令行参数
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        }
        else if (arg == "-d" && i + 1 < argc) {
            directory = argv[++i];
        }
        else if (arg == "-o" && i + 1 < argc) {
            outputFile = argv[++i];
        }
        else if (arg == "-l" && i + 1 < argc) {
            logFile = argv[++i];
        }
        else if (arg == "-t" && i + 1 < argc) {
            threshold = std::stod(argv[++i]);
        }
        else if (arg == "-c1" && i + 1 < argc) {
            color1 = argv[++i];
        }
        else if (arg == "-c2" && i + 1 < argc) {
            color2 = argv[++i];
        }
        else {
            std::cerr << "未知选项: " << arg << std::endl;
            printUsage(argv[0]);
            return 1;
        }
    }
    
    std::cout << "========================================\n";
    std::cout << "Orb Viewer 配置生成器 (C++版本)\n";
    std::cout << "========================================\n\n";
    
    std::cout << "配置参数:\n";
    std::cout << "  扫描目录: " << directory << "\n";
    std::cout << "  输出文件: " << outputFile << "\n";
    if (!logFile.empty()) {
        std::cout << "  Log文件: " << logFile << "\n";
    }
    std::cout << "  系数阈值: " << threshold << "\n";
    std::cout << "  Color1: " << color1 << "\n";
    std::cout << "  Color2: " << color2 << "\n";
    std::cout << std::endl;
    
    // 创建生成器
    OrbConfigGenerator generator;
    generator.setLogFile(logFile);
    generator.setMinCoeffThreshold(threshold);
    generator.setColor1(color1);
    generator.setColor2(color2);
    
    // 扫描文件
    std::cout << "步骤 1: 扫描.cub文件...\n";
    if (!generator.scanCubFiles(directory)) {
        std::cerr << "扫描失败!" << std::endl;
        return 1;
    }
    std::cout << std::endl;
    
    // 生成配置
    std::cout << "步骤 2: 生成配置文件...\n";
    if (!generator.generateConfig(outputFile)) {
        std::cerr << "生成配置失败!" << std::endl;
        return 1;
    }
    std::cout << std::endl;
    
    std::cout << "========================================\n";
    std::cout << "配置文件生成成功!\n";
    std::cout << "========================================\n";
    
    return 0;
}
