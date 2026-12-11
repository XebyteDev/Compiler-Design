//
// Created by Jonah Guymon on 11/25/26.
//
#pragma once
#include <deque>
#include <memory>
#include <vector>
#include "oracleCreator.hpp"
using Node = OracleCreator::Node;

struct MetaData {
    std::string type;
    //suffix of the SSA name that holds this variable's value right now (-1 = not assigned yet).
    //new suffixes come from ScopeTracker::generateSuffix so shadowed names never collide
    int current = -1;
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

    MetaData(const Node* node): type(getType(node)), alignment(getAlignment(type)) {}
    MetaData( std::string& name): type("if"), alignment(1){}
    MetaData()=default;
};





using Tracker=std::unordered_map<std::string,MetaData>;

struct Scope {
    private:
        size_t id;
        size_t parentID;
        Tracker idenTable;
    public:

        size_t getParent(){
            return parentID;
        }
        Tracker& getTracker() {
            return idenTable;
        }

        Scope() {
            parentID=-1;
            id=-1;
        }

        Scope(size_t id, size_t parentId, Tracker table):
        id(id), parentID(parentId), idenTable(std::move(table)) {}
};

class ScopeTracker {
public:
    //deque, not vector: push_back on a vector can reallocate and move every Scope,
    //which leaves `current` (and any other Tracker*) pointing at freed memory
    std::deque<Scope> scopes;
    size_t currentID=-1;



    Tracker* getCurrentScope() {
        //must be a reference: a copy would be destroyed on return, leaving the pointer dangling
        auto& current = scopes.at(currentID);
        return &current.getTracker();
    }

    Tracker* current;

    size_t enterScope();
    size_t exitScope();
    Tracker* newScope(bool isDeeper);
    //innermost declaration of name, searching outward through parent scopes; nullptr if undeclared.
    //assignedOnly skips declarations that don't hold a value yet
    MetaData* lookup(const std::string& name, bool assignedOnly = false);
    //every variable that holds a value and is visible from the current scope (innermost wins)
    std::vector<std::pair<std::string, MetaData*>> visible();

    //counted per identifier across every scope, so an inner `a` declared in a block
    std::unordered_map<std::string,int> nextSuffix;
    int generateSuffix(const std::string& name) { return nextSuffix[name]++; }
    ScopeTracker() {
        enterScope();
        current = getCurrentScope();
    }




};