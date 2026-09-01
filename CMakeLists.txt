cmake_minimum_required(VERSION 4.3)
project(complier_design)

set(CMAKE_CXX_STANDARD 23)

add_executable(complier_design main.cpp
        tokenizer.h
        tokenizer.cpp)
