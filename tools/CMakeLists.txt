cmake_minimum_required(VERSION 3.10)

# Build btool helper library and btask executable here

set(BTOOL_DIR ${CMAKE_CURRENT_SOURCE_DIR}/btool)

add_library(btool STATIC
    ${BTOOL_DIR}/CLI.cpp
    ${BTOOL_DIR}/Project.cpp
    ${BTOOL_DIR}/Updater.cpp
    ${BTOOL_DIR}/Templates.cpp
    ${BTOOL_DIR}/Interactive.cpp
)

target_include_directories(btool PUBLIC
    ${BTOOL_DIR}
    ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(btool PUBLIC banetask_lib stdc++fs)

add_executable(btask
    ${BTOOL_DIR}/btask.cpp
)

target_include_directories(btask PRIVATE
    ${BTOOL_DIR}
    ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(btask PRIVATE btool banetask_lib)

install(TARGETS btask DESTINATION bin)


