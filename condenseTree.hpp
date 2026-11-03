//
// Created by Jonah Guymon on 11/2/26.
//
#pragma once

#include "oracleCreator.hpp"

class CondenseTree {
    using Node = OracleCreator::Node;   // Node must be public; otherwise make these private statics
    using productionType = OracleCreator::productionType;
    struct Remembered {
        Node* parent = nullptr;  // node whose children vector holds the operand
        Node* node   = nullptr;  // the operand itself
    };

    static Node* takeOperand(Remembered& mem);

    static Node* condense(Node* n, Remembered& mem);
public:
    static void reduceTree(Node* root);

};