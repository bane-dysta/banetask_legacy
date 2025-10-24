# var CMakeLists.txt
cmake_minimum_required(VERSION 3.10)

# 查找yaml-cpp库
find_package(PkgConfig REQUIRED)
pkg_check_modules(YAML_CPP REQUIRED yaml-cpp)

# 源文件
set(SOURCES var.cpp)

# 创建可执行文件
add_executable(var ${SOURCES})

# 包含目录
target_include_directories(var PRIVATE ${YAML_CPP_INCLUDE_DIRS})

# 链接库
target_link_libraries(var PRIVATE ${YAML_CPP_LIBRARIES})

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
