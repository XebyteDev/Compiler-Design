//
// Created by Jonah Guymon on 11/25/26.
//

#include "deadCodeElim.hpp"
#include <deque>

//must be passed in by something that has already checked that it is a DeclareVar statement
void DeadCodeElim::updateIdenTable(const Node *root) {
    auto varName=getName(root);
    if (idenTable.contains(varName)) {
        std::cerr<<"this identifier has been already defined in this scope"<<std::endl;
        return;
    }
    auto data= MetaData(root);
    idenTable.try_emplace(varName,data);
}

void DeadCodeElim::updateSSA(const Node* root, int lineNum) {
    auto varName=getName(root);
    if (!idenTable.contains(varName)) {
        std::cerr<<"this identifier has not been previously defined"<<std::endl;
        return;
    }
    //add one to the suffix of the variable name
    auto suffix = idenTable.at(varName).suffix++;

    std::string ssa_iden=varName+"_"+std::to_string(suffix);

    auto expr=root->children.at(1);
    auto dependencies = findDependencies(expr);

    for (auto dependency: dependencies) {
        //TODO: ADD IN DAG CONNECTIONS HERE

        SSATable.at(dependency)[1] = lineNum;
        //updateDAG(lineNum);
    }
    int placement[2]={lineNum,lineNum};
    SSATable.try_emplace(ssa_iden,*placement);
    for (auto pair: SSATable) {
        std::cout<<pair.first<<", "<<(*pair.second)<<" "<< (*(pair.second+1))<<std::endl;
    }
}


std::unordered_set<std::string> DeadCodeElim::findDependencies(Node *root) {
    std::unordered_set<std::string> dependencies;
    std::deque<Node*> bfs;
    bfs.push_back(root);
    while (!bfs.empty()){
        auto n=bfs.front();
        bfs.pop_front();
        for (auto i: n->children) {
            if (i->data!="name") {
                bfs.push_back(i);
            }else {
                auto x = i->lexeme+"_"+std::to_string(idenTable.at(i->lexeme).suffix-2);
                dependencies.insert(x);
            }
        }
    }
   return dependencies;
}

