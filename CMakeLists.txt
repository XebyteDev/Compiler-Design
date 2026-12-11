cmake_minimum_required(VERSION 4.3)
project(complier_design)

set(CMAKE_CXX_STANDARD 23)

add_executable(complier_design main.cpp
        constructNFA.hpp
        constructNFA.cpp
        oracleCreator.cpp
        oracleCreator.hpp
        tokenizer.hpp
        tokenizer.cpp
        printer.hpp
        condenseTree.hpp
        condenseTree.cpp
        scopeTracker.cpp
        scopeTracker.hpp
        deadCodeElim.cpp
        deadCodeElim.hpp
        codeGen.cpp
        codeGen.hpp
)
