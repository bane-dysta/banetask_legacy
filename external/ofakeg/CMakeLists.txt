# ofakeg CMakeLists.txt
cmake_minimum_required(VERSION 3.10)

# 启用Fortran语言
project(ofakeg Fortran)

# 源文件
set(SOURCES OfakeG.f90)

# 创建可执行文件
add_executable(ofakeg ${SOURCES})

# 设置输出目录
set_target_properties(ofakeg PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# 设置编译选项以减少警告
target_compile_options(ofakeg PRIVATE
    -Wno-tabs
    -Wno-unused-dummy-argument
    -Wno-unused-variable
)

# 静态编译选项
if(BUILD_STATIC)
    set_target_properties(ofakeg PROPERTIES
        LINK_FLAGS "-static"
    )
endif()
