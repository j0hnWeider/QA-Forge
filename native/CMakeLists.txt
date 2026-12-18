cmake_minimum_required(VERSION 3.20)
project(QAForge LANGUAGES C CXX)
if(NOT WIN32 AND NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
  message(FATAL_ERROR "qa-monitor requires Windows or Linux")
endif()

set(header "${CMAKE_CURRENT_BINARY_DIR}/json.hpp")
file(DOWNLOAD "https://raw.githubusercontent.com/nlohmann/json/v3.12.0/single_include/nlohmann/json.hpp"
     "${header}" TLS_VERIFY ON
     EXPECTED_HASH SHA256=aaf127c04cb31c406e5b04a63f1ae89369fccde6d8fa7cdda1ed4f32dfc5de63)

add_executable(qa-monitor monitor.c)
target_compile_features(qa-monitor PRIVATE c_std_17)
if(WIN32)
  target_link_libraries(qa-monitor PRIVATE psapi)
endif()

add_executable(qa-analyze analyze.cpp)
target_compile_features(qa-analyze PRIVATE cxx_std_20)
target_include_directories(qa-analyze SYSTEM PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")

include(CTest)
if(BUILD_TESTING)
  find_program(NODE node REQUIRED)
  add_test(NAME native-tools COMMAND "${NODE}" "${CMAKE_CURRENT_SOURCE_DIR}/test.mjs"
    "$<TARGET_FILE:qa-monitor>" "$<TARGET_FILE:qa-analyze>")
  add_test(NAME native-demo COMMAND "${NODE}" "${CMAKE_CURRENT_SOURCE_DIR}/demo.mjs"
    "$<TARGET_FILE_DIR:qa-monitor>")
endif()
