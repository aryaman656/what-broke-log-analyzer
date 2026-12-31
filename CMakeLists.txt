cmake_minimum_required(VERSION 3.20)
project(WhatBroke LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(whatbroke_core
    src/parser/log_reader.cpp
    src/parser/log_masker.cpp
    src/parser/drain_parser.cpp
    src/structures/max_heap.cpp
    src/structures/count_min_sketch.cpp
    src/structures/sliding_window.cpp
    src/analysis/event_counter.cpp
    src/analysis/frequency_analyzer.cpp
    src/analysis/change_detector.cpp
    src/analysis/anomaly_scorer.cpp
    src/reporting/json_writer.cpp
    src/reporting/report_generator.cpp
    src/simulator/fault_generator.cpp)
target_include_directories(whatbroke_core PUBLIC include)

add_executable(whatbroke src/main.cpp)
target_link_libraries(whatbroke PRIVATE whatbroke_core)

include(CTest)
if(BUILD_TESTING)
    include(FetchContent)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    add_executable(parser_tests tests/test_parser.cpp)
    target_link_libraries(parser_tests PRIVATE whatbroke_core GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(parser_tests)
add_executable(structures_tests tests/test_structures.cpp)
target_link_libraries(structures_tests PRIVATE whatbroke_core GTest::gtest_main)
gtest_discover_tests(structures_tests)
add_executable(analysis_tests tests/test_analysis.cpp)
target_link_libraries(analysis_tests PRIVATE whatbroke_core GTest::gtest_main)
gtest_discover_tests(analysis_tests)
endif()
