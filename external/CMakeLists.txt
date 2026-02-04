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

# 尝试检测 filesystem 支持，优先 std::filesystem，然后回退到 std::experimental::filesystem。
# 如果使用 experimental 且需要单独链接 stdc++fs，则设置 NEED_STDCPPFS。
include(CheckCXXSourceCompiles)

# 1) 是否可以直接使用 std::filesystem（C++17）
check_cxx_source_compiles("
#include <filesystem>
int main() { std::filesystem::path p; (void)p; return 0; }
" HAVE_STD_FILESYSTEM)

if(HAVE_STD_FILESYSTEM)
    set(NEED_STDCPPFS FALSE)
else()
    # 2) 尝试使用 std::experimental::filesystem（无需额外链接）
    check_cxx_source_compiles("
#include <experimental/filesystem>
int main() { std::experimental::filesystem::path p; (void)p; return 0; }
 " HAVE_EXPERIMENTAL_FILESYSTEM)

    if(HAVE_EXPERIMENTAL_FILESYSTEM)
        set(NEED_STDCPPFS FALSE)
    else()
        # 3) 尝试在链接时加入 stdc++fs（对某些旧版libstdc++需要这样）
        set(CMAKE_REQUIRED_LIBRARIES stdc++fs)
        check_cxx_source_compiles("
#include <experimental/filesystem>
int main() { std::experimental::filesystem::path p; (void)p; return 0; }
 " HAVE_EXPERIMENTAL_FILESYSTEM_WITH_STDCPPFS)
        set(CMAKE_REQUIRED_LIBRARIES "")
        if(HAVE_EXPERIMENTAL_FILESYSTEM_WITH_STDCPPFS)
            set(NEED_STDCPPFS TRUE)
            message(STATUS "Detected need to link stdc++fs for experimental/filesystem support")
        else()
            message(STATUS "No usable filesystem implementation detected (std::filesystem or std::experimental::filesystem). Build may fail.")
        endif()
    endif()
endif()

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

# ofakeg 如果存在则编译，否则跳过
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/ofakeg")
    add_subdirectory(ofakeg)
else()
    message(STATUS "optional external/ofakeg not found, skipping")
endif()

add_subdirectory(var)

# banewfn 如果存在则编译（banewfn 自带安装规则），否则跳过
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/banewfn")
    add_subdirectory(banewfn)
else()
    message(STATUS "optional external/banewfn not found, skipping")
endif()

# 创建安装目标
# banewfn 在自己的 CMakeLists.txt 中已经定义了安装规则，这里不再重复安装
# 仅为存在的目标创建安装规则
set(EXTERNAL_INSTALL_TARGETS baneov var)
if(TARGET ofakeg)
    list(APPEND EXTERNAL_INSTALL_TARGETS ofakeg)
endif()

install(TARGETS ${EXTERNAL_INSTALL_TARGETS}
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
