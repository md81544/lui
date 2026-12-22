cmake_minimum_required(VERSION 3.20)
project(lui LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)

add_library(lui_core STATIC configreader.cpp word_searcher.cpp mainwindow.cpp)
target_link_libraries(lui_core PUBLIC Qt6::Widgets)
target_compile_definitions(lui_core PRIVATE LUI_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(lui_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(lui main.cpp)
target_link_libraries(lui PRIVATE lui_core)
# Refresh even when switching to an already up-to-date configuration.
add_custom_target(links ALL
    COMMAND ${CMAKE_COMMAND} -E create_symlink $<TARGET_FILE:lui> "${CMAKE_SOURCE_DIR}/lui"
    COMMAND ${CMAKE_COMMAND} -E create_symlink "${CMAKE_BINARY_DIR}/compile_commands.json" "${CMAKE_SOURCE_DIR}/compile_commands.json"
    DEPENDS lui VERBATIM)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(lui_tests EXCLUDE_FROM_ALL tests.cpp)
    set_target_properties(lui_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(lui_tests PRIVATE lui_core Qt6::Test)
    add_test(NAME lui_tests COMMAND lui_tests -platform offscreen)
endif()
