cmake_minimum_required(VERSION 3.16)

project(
    StudentScoreManager
    VERSION 1.1.0
    DESCRIPTION "A linked-list based student score management system"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(student_core src/student_manager.cpp)
target_include_directories(student_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(student_core PUBLIC cxx_std_17)

# src/main.cpp is the original starter file and is intentionally preserved.
add_executable(main_app src/app.cpp)
target_link_libraries(main_app PRIVATE student_core)

# Enable useful compiler warnings without treating them as errors.
function(enable_project_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

enable_project_warnings(student_core)
enable_project_warnings(main_app)

include(CTest)
if(BUILD_TESTING)
    add_executable(student_core_tests tests/test_core.cpp)
    target_link_libraries(student_core_tests PRIVATE student_core)
    enable_project_warnings(student_core_tests)

    add_test(NAME student_core_tests COMMAND student_core_tests)
    add_test(
        NAME sample_data_check
        COMMAND main_app --check "${CMAKE_CURRENT_SOURCE_DIR}/data/sample_students.csv"
    )
    set_tests_properties(
        sample_data_check
        PROPERTIES PASS_REGULAR_EXPRESSION "校验成功"
    )
endif()
