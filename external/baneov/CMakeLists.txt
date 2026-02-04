# baneov CMakeLists.txt
cmake_minimum_required(VERSION 3.10)

# 查找bane库
# 首先搜索项目内的 lib 目录，然后搜索用户本地安装目录 (~/.local)，最后再搜索系统路径
find_library(BANE_LIB bane PATHS
    ../../lib/libbane
    $ENV{HOME}/.local/lib
    /usr/local/lib
    /usr/lib
    NO_DEFAULT_PATH)
find_path(BANE_INCLUDE_DIR bane/core/gaussian_file.h PATHS
    ../../lib/include
    $ENV{HOME}/.local/include
    /usr/local/include
    /usr/include
    NO_DEFAULT_PATH)

if(NOT BANE_LIB OR NOT BANE_INCLUDE_DIR)
    message(FATAL_ERROR "bane library not found. Please build bane library first.")
endif()

# 源文件
set(SOURCES
    src/main.cpp
    src/orb_config_generator.cpp
)

# 创建可执行文件
add_executable(baneov ${SOURCES})

# 包含目录
target_include_directories(baneov PRIVATE ${BANE_INCLUDE_DIR})

# 链接库 tips:gcc8.5 要加-lstdc++fs
target_link_libraries(baneov PRIVATE ${BANE_LIB})
if(DEFINED NEED_STDCPPFS)
    target_link_libraries(baneov PRIVATE stdc++fs)
endif()

# 设置输出目录
set_target_properties(baneov PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
