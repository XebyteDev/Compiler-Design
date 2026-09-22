//
// Created by Jonah Guymon on 9/17/26.
//
#pragma once
#include <unordered_map>
#include <vector>

class OracleCreator {

    std::array<std::array<std::string,9>, 3>setTables;

    enum Table {
        FIRST,
        FOLLOW,
        FIRSTPLUS,
    };

    void generateFirst();
    void generateFollow();
    void generateFirstPlus();


public:
    OracleCreator(){

    }



    void generateOracleTable();


};
