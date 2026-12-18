cmake_minimum_required(VERSION 3.16)

project(
    RailTicketSystem
    VERSION 0.3.0
    DESCRIPTION "A single-file cross-platform train ticketing system"
    LANGUAGES CXX
)

if(MSVC)
    add_compile_options(/utf-8)
    add_link_options(/utf-8)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(WIN32)
    add_executable(rail_ticket_app WIN32 src/rail_ticket.cpp)
    target_link_libraries(rail_ticket_app PRIVATE user32 gdi32 comctl32)
else()
    # macOS/Linux 使用同一份单文件中的跨平台终端 UI。
    add_executable(rail_ticket_app src/rail_ticket.cpp)
endif()

function(enable_project_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

enable_project_warnings(rail_ticket_app)

add_custom_command(
    TARGET rail_ticket_app
    POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/data"
        "$<TARGET_FILE_DIR:rail_ticket_app>/data"
    COMMENT "Copying sample data next to rail_ticket_app"
)

set_target_properties(
    rail_ticket_app
    PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

include(CTest)
if(BUILD_TESTING)
    add_executable(rail_ticket_tests tests/TestRail.cpp)
    target_compile_definitions(
        rail_ticket_tests
        PRIVATE RAIL_TICKET_NO_UI
    )
    enable_project_warnings(rail_ticket_tests)

    add_test(NAME rail_core_tests COMMAND rail_ticket_tests)
    add_test(
        NAME sample_data_check
        COMMAND rail_ticket_tests
            --check-data
            "${CMAKE_CURRENT_SOURCE_DIR}/data"
    )
    set_tests_properties(
        sample_data_check
        PROPERTIES PASS_REGULAR_EXPRESSION "样例数据校验成功：0 条订单"
    )
endif()
