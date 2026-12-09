cmake_minimum_required(VERSION 3.16)
project(fyt_bluetooth_hal_core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(fytbt_core STATIC core/H4Framer.cpp)
target_include_directories(fytbt_core PUBLIC core)
target_compile_options(fytbt_core PRIVATE
    -Wall -Wextra -Werror -Wshadow -Wconversion -Wno-sign-conversion)

add_executable(fytbt_core_tests tests/H4FramerTest.cpp)
target_link_libraries(fytbt_core_tests PRIVATE fytbt_core)
target_compile_options(fytbt_core_tests PRIVATE
    -Wall -Wextra -Werror -Wshadow -Wconversion -Wno-sign-conversion)

enable_testing()
add_test(NAME fytbt_core_tests COMMAND fytbt_core_tests)
