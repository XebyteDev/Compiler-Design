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

    enum Child {
        LEFT,
        RIGHT,
    };

    struct Node {
        char value;
        short precedence;
        std::array<std::shared_ptr<Node>,2> children;

        Node(char v=' ',
            short p=0,
            std::array<std::shared_ptr<Node>,2> child={nullptr,nullptr})
        :value(v),
        precedence(p),
        children(std::move(child)){}

    };


    static std::shared_ptr<Node> constructNFA(const std::string &input,
                                         size_t& i,
                                         const std::optional<std::shared_ptr<Node>>& curr=std::nullopt,
                                         bool implicitConcat=false);

    static std::string traverse(const std::shared_ptr<Node>&root);

private:
    static std::shared_ptr<Node> subtree(const std::string& input,
                                         size_t& i);

    static short findPrecedence(const std::shared_ptr<Node>& node);

    static void insert(const std::shared_ptr<Node>& parent,const std::shared_ptr<Node>& child);
};



