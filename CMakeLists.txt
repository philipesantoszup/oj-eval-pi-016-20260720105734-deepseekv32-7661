cmake_minimum_required(VERSION 3.10)
project(problem_016)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Set compiler
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O2 -Wall -Wextra -std=c++17")

# Create executable
add_executable(code main.cpp)

# Set output name to 'code'
set_target_properties(code PROPERTIES OUTPUT_NAME "code")

# Add alias for backward compatibility
add_custom_target(run ALL DEPENDS code)