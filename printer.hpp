//
// WAS MADE BY CLAUDE NOT MY ORIGINAL WORK
//
//
#pragma once

#include <iostream>
#include <string>

#include "oracleCreator.hpp"

using Node = OracleCreator::Node;

// "name (var3)", "+", "- [unary]", "Expr"
static std::string label(const Node* n) {
    std::string s = n->data;
    if (!n->lexeme.empty() && n->lexeme != n->data) s += " (" + n->lexeme + ")";
    if (n->isUnary) s += " [unary]";
    return s;
}

static void printTreeImpl(const Node* n, const std::string& prefix, bool last, bool root,
                          std::ostream& out) {
    out << prefix;
    if (!root) out << (last ? "└── " : "├── ");
    if (!n) { out << "(null)\n"; return; }  // shows holes instead of crashing
    out << label(n) << '\n';

    std::string childPrefix = prefix + (root ? "" : (last ? "    " : "│   "));
    for (size_t i = 0; i < n->children.size(); ++i)
        printTreeImpl(n->children[i], childPrefix, i + 1 == n->children.size(), false, out);
}

void printTree(const Node* root, std::ostream& out = std::cout) {
    printTreeImpl(root, "", true, true, out);
}

// One-line form: (= var8 (Call addTwo (Args var3 var4)))
std::string toSExpr(const Node* n) {
    if (!n) return "<null>";
    std::string text = n->lexeme.empty() ? n->data : n->lexeme;
    if (n->children.empty()) return text;
    std::string s = "(" + text;
    for (const Node* c : n->children) s += " " + toSExpr(c);
    return s + ")";
}