cmake_minimum_required(VERSION 3.16)

project(
    AmusementParkTicketing
    VERSION 0.2.0
    DESCRIPTION "A linked-list based amusement park ticketing system"
    LANGUAGES CXX
)

if(MSVC)
    add_compile_options(/utf-8)
    add_link_options(/utf-8)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(park_core src/park.cpp src/park_system.cpp)
target_include_directories(park_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(park_core PUBLIC cxx_std_17)

add_executable(park_app src/main.cpp src/console.cpp)
target_link_libraries(park_app PRIVATE park_core)

# Keep the application's default CSV files next to its executable. This makes
# the program independent of the working directory used by Visual Studio.
add_custom_command(
    TARGET park_app
    POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/data"
        "$<TARGET_FILE_DIR:park_app>/data"
    COMMENT "Copying sample data next to park_app"
)

set_target_properties(
    park_app
    PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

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
            "${CMAKE_CURRENT_SOURCE_DIR}/data/holidays.txt"
    )
    set_tests_properties(
        sample_data_check
        PROPERTIES PASS_REGULAR_EXPRESSION "校验成功：2 个订单"
    )
endif()
