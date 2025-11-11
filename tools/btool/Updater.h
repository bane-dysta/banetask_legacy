// 项目更新模式模块
#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <regex>
#include <experimental/filesystem>
#include "utils/PathUtils.h"
#include "utils/TaskUtils.h"
#include "utils/ConfigUtils.h"
#include "utils/EnvUtils.h"

namespace btool {

namespace fs = std::experimental::filesystem;

void updateMode(const std::string& btFilePath);

} // namespace btool


