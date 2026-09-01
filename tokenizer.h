//
// Created by Jonah Guymon on 9/1/26.
//
#pragma once

#include <memory>
#include <string>

class Tokenizer {

    enum Type {
        OP,
        IDEN,
        ROOT,
        NONE,
    };

public:
    struct Node {
        char value;
        Type type;
        std::shared_ptr<Node> left;
        std::shared_ptr<Node> right;
        short precedence;

        Node(char v,
             Type t,
             std::shared_ptr<Node> l = nullptr,
             std::shared_ptr<Node> r = nullptr,
             short p = 0):
            value(v), type(t), left(std::move(l)), right(std::move(r)), precedence(p) {}
    };

    static std::shared_ptr<Node> postfix(std::string input);
    static std::string traverse(std::shared_ptr<Node> root);
private:
    static void insert(std::shared_ptr<Node> appendNode, std::shared_ptr<Node> placement, char side='l');
};



