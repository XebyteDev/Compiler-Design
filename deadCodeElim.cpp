//
// Created by Jonah Guymon on 11/25/26.
//

#include "deadCodeElim.hpp"
#include "codeGen.hpp"

#include <deque>
#include <fstream>

//must be passed in by something that has already checked that it is a DeclareVar statement
void DeadCodeElim::updateIdenTable(const Node *root, ScopeTracker& st) {
    //declarations go in the current scope only, so an inner block may shadow an outer name
    auto idenTable = st.current;
    auto varName=getName(root);
    if (idenTable->contains(varName)) {
        std::cerr<<"this identifier has been already defined in this scope"<<std::endl;
        return;
    }
    MetaData data;
    if (varName!="if") {
        data= MetaData(root);
    }else {
        data= MetaData(varName);
    }
    idenTable->try_emplace(varName,data);
}


void DeadCodeElim::updateSSA(const Node* root, int lineNum, ScopeTracker& st) {
    auto idenTable = st.current;
    auto varName=getName(root);
    MetaData* data;
    if (varName=="if") {
        //plz/thx markers are tracked per scope
        if (!idenTable->contains(varName)) {
            updateIdenTable(root, st);
        }
        data = &idenTable->at(varName);
    }else {
        //a variable may have been declared in any enclosing scope
        data = st.lookup(varName);
        if (!data) {
            std::cerr<<"this identifier has not been previously defined: "<<varName<<std::endl;
            return;
        }
    }

    //next free suffix for this name in any scope (data->current still names the old value,
    //which the right-hand side below must read)
    auto suffix = st.generateSuffix(varName);

    std::string ssa_iden=varName+"_"+std::to_string(suffix);

    DagNode node{root, ssa_iden, *data};

    if (varName!="if") {
        auto expr=root->children.at(1);
        auto dependencies = findDependencies(expr, st);

        for (const auto& dependency: dependencies) {

            node.dependencies.push_back(dependency);

            SSATable.at(dependency)[1] = lineNum;
        }

        //generate now, while names on the right still resolve to the versions this line reads
        node.asmOutput = CodeGen::assign(ssa_iden, *data, expr, st);
    }
    if (graph.emplace(ssa_iden, node).second) {   // .second is false if the name already existed
        order.push_back(ssa_iden);
    }
    data->current = suffix;

    SSATable.emplace(ssa_iden,new int[2]{lineNum, lineNum});
    for (auto pair: SSATable) {
        std::cout<<std::boolalpha<<std::endl;
        std::cout<<pair.first<<", "<<(*pair.second)<<" "<< (*(pair.second+1))<< "\t "<< graph.at(ssa_iden).immutable<<std::endl;
    }
}


std::unordered_set<std::string> DeadCodeElim::findDependencies(Node *root, ScopeTracker& st) {
    std::unordered_set<std::string> dependencies;

    //current SSA name of a variable, looked up through the enclosing scopes
    auto currentVersion = [&](const std::string& name) {
        //the tokenizer hands true/false to the parser as names
        if (name == "true" || name == "false") return;
        //skip declarations that have no value yet: in `a:int32 = a;` inside a block,
        //the right-hand `a` is the outer one
        auto data = st.lookup(name, true);
        if (!data) {
            std::cerr<<"use of undeclared identifier: "<<name<<std::endl;
            return;
        }
        dependencies.insert(name+"_"+std::to_string(data->current));
    };

    std::deque<Node*> bfs;
    bfs.push_back(root);
    while (!bfs.empty()){
        auto n=bfs.front();
        bfs.pop_front();
        for (auto i: n->children) {
            if (i->data!="name") {
                bfs.push_back(i);
            }else {
                //this breaks with dead code ; need to fix
                currentVersion(i->lexeme);
            }
        }
        if ( n->data=="name") {
            currentVersion(n->lexeme);
        }

    }
   return dependencies;
}


void DeadCodeElim::lockDAG(Node* root, size_t lineNum, ScopeTracker& st) {
    //create dag node
    DagNode lock{root, "call_"+std::to_string(lineNum), MetaData{}};
    lock.immutable=true;
    lock.asmOutput = CodeGen::call(root, st);
    //keep the call itself in the graph so it survives the sweep and is written out in order
    if (graph.emplace(lock.ssaIden, lock).second) {
        order.push_back(lock.ssaIden);
    }

    auto args = root->children.at(1);

    //set all dependencies to immutable
    lockFrom(findDependencies(args, st));
}


//locks every named node and everything it was built from, so the sweep keeps them
void DeadCodeElim::lockFrom(const std::unordered_set<std::string>& names) {
    std::deque<std::string> bfs(names.begin(), names.end());
    while (!bfs.empty()) {
        auto edge = bfs.front();  bfs.pop_front();
        auto it = graph.find(edge);
        if (it == graph.end() || it->second.immutable) continue;   //already locked, so its deps are too
        it->second.lock();
        for (const auto& depend : it->second.dependencies) {
            bfs.push_back(depend);
        }
    }
}


void DeadCodeElim::addNode(const DagNode& node) {
    if (graph.emplace(node.ssaIden, node).second) {
        order.push_back(node.ssaIden);
    }
}


void DeadCodeElim::addCondition(Node* line, int lineNum, ScopeTracker& st, const std::string& keyword) {
    auto& chain = chains.back();
    //where the previous condition jumps when it is false (none for the first)
    auto labelBefore = chain.conditions == 0 ? "" : chainLabel(chain, "next" + std::to_string(chain.conditions));
    ++chain.conditions;

    // Line[if, BoolCondPlz[cond, plz]]
    Node* cond = line->children.at(1)->children.at(0);
    DagNode node{line, chainLabel(chain, "cond" + std::to_string(chain.conditions)).substr(1), MetaData{}};
    node.immutable = true;   //control flow always stays
    node.asmOutput = CodeGen::condition(keyword, cond, st,
                                        chainLabel(chain, "next" + std::to_string(chain.conditions)), labelBefore);
    addNode(node);
    //whatever the condition reads has to be computed, whether or not the branch keeps anything
    lockFrom(findDependencies(cond, st));
}


void DeadCodeElim::beginIf(Node* line, int lineNum, ScopeTracker& st) {
    IfChain chain;
    chain.id = nextChainId++;
    chain.startPos = order.size();
    for (auto& [name, data] : st.visible()) {
        chain.before.emplace_back(name, data, data->current);
    }
    chains.push_back(std::move(chain));
    addCondition(line, lineNum, st, "if");
}


bool DeadCodeElim::beginElif(Node* line, int lineNum, ScopeTracker& st) {
    if (chains.empty() || !chains.back().awaitingNext || chains.back().hasElse) {
        std::cerr<<"elif without an if before it (statement "<<lineNum<<")"<<std::endl;
        return false;
    }
    chains.back().awaitingNext = false;
    addCondition(line, lineNum, st, "elif");
    return true;
}


bool DeadCodeElim::beginElse(int lineNum) {
    if (chains.empty() || !chains.back().awaitingNext || chains.back().hasElse) {
        std::cerr<<"else without an if before it (statement "<<lineNum<<")"<<std::endl;
        return false;
    }
    auto& chain = chains.back();
    chain.awaitingNext = false;
    chain.hasElse = true;
    //the last condition jumps here when it is false
    DagNode node{nullptr, chainLabel(chain, "else").substr(1), MetaData{}};
    node.immutable = true;
    node.asmOutput = CodeGen::label(chainLabel(chain, "next" + std::to_string(chain.conditions)));
    node.asmOutput.insert(node.asmOutput.begin() + 1, "    ; else");
    addNode(node);
    return true;
}


void DeadCodeElim::endBranch(int lineNum, ScopeTracker& st, bool chainContinues) {
    if (chains.empty()) return;
    auto& chain = chains.back();

    //each variable's version at the end of this branch
    std::vector<int> versions;
    for (auto& [name, data, before] : chain.before) {
        versions.push_back(data->current);
    }
    //the copies into the merged values go here, before the jump
    chain.branchEnds.emplace_back(order.size(), versions);

    DagNode jump{nullptr, chainLabel(chain, "done" + std::to_string(chain.branchEnds.size())).substr(1), MetaData{}};
    jump.immutable = true;
    jump.asmOutput = CodeGen::jump(chainLabel(chain, "end"));
    addNode(jump);

    //only one branch runs, so the next one starts from the values before the chain again
    for (auto& [name, data, before] : chain.before) {
        data->current = before;
    }
    chain.awaitingNext = true;

    if (!chainContinues) finishChain(lineNum, st);
}


void DeadCodeElim::finishChain(int lineNum, ScopeTracker& st) {
    IfChain chain = std::move(chains.back());
    chains.pop_back();

    DagNode end{nullptr, chainLabel(chain, "end").substr(1), MetaData{}};
    end.immutable = true;
    if (!chain.hasElse) {
        //no else: the last condition failing just skips to the end
        end.asmOutput = CodeGen::label(chainLabel(chain, "next" + std::to_string(chain.conditions)));
    }
    for (const auto& line : CodeGen::label(chainLabel(chain, "end"))) end.asmOutput.push_back(line);
    addNode(end);

    // phi: every variable some branch changed gets one new version after the chain. It has its
    // own slot (made before the first condition), starting as the old value if any path keeps
    // that, and each branch that changed the variable copies its last version in before leaving.
    struct Insert { size_t pos; size_t index; std::string name; };
    std::vector<Insert> inserts;

    for (size_t v = 0; v < chain.before.size(); ++v) {
        auto& [name, data, before] = chain.before[v];

        bool changed = false;
        bool keepsOld = !chain.hasElse;   //with no else, failing every condition keeps the old value
        for (auto& [pos, versions] : chain.branchEnds) {
            if (versions[v] == before) keepsOld = true;
            else changed = true;
        }
        if (!changed) continue;

        auto suffix = st.generateSuffix(name);
        auto merged = name + "_" + std::to_string(suffix);
        auto oldName = name + "_" + std::to_string(before);

        DagNode slot{nullptr, merged, *data};
        for (auto& [pos, versions] : chain.branchEnds) {
            if (versions[v] == before) continue;
            auto from = name + "_" + std::to_string(versions[v]);
            DagNode copy{nullptr, merged + "<-" + from, MetaData{}};
            copy.asmOutput = CodeGen::copy(merged, from, *data);
            copy.dependencies = {from};
            //the copy is only needed if the merged value is: locking the merged value locks this
            slot.dependencies.push_back(copy.ssaIden);
            graph.emplace(copy.ssaIden, copy);
            inserts.push_back({pos, inserts.size(), copy.ssaIden});
        }
        if (keepsOld) slot.dependencies.push_back(oldName);
        slot.asmOutput = CodeGen::mergeSlot(merged, keepsOld ? oldName : "", *data);
        graph.emplace(merged, slot);
        inserts.push_back({chain.startPos, inserts.size(), merged});

        SSATable.emplace(merged, new int[2]{lineNum, lineNum});
        data->current = suffix;
    }

    //insert back to front, so the positions recorded earlier are still right when used
    std::sort(inserts.begin(), inserts.end(), [](const Insert& a, const Insert& b) {
        return a.pos != b.pos ? a.pos > b.pos : a.index > b.index;
    });
    for (const auto& insert : inserts) {
        order.insert(order.begin() + insert.pos, insert.name);
    }
}





void DeadCodeElim::writeAsm(const std::string& path) const {
    std::ofstream out(path);
    if (!out.is_open()) {
        std::cerr<<"could not open "<<path<<" for writing"<<std::endl;
        return;
    }

    out << "; generated by complier_design\n"
        << "; build and run on x86-64 Linux:\n"
        << ";   nasm -f elf64 output.asm -o output.o && gcc output.o -o output && ./output\n\n"
        << "default rel\n"
        << "global main\n"
        << "extern printf\n\n"
        << "section .data\n"
        << "fmt_next: db \"%d \", 0\n"
        << "fmt_last: db \"%d\", 10, 0\n\n"
        << "section .text\n"
        << "main:\n"
        << "    push rbp\n"
        << "    mov rbp, rsp\n";

    //every surviving value gets a slot its own size just below the previous one, made when it
    //is computed; `depth` is how far below rbp rsp sits at this point in the program
    std::unordered_map<std::string, size_t> offsets;
    size_t depth = 0;
    size_t callPadding = 0;

    //[v_a_3] -> [rbp-24]
    auto resolve = [&](std::string line) {
        const std::string prefix = "[" + CodeGen::slot("");
        for (size_t at = line.find(prefix); at != std::string::npos; at = line.find(prefix, at + 1)) {
            auto close = line.find(']', at);
            auto name = line.substr(at + prefix.size(), close - at - prefix.size());
            if (auto it = offsets.find(name); it != offsets.end()) {
                line.replace(at, close - at + 1, "[rbp-" + std::to_string(it->second) + "]");
            }
        }
        return line;
    };

    for (const auto& name : order) {
        auto it = graph.find(name);
        if (it == graph.end() || it->second.asmOutput.empty()) continue;

        //int32 -> 4 bytes, bool -> 1 byte, placed at an address that is a multiple of its size
        size_t slotAt = depth;
        if (CodeGen::pushesValue(it->second.metaData)) {
            size_t size = it->second.metaData.alignment;
            slotAt = (depth + size + size - 1) / size * size;
            offsets[name] = slotAt;
        }

        out << '\n';
        for (const auto& line : it->second.asmOutput) {
            if (line == CodeGen::allocMarker) {
                out << "    sub rsp, " << slotAt - depth << '\n';
                depth = slotAt;
            } else if (line == CodeGen::alignBeforeCall) {
                //rsp = rbp - depth, and rbp is 16-byte aligned
                callPadding = (16 - depth % 16) % 16;
                if (callPadding) out << "    sub rsp, " << callPadding << "                 ; 16-byte align rsp for the call\n";
            } else if (line == CodeGen::alignAfterCall) {
                if (callPadding) out << "    add rsp, " << callPadding << '\n';
            } else if (line == CodeGen::syncMarker) {
                //a jump can land here from code that made fewer slots; reset rsp to this point's depth
                if (depth == 0) out << "    mov rsp, rbp\n";
                else out << "    lea rsp, [rbp-" << depth << "]\n";
            } else {
                out << resolve(line) << '\n';
            }
        }
    }

    out << "\n    xor eax, eax\n"
        << "    leave\n"
        << "    ret\n\n"
        << "section .note.GNU-stack noalloc noexec nowrite progbits\n";
}
