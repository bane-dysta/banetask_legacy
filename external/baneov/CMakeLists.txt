# baneov CMakeLists.txt
cmake_minimum_required(VERSION 3.10)

# 查找bane库
find_library(BANE_LIB bane PATHS ../../lib/libbane NO_DEFAULT_PATH)
find_path(BANE_INCLUDE_DIR bane/core/gaussian_file.h PATHS ../../lib/include NO_DEFAULT_PATH)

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

# 设置输出目录
set_target_properties(baneov PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
