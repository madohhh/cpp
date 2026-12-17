cmake_minimum_required(VERSION 3.16)

project(
    TrainTicketing
    VERSION 0.3.0
    DESCRIPTION "A linked-list based train ticket self-service system"
    LANGUAGES CXX
)

if(MSVC)
    add_compile_options(/utf-8)
    add_link_options(/utf-8)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(
    train_core
    src/AdminMenu.cpp
    src/App.cpp
    src/CsvStore.cpp
    src/DateUtils.cpp
    src/FareRules.cpp
    src/HolidayCalendar.cpp
    src/OrderManager.cpp
    src/PassengerMenu.cpp
    src/SeatStock.cpp
    src/TextUtils.cpp
    src/Ui.cpp
)
target_include_directories(
    train_core
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_compile_features(train_core PUBLIC cxx_std_17)

add_executable(train_app src/main.cpp)
target_link_libraries(train_app PRIVATE train_core)

# Copy runtime data next to the executable so Visual Studio and direct launches
# use the same default data directory.
add_custom_command(
    TARGET train_app
    POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/data"
        "$<TARGET_FILE_DIR:train_app>/data"
    COMMENT "Copying sample data next to train_app"
)

set_target_properties(
    train_app
    PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

function(enable_project_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

enable_project_warnings(train_core)
enable_project_warnings(train_app)

include(CTest)
if(BUILD_TESTING)
    add_executable(
        train_core_tests
        tests/TestCsv.cpp
        tests/TestDate.cpp
        tests/TestFare.cpp
        tests/TestHoliday.cpp
        tests/TestMain.cpp
        tests/TestOrder.cpp
    )
    target_link_libraries(train_core_tests PRIVATE train_core)
    enable_project_warnings(train_core_tests)

    add_test(NAME train_core_tests COMMAND train_core_tests)
    add_test(
        NAME sample_data_check
        COMMAND train_app
            --check
            "${CMAKE_CURRENT_SOURCE_DIR}/data"
    )
    set_tests_properties(
        sample_data_check
        PROPERTIES PASS_REGULAR_EXPRESSION "校验成功：2 条订单"
    )
endif()
