//
// Created by Jonah Guymon on 11/25/26.
//

#pragma once
#include "oracleCreator.hpp"

using Node = OracleCreator::Node;

struct MetaData {
   std::string type;
   int suffix;
   size_t alignment;


    static constexpr auto getType(const Node* node) {
        return node->children.at(0)->children.at(1)->lexeme;
    }

    static constexpr auto getAlignment(std::string& type) {
        return type == "int32" ? 4
                : type == "string80" ? 9 //8 bytes for address, 1 byte for length
                    : type == "bool" ? 1
                        : throw std::runtime_error("not a valid datatype passed in");
    }

    MetaData(const Node* node): type(getType(node)), suffix(0), alignment(getAlignment(type)) {}

};

static constexpr auto getName(const Node* node) {
    while (node->data != "name" && !node->children.empty()) {
        node = node->children.at(0);
    }
    return node->lexeme;
}


class DeadCodeElim {

    std::unordered_map<std::string, MetaData> idenTable;
    //string is the unique ssa identifier , the first int is where it was generated,
    //and the second int is where it was last used
    std::map<std::string, int[2]> SSATable;

public:
    void updateIdenTable(const Node *root);
    void updateSSA(const Node* root, int lineNum);

    std::unordered_set<std::string> findDependencies(Node *root);

};

