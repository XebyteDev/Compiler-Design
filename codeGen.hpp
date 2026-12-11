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
// (int32 = 4 bytes, bool = 1 byte), just below the previous one. Instructions refer to it
// as [v_<ssa name>] for now: which values survive (and so how deep each one sits) is only
// known after the sweep, and DeadCodeElim::writeAsm swaps in the real [rbp-N] then.
//
// writeAsm also expands these marker lines, since they depend on that same stack depth:
//   allocMarker      -> sub rsp, <size of this value's slot (plus padding)>
//   alignBeforeCall  -> sub rsp, n so rsp is 16-byte aligned for a call
//   alignAfterCall   -> add rsp, n to undo it
//   syncMarker       -> lea rsp, [rbp-depth] after a jump target: whichever way the jump
//                       came, rsp is set back to the depth the code below expects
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

    // the slot for a variable's merged value after an if chain; starts as initFrom unless that is empty
    static std::vector<std::string> mergeSlot(const std::string& merged, const std::string& initFrom,
                                              const MetaData& data);
    // dst = src, where dst's slot already exists (end of a branch writing the merged value)
    static std::vector<std::string> copy(const std::string& dst, const std::string& src, const MetaData& data);

    // types that produce a value on the stack (string80 is not compiled yet)
    static bool pushesValue(const MetaData& data) { return data.type == "int32" || data.type == "bool"; }

    // `ssaName = expr`, where data is the variable being assigned
    static std::vector<std::string> assign(const std::string& ssaName, const MetaData& data,
                                           const Node* expr, ScopeTracker& st);

    // a call statement such as print(a, b + 1)
    static std::vector<std::string> call(const Node* line, ScopeTracker& st);
};
