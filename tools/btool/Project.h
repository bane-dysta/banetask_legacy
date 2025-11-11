// 项目批处理模块
#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <experimental/filesystem>
#include "utils/PathUtils.h"
#include "utils/EnvUtils.h"
#include "utils/TaskUtils.h"
#include "utils/ConfigUtils.h"

namespace btool {

namespace fs = std::experimental::filesystem;

void batchProcess();

} // namespace btool


