# 要求 CMake 最低版本
cmake_minimum_required(VERSION 3.10)

# 项目名称和支持的 C++ 版本（比如 C++17）
project(TeamProject VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 包含头文件目录
include_directories(include)

# 将 src 目录下的所有 .cpp 文件编译成可执行文件
file(GLOB SOURCES "src/*.cpp")
add_executable(main_app ${SOURCES})