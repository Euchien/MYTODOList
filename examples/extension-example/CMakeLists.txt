cmake_minimum_required(VERSION 3.21)
project(TodoExamplePlugin LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core)
qt_standard_project_setup()

add_library(TodoExamplePlugin MODULE
    exampleplugin.cpp
    exampleplugin.h
)
target_include_directories(TodoExamplePlugin PRIVATE ../../src)
target_link_libraries(TodoExamplePlugin PRIVATE Qt6::Core)
