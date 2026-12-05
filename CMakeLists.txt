cmake_minimum_required(VERSION 3.16)

project(
    AmusementParkTicketing
    VERSION 0.1.0
    DESCRIPTION "A linked-list based amusement park ticketing system"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(park_core src/park.cpp src/park_system.cpp)
target_include_directories(park_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(park_core PUBLIC cxx_std_17)

# src/main.cpp is the original starter file and is intentionally preserved.
add_executable(park_app src/amusement_park.cpp)
target_link_libraries(park_app PRIVATE park_core)

# Enable useful compiler warnings without treating them as errors.
function(enable_project_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

enable_project_warnings(park_core)
enable_project_warnings(park_app)

include(CTest)
if(BUILD_TESTING)
    add_executable(park_core_tests tests/test_park_core.cpp)
    target_link_libraries(park_core_tests PRIVATE park_core)
    enable_project_warnings(park_core_tests)

    add_test(NAME park_core_tests COMMAND park_core_tests)
    add_test(
        NAME sample_data_check
        COMMAND park_app
            --check
            "${CMAKE_CURRENT_SOURCE_DIR}/data/stock.csv"
            "${CMAKE_CURRENT_SOURCE_DIR}/data/orders.csv"
    )
    set_tests_properties(
        sample_data_check
        PROPERTIES PASS_REGULAR_EXPRESSION "校验成功：2 个订单"
    )
endif()
