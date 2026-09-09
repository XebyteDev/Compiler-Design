//
// Created by Jonah Guymon on 9/1/26.
//
#pragma once

#include <memory>
#include <string>
#include <array>
#include <optional>
#include <utility>


class Tokenizer {


public:
    enum Type {
        OP,
        IDEN,
        ROOT,
        NONE,
    };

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


    static std::shared_ptr<Node> postfix(std::string input,size_t& i, std::optional<std::shared_ptr<Node>> curr=std::nullopt);
    static std::string traverse(std::shared_ptr<Node> root);
private:
    static short findPrecedence(const std::shared_ptr<Node>& node);
    static void insert(std::shared_ptr<Node> parent, Child parentInsert, std::shared_ptr<Node> child, std::optional<Child> childInsert=std::nullopt);
};



