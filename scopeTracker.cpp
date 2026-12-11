//
// Created by Jonah Guymon on 11/25/26.
//

#include "scopeTracker.hpp"
#include "deadCodeElim.hpp"

size_t ScopeTracker::enterScope() {
     size_t newScope =-1;
    try {
        newScope= scopes.size();
    }catch (std::out_of_range& e) {
        newScope=0;
    }
    scopes.push_back(Scope{newScope, currentID, {} });
    currentID = newScope;
    return newScope;
}

size_t ScopeTracker::exitScope() {
    //the global scope's parent is size_t(-1); leaving it would make every later lookup throw
    auto parent = scopes.at(currentID).getParent();
    if (parent >= scopes.size()) {
        std::cerr << "Cannot Exit The Global Scope (thx without a matching plz)" << std::endl;
        return currentID;
    }
    currentID = parent;
    return currentID;
}

 Tracker* ScopeTracker::newScope( bool isDeeper) {
    if (isDeeper) {
        enterScope();
    }else {
        exitScope();
    }
    current = getCurrentScope();
    return current;
}

std::vector<std::pair<std::string, MetaData*>> ScopeTracker::visible() {
    std::vector<std::pair<std::string, MetaData*>> found;
    std::unordered_set<std::string> seen;
    for (size_t id = currentID; id < scopes.size(); id = scopes[id].getParent()) {
        for (auto& [name, data] : scopes[id].getTracker()) {
            if (data.type == "if" || data.current < 0) continue;   //plz/thx markers, unassigned
            if (seen.insert(name).second) found.emplace_back(name, &data);
        }
    }
    return found;
}

MetaData* ScopeTracker::lookup(const std::string& name, bool assignedOnly) {
    //the global scope's parent is size_t(-1), which is past the end and stops the walk
    for (size_t id = currentID; id < scopes.size(); id = scopes[id].getParent()) {
        auto& table = scopes[id].getTracker();
        if (auto found = table.find(name); found != table.end()) {
            if (assignedOnly && found->second.current < 0) continue;
            return &found->second;
        }
    }
    return nullptr;
}

