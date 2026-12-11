//
// Created by Jonah Guymon on 12/11/26.
//
#pragma once
#include <string>
#include <vector>
#include "oracleCreator.hpp"
#include "scopeTracker.hpp"

// Turns one statement's tree into x86-64 NASM (Linux, System V ABI, linked against libc for printf).
//
// Every SSA value is put on the stack as soon as it is computed, in a slot its own size
// (int32 = 4 bytes, bool = 1 byte), just below the previous one. The functions here write
// [v_<ssa name>] for a slot and a few marker lines for anything that depends on how deep
// the stack is; DeadCodeElim::finalizeAsm swaps in the real values the moment a node is
// made, so every DagNode holds finished assembly before the sweep:
//   [v_a_3]          -> [rbp-N], a_3's slot
//   allocMarker      -> lea rsp, [rbp-N]: make this value's slot
//   alignBeforeCall  -> lea rsp, [rbp-M]: rsp 16-byte aligned for a call
//   alignAfterCall   -> lea rsp, [rbp-depth]: back again
//   syncMarker       -> lea rsp, [rbp-depth]: after a jump target, whichever way the jump came
// rsp is always set relative to rbp rather than moved by `sub rsp, n`, so a node's code is
// still right when the sweep removes the nodes before it.
//
// Must be called while the ScopeTracker is at the statement being translated,
// so names resolve to the SSA versions that statement reads.
class CodeGen {
    using Node = OracleCreator::Node;

    static void expression(const Node* n, ScopeTracker& st, std::vector<std::string>& out);
    static std::string describe(const Node* n, ScopeTracker& st);
    static std::string ssaName(const std::string& name, ScopeTracker& st);
    static std::string load(const std::string& ssaName, const MetaData& data);
    static std::string store(const std::string& ssaName, const MetaData& data);

public:
    static std::string slot(const std::string& ssaName) { return "v_" + ssaName; }

    static constexpr auto alignBeforeCall = ";@align-before-call";
    static constexpr auto alignAfterCall  = ";@align-after-call";
    static constexpr auto allocMarker     = ";@alloc";
    static constexpr auto syncMarker      = ";@sync-rsp";

    // `if (cond)` / `elif (cond)`: jumps to falseLabel when cond is 0.
    // labelBefore (for elif) is where the previous condition jumps when it fails
    static std::vector<std::string> condition(const std::string& keyword, const Node* cond, ScopeTracker& st,
                                              const std::string& falseLabel, const std::string& labelBefore = "");

    static std::vector<std::string> label(const std::string& name);
    static std::vector<std::string> jump(const std::string& name);

    // dst = src at the end of one path through an if chain, where dst is the variable's merged
    // value after the chain; dst's slot sits below everything the chain made, so rsp is moved
    // down to cover it first
    static std::vector<std::string> copy(const std::string& dst, const std::string& src, const MetaData& data);

    // `ssaName = expr`, where data is the variable being assigned
    static std::vector<std::string> assign(const std::string& ssaName, const MetaData& data,
                                           const Node* expr, ScopeTracker& st);

    // a call statement such as print(a, b + 1)
    static std::vector<std::string> call(const Node* line, ScopeTracker& st);
};
