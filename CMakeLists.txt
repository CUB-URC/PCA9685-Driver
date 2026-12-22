cmake_minimum_required(VERSION 3.16)
project(pca9685_base LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(pca9685 STATIC pca9685.cpp)
target_include_directories(pca9685 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_options(pca9685 PRIVATE -Wall -Wextra -Werror)
