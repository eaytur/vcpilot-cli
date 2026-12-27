cmake_minimum_required(VERSION 3.25)
project(vcpilot-cli VERSION 0.1.0 LANGUAGES CXX
        DESCRIPTION "Control monitors from the command line")

option(VCPILOT_CLI_BUILD_TESTS "Build the unit tests" ON)

find_package(vcpilot CONFIG REQUIRED)
find_package(Threads REQUIRED)

add_library(cli STATIC src/cli.cpp src/screen.cpp src/turn_off.cpp)
target_include_directories(cli PUBLIC src)
target_link_libraries(cli PUBLIC vcpilot::vcpilot Threads::Threads)

add_executable(vcpilot-cli src/main.cpp)
set_target_properties(vcpilot-cli PROPERTIES OUTPUT_NAME vcpilot)
target_link_libraries(vcpilot-cli PRIVATE cli)
install(TARGETS vcpilot-cli)

if(WIN32)
    add_executable(vcpilot-agent WIN32 src/agent.cpp)
    target_link_libraries(vcpilot-agent PRIVATE cli)
    install(TARGETS vcpilot-agent)
endif()

if(VCPILOT_CLI_BUILD_TESTS)
    enable_testing()
    find_package(Catch2 3 CONFIG QUIET)
    if(NOT Catch2_FOUND)
        include(FetchContent)
        FetchContent_Declare(Catch2
            GIT_REPOSITORY https://github.com/catchorg/Catch2.git
            GIT_TAG v3.8.1
            GIT_SHALLOW ON)
        FetchContent_MakeAvailable(Catch2)
        list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
    endif()
    include(Catch)
    add_executable(cli_tests tests/cli_test.cpp tests/turn_off_test.cpp)
    target_link_libraries(cli_tests PRIVATE cli Catch2::Catch2WithMain)
    catch_discover_tests(cli_tests DISCOVERY_MODE PRE_TEST)
endif()

foreach(target cli vcpilot-cli vcpilot-agent cli_tests)
    if(TARGET ${target})
        target_compile_features(${target} PRIVATE cxx_std_23)
        set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)
        if(MSVC)
            target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
        else()
            target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endif()
endforeach()
