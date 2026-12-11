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
        node.asmOutput = finalizeAsm(ssa_iden, *data, CodeGen::assign(ssa_iden, *data, expr, st));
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
    lock.asmOutput = finalizeAsm(lock.ssaIden, lock.metaData, CodeGen::call(root, st));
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
    node.asmOutput = finalizeAsm(node.ssaIden, node.metaData,
                                 CodeGen::condition(keyword, cond, st,
                                                    chainLabel(chain, "next" + std::to_string(chain.conditions)),
                                                    labelBefore));
    addNode(node);
    //whatever the condition reads has to be computed, whether or not the branch keeps anything
    lockFrom(findDependencies(cond, st));
}


void DeadCodeElim::beginIf(Node* line, int lineNum, ScopeTracker& st) {
    IfChain chain;
    chain.id = nextChainId++;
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
    auto lines = CodeGen::label(chainLabel(chain, "next" + std::to_string(chain.conditions)));
    lines.insert(lines.begin() + 1, "    ; else");
    node.asmOutput = finalizeAsm(node.ssaIden, node.metaData, lines);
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
    jump.asmOutput = finalizeAsm(jump.ssaIden, jump.metaData, CodeGen::jump(chainLabel(chain, "end")));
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

    // phi: every variable some branch changed gets one new version after the chain, with its own
    // slot. The slot is made now, below everything the chain made, and every path through the
    // chain copies its own version of the variable in before reaching the end: each branch just
    // before its jump, and (with no else) the path where every condition was false.
    struct Merge { std::string name; MetaData* data; std::string oldName; DagNode slot; };
    std::vector<Merge> merges;
    std::vector<std::vector<std::string>> fromPerBranch(chain.branchEnds.size());

    for (size_t v = 0; v < chain.before.size(); ++v) {
        auto& [name, data, before] = chain.before[v];

        bool changed = false;
        for (auto& [pos, versions] : chain.branchEnds) {
            if (versions[v] != before) changed = true;
        }
        if (!changed) continue;

        auto suffix = st.generateSuffix(name);
        auto merged = name + "_" + std::to_string(suffix);
        auto at = reserveSlot(merged, *data);

        DagNode slot{nullptr, merged, *data};
        slot.asmOutput = {"    ; " + merged + " = phi of " + name + " after the if chain, at [rbp-"
                          + std::to_string(at) + "] (each path through the chain sets it)"};
        merges.push_back({name, data, name + "_" + std::to_string(before), slot});
        for (size_t b = 0; b < chain.branchEnds.size(); ++b) {
            fromPerBranch[b].push_back(name + "_" + std::to_string(chain.branchEnds[b].second[v]));
        }

        SSATable.emplace(merged, new int[2]{lineNum, lineNum});
        data->current = suffix;
    }

    //one copy node per merged variable per path; it is only kept if the merged value is,
    //since locking the merged value locks its copies (and through them, what they copy)
    auto makeCopy = [&](Merge& merge, const std::string& from, const std::string& path) {
        DagNode copy{nullptr, merge.slot.ssaIden + "<-" + from + "@" + path, MetaData{}};
        copy.asmOutput = finalizeAsm(copy.ssaIden, copy.metaData, CodeGen::copy(merge.slot.ssaIden, from, *merge.data));
        copy.dependencies = {from};
        merge.slot.dependencies.push_back(copy.ssaIden);
        return copy;
    };

    struct Insert { size_t pos; size_t index; std::string name; };
    std::vector<Insert> inserts;
    for (size_t b = 0; b < chain.branchEnds.size(); ++b) {
        for (size_t m = 0; m < merges.size(); ++m) {
            auto copy = makeCopy(merges[m], fromPerBranch[b][m], "branch" + std::to_string(b + 1));
            graph.emplace(copy.ssaIden, copy);
            inserts.push_back({chain.branchEnds[b].first, inserts.size(), copy.ssaIden});
        }
    }

    if (!chain.hasElse) {
        //no else: the last condition failing lands here and keeps the old values
        DagNode skip{nullptr, chainLabel(chain, "skip").substr(1), MetaData{}};
        skip.immutable = true;
        skip.asmOutput = finalizeAsm(skip.ssaIden, skip.metaData,
                                     CodeGen::label(chainLabel(chain, "next" + std::to_string(chain.conditions))));
        addNode(skip);
        for (auto& merge : merges) {
            addNode(makeCopy(merge, merge.oldName, "skip"));
        }
    }

    DagNode end{nullptr, chainLabel(chain, "end").substr(1), MetaData{}};
    end.immutable = true;
    end.asmOutput = finalizeAsm(end.ssaIden, end.metaData, CodeGen::label(chainLabel(chain, "end")));
    addNode(end);
    for (auto& merge : merges) {
        addNode(merge.slot);
    }

    //the branch copies go back where each branch ended (before its jump); insert back to front,
    //so the positions recorded earlier are still right when used
    std::sort(inserts.begin(), inserts.end(), [](const Insert& a, const Insert& b) {
        return a.pos != b.pos ? a.pos > b.pos : a.index > b.index;
    });
    for (const auto& insert : inserts) {
        order.insert(order.begin() + insert.pos, insert.name);
    }
}


size_t DeadCodeElim::reserveSlot(const std::string& name, const MetaData& data) {
    //int32 -> 4 bytes, bool -> 1 byte, at an address that is a multiple of its size
    size_t size = data.alignment;
    stackDepth = (stackDepth + size + size - 1) / size * size;
    slotOffsets[name] = stackDepth;
    return stackDepth;
}


std::vector<std::string> DeadCodeElim::finalizeAsm(const std::string& name, const MetaData& data,
                                                   const std::vector<std::string>& lines) {
    //rsp is always set relative to rbp, never moved by `sub rsp, n`, so this code stays right
    //whichever nodes before it the sweep removes
    auto rspAt = [](size_t depth) {
        return depth == 0 ? std::string("    mov rsp, rbp") : "    lea rsp, [rbp-" + std::to_string(depth) + "]";
    };

    std::vector<std::string> out;
    for (auto line : lines) {
        if (line == CodeGen::allocMarker) {
            auto at = reserveSlot(name, data);
            out.push_back(rspAt(at) + "            ; make room for " + name + " (" + data.type + ", "
                          + std::to_string(data.alignment) + " bytes)");
        } else if (line == CodeGen::alignBeforeCall) {
            //rbp is 16-byte aligned, so rsp is too when its depth below rbp is a multiple of 16
            out.push_back(rspAt((stackDepth + 15) / 16 * 16) + "            ; 16-byte align rsp for the call");
        } else if (line == CodeGen::alignAfterCall || line == CodeGen::syncMarker) {
            out.push_back(rspAt(stackDepth));
        } else {
            //[v_a_3] -> [rbp-24]
            const std::string prefix = "[" + CodeGen::slot("");
            for (size_t at = line.find(prefix); at != std::string::npos; at = line.find(prefix, at + 1)) {
                auto close = line.find(']', at);
                auto slotName = line.substr(at + prefix.size(), close - at - prefix.size());
                if (auto it = slotOffsets.find(slotName); it != slotOffsets.end()) {
                    line.replace(at, close - at + 1, "[rbp-" + std::to_string(it->second) + "]");
                }
            }
            out.push_back(line);
        }
    }
    return out;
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

    //every node's assembly was finished when the node was made; print the ones the sweep kept
    for (const auto& name : order) {
        auto it = graph.find(name);
        if (it == graph.end() || it->second.asmOutput.empty()) continue;
        out << '\n';
        for (const auto& line : it->second.asmOutput) {
            out << line << '\n';
        }
    }

    out << "\n    xor eax, eax\n"
        << "    leave\n"
        << "    ret\n\n"
        << "section .note.GNU-stack noalloc noexec nowrite progbits\n";
}
