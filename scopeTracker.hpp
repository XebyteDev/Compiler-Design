//
// Created by Jonah Guymon on 11/25/26.
//
#pragma once
#include <vector>
#include "oracleCreator.hpp"
class ScopeTracker {


    std::map<int,std::vector<int>> scopeLevel;

    public:
    auto updateScopeTable();
    auto generateSuffix(OracleCreator::Node*  line);



    ScopeTracker() = default;



};