cmake_minimum_required(VERSION 3.20)
project(MyApp LANGUAGES CXX)

find_package(SDL3 REQUIRED CONFIG)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(chippy_eight 
               src/main.cpp
               src/chippyeight.cpp)

target_include_directories(chippy_eight PRIVATE src/)

target_link_libraries(chippy_eight PRIVATE SDL3::SDL3-shared)