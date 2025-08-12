cmake_minimum_required(VERSION 3.31)
project(luxonis_crop_data)

set(CMAKE_CXX_STANDARD 17)

find_package(depthai REQUIRED)
add_executable(luxonis_crop_data main.cpp)
target_link_libraries(luxonis_crop_data PRIVATE depthai::core)
