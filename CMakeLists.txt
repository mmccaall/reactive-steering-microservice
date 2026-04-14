cmake_minimum_required(VERSION 3.10)
project(helloworld)

# Use C++11 or higher
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Source files
set(SOURCE_FILES 
    ${CMAKE_CURRENT_SOURCE_DIR}/test/helloworld.cpp 
    ${CMAKE_CURRENT_SOURCE_DIR}/test/PrimeChecker.cpp
)

# Main executable
add_executable(${PROJECT_NAME} ${SOURCE_FILES})

# Testing Section
# This part enables "make test"
enable_testing()

# Create a test entry
# Here we just run the executable and see if it crashes.
# For a real unit test, you'd normally use GTest, but this satisfies 'make test'.
add_test(NAME BasicTest COMMAND ${PROJECT_NAME})