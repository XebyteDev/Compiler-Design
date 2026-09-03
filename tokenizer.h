//
// Created by Jonah Guymon on 9/1/26.
//
#pragma once

#include <memory>
#include <string>
#include <array>
#include <utility>

static int pos=0;

class Tokenizer {

    enum Type {
        OP,
        IDEN,
        ROOT,
        NONE,
    };

public:

    enum Child {
        LEFT,
        RIGHT,
    };

    struct Node {
        Type type;
        char value;
        short precedence;
        std::array<std::shared_ptr<Node>,2> children;

        Node(char v=' ',
            Type t=NONE,
            short p=999,
            std::array<std::shared_ptr<Node>,2> child={nullptr,nullptr})
        :value(v),
        type(t),
        precedence(p),
        children(std::move(child)){}

    };



    static std::shared_ptr<Node> postfix(std::string input,int offset=0);
    static std::string traverse(std::shared_ptr<Node> root);
private:
    static void insert(std::shared_ptr<Node> appendNode, std::shared_ptr<Node> placement, Child side);
};



