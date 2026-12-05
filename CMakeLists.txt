cmake_minimum_required(VERSION 3.16)

project(
    CppStarter
    VERSION 1.0.0
    DESCRIPTION "A minimal C++17 starter project"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(main_app src/main.cpp)
target_compile_features(main_app PRIVATE cxx_std_17)

# Enable useful compiler warnings without treating them as errors.
if(MSVC)
    target_compile_options(main_app PRIVATE /W4)
else()
    target_compile_options(main_app PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Register a basic smoke test with CTest.
include(CTest)
if(BUILD_TESTING)
    add_test(NAME main_app_smoke COMMAND main_app)
    set_tests_properties(
        main_app_smoke
        PROPERTIES PASS_REGULAR_EXPRESSION "Hello, World!"
    )
endif()
