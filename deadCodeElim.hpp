//
// Created by Jonah Guymon on 11/25/26.
//

#pragma once
#include <tuple>
#include "oracleCreator.hpp"
#include "scopeTracker.hpp"

using Node = OracleCreator::Node;


struct DagNode {
    const Node* line;
    std::vector<std::string> asmOutput;
    std::vector<std::string> dependencies;
    std::string ssaIden;
    MetaData metaData;
    bool immutable;

    DagNode(const Node* line, std::string name, MetaData metaData):
            line(line), ssaIden(name) ,metaData(metaData)
    {
            dependencies = {};
            immutable = false;
    }

    void insertDependencies(std::string DagNodes);

    constexpr void lock() {
        immutable=true;
    }


};



static auto getName(const Node* node) {
    while (node->data != "name" && !node->children.empty()) {

        node = node->children.at(0);
    }
    if (node->lexeme == "plz" || node->lexeme == "thx") {
        std::string ssa= "if";
        return ssa;
    }
    return node->lexeme;
}

 using Tracker= std::unordered_map<std::string,MetaData>;

class DeadCodeElim {

    //string is the unique ssa identifier , the first int is where it was generated,
    //and the second int is where it was last used
    std::map<std::string, int*> SSATable;

    //an if / elif / else chain that is still being read
    struct IfChain {
        int id;
        //every variable visible when the chain started, with its SSA version then
        std::vector<std::tuple<std::string, MetaData*, int>> before;
        //each finished branch: where in `order` it ends, and every variable's version there
        std::vector<std::pair<size_t, std::vector<int>>> branchEnds;
        int conditions = 0;   //if + elifs so far
        bool hasElse = false;
        bool awaitingNext = false;   //a branch just ended; an elif/else may follow
    };
    std::vector<IfChain> chains;   //nested chains, innermost last
    int nextChainId = 0;

    //how far below rbp the stack reaches at this point of the program (every slot made so
    //far, dead or not: slots are fixed before the sweep knows which values die)
    size_t stackDepth = 0;
    //SSA name -> its slot is [rbp-offset]
    std::unordered_map<std::string, size_t> slotOffsets;
    //turns CodeGen's [v_name] slots and marker lines into final assembly for one node,
    //making the node's slot if it has one
    std::vector<std::string> finalizeAsm(const std::string& name, const MetaData& data,
                                         const std::vector<std::string>& lines);
    size_t reserveSlot(const std::string& name, const MetaData& data);

    std::string chainLabel(const IfChain& chain, const std::string& what) const {
        return ".if" + std::to_string(chain.id) + "_" + what;
    }
    void addNode(const DagNode& node);
    void lockFrom(const std::unordered_set<std::string>& names);
    void addCondition(Node* line, int lineNum, ScopeTracker& st, const std::string& keyword);
    void finishChain(int lineNum, ScopeTracker& st);

public:
    //if (cond) plz / elif (cond) plz / else plz: call before opening the block's scope.
    //elif/else return false when there is no if chain for them to continue
    void beginIf(Node* line, int lineNum, ScopeTracker& st);
    bool beginElif(Node* line, int lineNum, ScopeTracker& st);
    bool beginElse(int lineNum);
    //the thx closing one of those blocks; chainContinues = the next line is an elif or else
    void endBranch(int lineNum, ScopeTracker& st, bool chainContinues);

    void updateIdenTable(const Node *root, ScopeTracker& st);
    void updateSSA(const Node* root, int lineNum, ScopeTracker& st);

    std::unordered_set<std::string> findDependencies(Node *root, ScopeTracker& st);

    void lockDAG(Node* root, size_t i, ScopeTracker& st);

    std::unordered_map<std::string,DagNode> graph;
    //SSA names in the order they were created; graph itself has no order
    std::vector<std::string> order;

    //writes the asmOutput of every node still in the graph, in program order, as one NASM file;
    //call after the sweep. Each node's asmOutput is already final when the node is made
    void writeAsm(const std::string& path) const;

    DeadCodeElim() {}
};

