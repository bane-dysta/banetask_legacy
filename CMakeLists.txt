cmake_minimum_required(VERSION 3.10)
project(BaneTask VERSION 1.0)

# 添加编译选项
option(BUILD_TESTING "Build the testing tree" OFF)
option(BUILD_STATIC "Build with static linking" OFF)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 设置策略
if(COMMAND cmake_policy)
  cmake_policy(SET CMP0003 NEW)
  cmake_policy(SET CMP0012 NEW)
  cmake_policy(SET CMP0028 NEW)
endif()

# 如果是Debug模式，添加调试信息
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-g -O0)
endif()

# 如果启用静态链接
if(BUILD_STATIC)
    # 添加完全静态链接标志
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static -static-libgcc -static-libstdc++")
    # 查找静态线程库
    set(CMAKE_THREAD_PREFER_PTHREAD TRUE)
    set(THREADS_PREFER_PTHREAD_FLAG TRUE)
    find_library(PTHREAD_STATIC_LIB NAMES libpthread.a)
endif()

# 包含目录
include_directories(${PROJECT_SOURCE_DIR}/include)

# 源文件
file(GLOB_RECURSE PROJECT_SOURCES 
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
    "${PROJECT_SOURCE_DIR}/src/core/*.cpp"
    "${PROJECT_SOURCE_DIR}/src/utils/*.cpp"
    "${PROJECT_SOURCE_DIR}/src/input/*.cpp"
)

# 排除banetask.cpp，它单独作为可执行文件入口点
list(FILTER PROJECT_SOURCES EXCLUDE REGEX ".*banetask\\.cpp$")
# 排除btask.cpp，它也作为独立的可执行文件
list(FILTER PROJECT_SOURCES EXCLUDE REGEX ".*btask\\.cpp$")
# 排除banetrans.cpp，它也作为独立的可执行文件
list(FILTER PROJECT_SOURCES EXCLUDE REGEX ".*banetrans\\.cpp$")
# 排除baneov目录下的源文件，它们作为独立的可执行文件
list(FILTER PROJECT_SOURCES EXCLUDE REGEX ".*baneov/.*\\.cpp$")

# 查找线程库
find_package(Threads REQUIRED)

# 创建库
add_library(banetask_lib STATIC ${PROJECT_SOURCES})

# 添加 filesystem 库链接
target_link_libraries(banetask_lib PRIVATE stdc++fs)

# 主可执行文件
add_executable(banetask ${PROJECT_SOURCE_DIR}/src/banetask.cpp)

# 根据BUILD_STATIC选项决定链接方式
if(BUILD_STATIC AND PTHREAD_STATIC_LIB)
    # 使用完全静态链接
    target_link_libraries(banetask PRIVATE -static banetask_lib ${PTHREAD_STATIC_LIB})
else()
    target_link_libraries(banetask PRIVATE banetask_lib Threads::Threads)
endif()

# btask辅助程序
add_executable(btask
    src/btask.cpp
    src/utils/StringUtils.cpp
    src/utils/PathUtils.cpp
    src/utils/EnvUtils.cpp
    src/utils/TaskUtils.cpp
    src/utils/ConfigUtils.cpp
    src/utils/TerminalUtils.cpp
    src/Logger.cpp
)

# 根据BUILD_STATIC选项决定链接方式
if(BUILD_STATIC AND PTHREAD_STATIC_LIB)
    # 使用完全静态链接
    target_link_libraries(btask PRIVATE -static banetask_lib ${PTHREAD_STATIC_LIB})
else()
    target_link_libraries(btask PRIVATE banetask_lib Threads::Threads)
endif()

# baneov程序
add_executable(baneov
    src/baneov/src/main.cpp
    src/baneov/src/orb_config_generator.cpp
)

# 设置baneov的包含目录
target_include_directories(baneov PRIVATE 
    ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/lib/include
)

# 根据BUILD_STATIC选项决定baneov的链接方式
if(BUILD_STATIC)
    # 静态链接baneov
    target_link_libraries(baneov PRIVATE 
        -static 
        -L${PROJECT_SOURCE_DIR}/lib/libbane
        -lbane
        -static-libgcc 
        -static-libstdc++
    )
else()
    # 动态链接baneov
    target_link_libraries(baneov PRIVATE 
        -L${PROJECT_SOURCE_DIR}/lib/libbane
        -lbane
    )
endif()

# banetrans转换程序已完成历史使命，不再编译
# add_executable(banetrans ${PROJECT_SOURCE_DIR}/src/banetrans.cpp)

# 根据BUILD_STATIC选项决定链接方式
# if(BUILD_STATIC AND PTHREAD_STATIC_LIB)
#     # 使用完全静态链接
#     target_link_libraries(banetrans PRIVATE -static banetask_lib ${PTHREAD_STATIC_LIB})
# else()
#     target_link_libraries(banetrans PRIVATE banetask_lib Threads::Threads)
# endif()

# 只有在开启测试时才构建测试部分
if(BUILD_TESTING)
    # 为测试启用测试
    enable_testing()

    # 查找GoogleTest
    find_package(GTest QUIET)
    if(NOT GTEST_FOUND)
        # 先检查是否有本地的GoogleTest
        set(EXTERNAL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external")
        if(EXISTS "${EXTERNAL_DIR}/googletest-src" AND EXISTS "${EXTERNAL_DIR}/googletest-build")
            # 使用本地GoogleTest
            message(STATUS "使用本地GoogleTest")
            set(GTEST_INCLUDE_DIRS "${EXTERNAL_DIR}/googletest-src/googletest/include")
            set(GTEST_LIBRARIES "${EXTERNAL_DIR}/googletest-build/lib/libgtest.a")
            set(GTEST_MAIN_LIBRARIES "${EXTERNAL_DIR}/googletest-build/lib/libgtest_main.a")
            
            # 创建导入目标
            if(NOT TARGET GTest::gtest)
                add_library(GTest::gtest UNKNOWN IMPORTED)
                set_target_properties(GTest::gtest PROPERTIES
                    IMPORTED_LOCATION "${GTEST_LIBRARIES}"
                    INTERFACE_INCLUDE_DIRECTORIES "${GTEST_INCLUDE_DIRS}")
            endif()
            
            if(NOT TARGET GTest::gtest_main)
                add_library(GTest::gtest_main UNKNOWN IMPORTED)
                set_target_properties(GTest::gtest_main PROPERTIES
                    IMPORTED_LOCATION "${GTEST_MAIN_LIBRARIES}"
                    INTERFACE_INCLUDE_DIRECTORIES "${GTEST_INCLUDE_DIRS}"
                    IMPORTED_LINK_INTERFACE_LIBRARIES "GTest::gtest")
            endif()
            
            set(GTEST_FOUND TRUE)
        else()
            # 如果本地GoogleTest不可用，使用FetchContent获取
            message(STATUS "本地GoogleTest未找到，尝试使用FetchContent下载")
            include(FetchContent)
            FetchContent_Declare(
                googletest
                GIT_REPOSITORY https://github.com/google/googletest.git
                GIT_TAG release-1.12.1
            )
            # 对于CMake 3.14+
            FetchContent_MakeAvailable(googletest)
        endif()
    endif()

    # 添加测试目录
    add_subdirectory(tests)
endif()

# 配置目录
set(CONF_DIR "${PROJECT_SOURCE_DIR}/conf")
set(SCRIPTS_DIR "${CONF_DIR}/scripts")
set(WFN_EXAMPLES_DIR "${CONF_DIR}/multiwfn_templates")
set(ORCA_TEMPLATES_DIR "${CONF_DIR}/orca_templates")
set(EXTERNAL_SCRIPTS_DIR "${CONF_DIR}/external")

# 确保utils目录存在
file(MAKE_DIRECTORY ${PROJECT_SOURCE_DIR}/src/utils)
file(MAKE_DIRECTORY ${PROJECT_SOURCE_DIR}/include/utils)

# 安装规则
install(TARGETS banetask DESTINATION bin)
install(TARGETS btask DESTINATION bin)
install(TARGETS baneov DESTINATION bin)
# install(TARGETS banetrans DESTINATION bin)

# 安装配置目录下的所有内容
install(DIRECTORY ${SCRIPTS_DIR}/ DESTINATION share/banetask/scripts)
install(DIRECTORY ${WFN_EXAMPLES_DIR}/ DESTINATION share/banetask/wfn_examples)
install(DIRECTORY ${ORCA_TEMPLATES_DIR}/ DESTINATION share/banetask/orca_templates)
install(DIRECTORY ${EXTERNAL_SCRIPTS_DIR}/ DESTINATION share/banetask/external_scripts)

# 安装环境变量配置文件
install(FILES "${CONF_DIR}/env.sh" DESTINATION share/banetask)

# 安装头文件（如果库也要安装，取消注释此部分）
# install(DIRECTORY ${PROJECT_SOURCE_DIR}/include/ DESTINATION include/banetask)

# 安装库文件（如果需要）
# install(TARGETS banetask_lib DESTINATION lib)

# 创建软链接让系统可以找到环境变量（可选）
install(CODE "execute_process(COMMAND ln -sf /usr/share/banetask/scripts $ENV{HOME}/.local/share/banetask_scripts RESULT_VARIABLE ln_result ERROR_VARIABLE ln_error)
               if(NOT ln_result EQUAL 0)
                 message(WARNING \"Failed to create symbolic link: \${ln_error}\")
               endif()")

# 生成默认配置文件（如果需要）
set(CONFIG_CONTENT "# BaneTask配置文件
BANETASK_BASE_PATH=$HOME/scripts/bin
BANETASK_SCRIPTS_PATH=/home/bane/scripts/programs/banetask2/conf/scripts
BANETASK_WFN_EXAMPLES_PATH=/home/bane/scripts/programs/banetask2/conf/multiwfn_templates
BANETASK_ORCA_TEMPLATES_PATH=/home/bane/scripts/programs/banetask2/conf/orca_templates
BANETASK_OTHER_TEMPLATES_PATH=/home/bane/scripts/programs/banetask2/conf/other_templates
BANETASK_EXTERNAL_SCRIPTS_PATH=/home/bane/scripts/programs/banetask2/conf/external

BANETASK_TASK_PATH=$HOME/AutoCalc/tasks
BANETASK_LOG_PATH=$HOME/AutoCalc/tasks

# Btask配置
BANETASK_TEMPLATE_PATH=/home/bane/scripts/programs/banetask2/conf/bt_templates

")
file(WRITE "${PROJECT_BINARY_DIR}/banetask.conf" ${CONFIG_CONTENT})
# install(FILES "${PROJECT_BINARY_DIR}/banetask.conf" DESTINATION /etc/banetask) 