# External tools CMakeLists.txt
# 统一管理external目录下的所有子项目

cmake_minimum_required(VERSION 3.10)

# 启用多种语言支持
project(ExternalTools CXX Fortran)

# 设置输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置Fortran标准
set(CMAKE_Fortran_STANDARD 90)
set(CMAKE_Fortran_STANDARD_REQUIRED ON)

# 编译选项
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")
set(CMAKE_Fortran_FLAGS "${CMAKE_Fortran_FLAGS} -Wall")

# 静态编译选项
option(BUILD_STATIC "Build with static linking" ON)
if(BUILD_STATIC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -static")
    set(CMAKE_Fortran_FLAGS "${CMAKE_Fortran_FLAGS} -static")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static")
endif()

# 包含子目录
add_subdirectory(baneov)
add_subdirectory(ofakeg)
add_subdirectory(var)
add_subdirectory(banewfn)

# 创建安装目标
# banewfn 在自己的 CMakeLists.txt 中已经定义了安装规则，这里不再重复安装
install(TARGETS baneov ofakeg var
    RUNTIME DESTINATION bin
    COMPONENT external_tools
)

# 创建软链接到统一bin目录
install(CODE "
    execute_process(
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_INSTALL_PREFIX}/bin
        RESULT_VARIABLE mkdir_result
    )
    if(NOT mkdir_result EQUAL 0)
        message(WARNING \"Failed to create bin directory\")
    endif()
")
