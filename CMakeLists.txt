cmake_minimum_required(VERSION 3.10)
project(MiniVectorForge CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT MSVC)
    add_compile_options(-Wall -Wextra)
endif()

# The command-line program
add_executable(vectorforge main.cpp)

# The automated tests
add_executable(run_tests tests.cpp)

# Lets you type "ctest" after building
enable_testing()
add_test(NAME all_tests COMMAND run_tests)
