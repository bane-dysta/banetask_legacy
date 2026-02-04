# var CMakeLists.txt
cmake_minimum_required(VERSION 3.10)

# 允许从用户本地安装目录 (~/.local) 查找 pkg-config 文件，并在没有 pkg-config 时回退到手动查找
if(DEFINED ENV{PKG_CONFIG_PATH})
    set(ENV{PKG_CONFIG_PATH} "$ENV{HOME}/.local/lib/pkgconfig:$ENV{HOME}/.local/share/pkgconfig:$ENV{PKG_CONFIG_PATH}")
else()
    set(ENV{PKG_CONFIG_PATH} "$ENV{HOME}/.local/lib/pkgconfig:$ENV{HOME}/.local/share/pkgconfig")
endif()

# 尝试使用 pkg-config 查找 yaml-cpp（如果可用）
set(YAML_CPP_FOUND FALSE)
find_package(PkgConfig QUIET)
if(PKG_CONFIG_FOUND)
    pkg_check_modules(YAML_CPP QUIET yaml-cpp)
endif()

# 如果 pkg-config 未找到或找不到 yaml-cpp，则回退到显式查找（支持 ~/.local/lib64 和 include64）
if(NOT YAML_CPP_FOUND)
    find_path(YAML_CPP_INCLUDE_DIRS yaml-cpp/yaml.h PATHS
        $ENV{HOME}/.local/include64
        $ENV{HOME}/.local/include
        /usr/local/include
        /usr/include
        NO_DEFAULT_PATH)

    find_library(YAML_CPP_LIBRARIES NAMES yaml-cpp yaml_cpp yaml PATHS
        $ENV{HOME}/.local/lib64
        $ENV{HOME}/.local/lib
        /usr/local/lib
        /usr/lib
        NO_DEFAULT_PATH)

    if(YAML_CPP_INCLUDE_DIRS AND YAML_CPP_LIBRARIES)
        # 填充 pkg-config 风格的变量，供后续使用
        set(YAML_CPP_CFLAGS_OTHER "")
    else()
        message(FATAL_ERROR "yaml-cpp not found. Please install yaml-cpp, place it under ~/.local, or set PKG_CONFIG_PATH; or pass -DYAML_CPP_LIBRARIES and -DYAML_CPP_INCLUDE_DIRS to cmake.")
    endif()
endif()

# 源文件
set(SOURCES var.cpp)

# 创建可执行文件
add_executable(var ${SOURCES})

# 包含目录
target_include_directories(var PRIVATE ${YAML_CPP_INCLUDE_DIRS})

# 链接库
target_link_libraries(var PRIVATE ${YAML_CPP_LIBRARIES})
if(DEFINED NEED_STDCPPFS)
    target_link_libraries(var PRIVATE stdc++fs)
endif()

# 编译选项
target_compile_options(var PRIVATE ${YAML_CPP_CFLAGS_OTHER})

# 设置输出目录
set_target_properties(var PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# 静态编译选项
if(BUILD_STATIC)
    set_target_properties(var PROPERTIES
        LINK_FLAGS "-static"
    )
endif()
