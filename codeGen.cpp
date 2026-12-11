//
// Created by Jonah Guymon on 12/11/26.
//

#include "codeGen.hpp"

static const std::string indent = "    ";

// the SSA name a source name refers to at this point, e.g. a -> a_3 (skips declarations
// that have no value yet, same as findDependencies)
std::string CodeGen::ssaName(const std::string& name, ScopeTracker& st) {
    auto data = st.lookup(name, true);
    return data ? name + "_" + std::to_string(data->current) : name;
}

// readable form of an expression for the comment above its code: a_2 * 2
std::string CodeGen::describe(const Node* n, ScopeTracker& st) {
    if (n->data == "name") return ssaName(n->lexeme, st);
    if (n->pt == OracleCreator::productionType::Operator) {
        if (n->isUnary) return n->data + describe(n->children.at(0), st);
        return "(" + describe(n->children.at(0), st) + " " + n->data + " "
                   + describe(n->children.at(1), st) + ")";
    }
    if (n->children.size() == 1) return describe(n->children[0], st);
    return n->lexeme.empty() ? n->data : n->lexeme;
}

static std::string withoutOuterParens(std::string s) {
    if (s.size() >= 2 && s.front() == '(' && s.back() == ')') return s.substr(1, s.size() - 2);
    return s;
}

// leaves the expression's value in eax
void CodeGen::expression(const Node* n, ScopeTracker& st, std::vector<std::string>& out) {
    if (n->data == "num") {
        out.push_back(indent + "mov eax, " + n->lexeme);
        return;
    }

    if (n->data == "name") {
        //the tokenizer hands true/false to the parser as names
        if (n->lexeme == "true" || n->lexeme == "false") {
            out.push_back(indent + "mov eax, " + std::string(n->lexeme == "true" ? "1" : "0"));
            return;
        }
        auto data = st.lookup(n->lexeme, true);
        if (!data) {
            out.push_back(indent + "xor eax, eax                ; undeclared: " + n->lexeme);
            return;
        }
        out.push_back(load(ssaName(n->lexeme, st), *data));
        return;
    }

    if (n->pt == OracleCreator::productionType::Operator) {
        const auto& op = n->data;

        if (n->isUnary) {
            expression(n->children.at(0), st, out);
            if (op == "-") out.push_back(indent + "neg eax");
            return;
        }

        // right side first and parked in 4 bytes on the stack, so the left side ends up in eax
        // and the right in ecx; nested operators just park deeper
        expression(n->children.at(1), st, out);
        out.push_back(indent + "sub rsp, 4");
        out.push_back(indent + "mov dword [rsp], eax");
        expression(n->children.at(0), st, out);
        out.push_back(indent + "mov ecx, dword [rsp]");
        out.push_back(indent + "add rsp, 4");

        if (op == "+") out.push_back(indent + "add eax, ecx");
        else if (op == "-") out.push_back(indent + "sub eax, ecx");
        else if (op == "*") out.push_back(indent + "imul eax, ecx");
        else if (op == "/" || op == "%") {
            out.push_back(indent + "cdq");                  // sign-extend eax into edx:eax
            out.push_back(indent + "idiv ecx");             // eax = quotient, edx = remainder
            if (op == "%") out.push_back(indent + "mov eax, edx");
        } else {
            static const std::unordered_map<std::string, std::string> setcc = {
                {"==", "sete"}, {"!=", "setne"}, {"<", "setl"},
                {"<=", "setle"}, {">", "setg"}, {">=", "setge"},
            };
            if (auto it = setcc.find(op); it != setcc.end()) {
                out.push_back(indent + "cmp eax, ecx");
                out.push_back(indent + it->second + " al");
                out.push_back(indent + "movzx eax, al");
            } else {
                out.push_back(indent + "; operator " + op + " is not supported yet");
            }
        }
        return;
    }

    // a leftover wrapper node with one child, e.g. from ( Expr )
    if (n->children.size() == 1) {
        expression(n->children[0], st, out);
        return;
    }

    out.push_back(indent + "xor eax, eax                ; not supported yet: " + n->data);
}


std::vector<std::string> CodeGen::assign(const std::string& ssaName, const MetaData& data,
                                         const Node* expr, ScopeTracker& st) {
    std::vector<std::string> out;
    out.push_back(indent + "; " + ssaName + " = " + withoutOuterParens(describe(expr, st)));

    if (data.type == "string80") {
        out.push_back(indent + "; string80 is not supported yet");
        return out;
    }

    expression(expr, st, out);
    // the value goes onto the stack the moment it exists, in a slot its own size
    out.push_back(allocMarker);
    out.push_back(store(ssaName, data));
    return out;
}


std::string CodeGen::load(const std::string& ssaName, const MetaData& data) {
    if (data.alignment == 1) return indent + "movzx eax, byte [" + slot(ssaName) + "]";
    return indent + "mov eax, dword [" + slot(ssaName) + "]";
}

std::string CodeGen::store(const std::string& ssaName, const MetaData& data) {
    if (data.alignment == 1) return indent + "mov byte [" + slot(ssaName) + "], al";
    return indent + "mov dword [" + slot(ssaName) + "], eax";
}


std::vector<std::string> CodeGen::condition(const std::string& keyword, const Node* cond, ScopeTracker& st,
                                            const std::string& falseLabel, const std::string& labelBefore) {
    std::vector<std::string> out;
    if (!labelBefore.empty()) out = label(labelBefore);
    out.push_back(indent + "; " + keyword + " (" + withoutOuterParens(describe(cond, st)) + ")");
    expression(cond, st, out);
    out.push_back(indent + "test eax, eax");
    out.push_back(indent + "jz " + falseLabel);
    return out;
}

std::vector<std::string> CodeGen::label(const std::string& name) {
    return {name + ":", syncMarker};
}

std::vector<std::string> CodeGen::jump(const std::string& name) {
    return {indent + "jmp " + name};
}

std::vector<std::string> CodeGen::mergeSlot(const std::string& merged, const std::string& initFrom,
                                            const MetaData& data) {
    std::vector<std::string> out;
    if (initFrom.empty()) {
        out.push_back(indent + "; " + merged + " = value after the if chain (every branch sets it)");
        out.push_back(allocMarker);
    } else {
        out.push_back(indent + "; " + merged + " = value after the if chain, " + initFrom + " unless a branch changes it");
        out.push_back(load(initFrom, data));
        out.push_back(allocMarker);
        out.push_back(store(merged, data));
    }
    return out;
}

std::vector<std::string> CodeGen::copy(const std::string& dst, const std::string& src, const MetaData& data) {
    return {indent + "; " + dst + " = " + src, load(src, data), store(dst, data)};
}


std::vector<std::string> CodeGen::call(const Node* line, ScopeTracker& st) {
    std::vector<std::string> out;
    const auto& callee = line->children.at(0)->lexeme;

    // print(a) has the argument itself as children[1]; print(a, b) has an Args node, and from
    // three arguments on the rest nest inside ArgsPrime: Args[a, ArgsPrime[b, c]]
    std::vector<const Node*> args;
    auto collect = [&](auto& self, const Node* n) -> void {
        if (n->data == "Args" || n->data == "ArgsPrime") {
            for (const auto* child : n->children) self(self, child);
        } else {
            args.push_back(n);
        }
    };
    if (line->children.size() > 1) collect(collect, line->children[1]);

    std::string shown;
    for (const auto* arg : args) shown += (shown.empty() ? "" : ", ") + withoutOuterParens(describe(arg, st));
    out.push_back(indent + "; " + callee + "(" + shown + ")");

    if (callee != "print") {
        out.push_back(indent + "; calls to " + callee + " are not supported yet");
        return out;
    }

    // one printf per argument: "%d " between them, "%d\n" after the last
    for (size_t i = 0; i < args.size(); ++i) {
        expression(args[i], st, out);
        out.push_back(indent + "mov esi, eax");
        out.push_back(indent + "lea rdi, [" + std::string(i + 1 == args.size() ? "fmt_last" : "fmt_next") + "]");
        out.push_back(indent + "xor eax, eax");            // printf is variadic: al = number of vector args
        out.push_back(alignBeforeCall);
        out.push_back(indent + "call printf wrt ..plt");
        out.push_back(alignAfterCall);
    }
    return out;
}
