//
// Created by Jonah Guymon on 9/1/26.
//
#include "constructNFA.hpp"
#include <print>
#include <vector>


//recursive descent regex parser - recurses on every binary operator and every grouping of terms
std::shared_ptr<Tokenizer::Node> Tokenizer::constructNFA
    (const std::string &input, size_t& i, const std::optional<std::shared_ptr<Node>>& curr, bool implicitConcat) {
    const auto root=std::make_shared<Node>(' ',999);
    auto current=curr.value_or(root);


    while (i<input.length()) {
        //after a grouping is completed in sub stree it need to be re-adjusted for the main loop
        auto start=i;
        std::shared_ptr<Node> node;
        bool grouping=false;

        //checks if a value is a grouping or a single operator/operand
        if (input[i]=='(') {
            node=subtree(input,i);
            node->precedence=998;
            grouping=true;
        }else {
            node=std::make_shared<Node>(input[i]);
            node->precedence=findPrecedence(node);
            if (node->value=='>'||node->value=='+')     implicitConcat=false;
            ++i;
        }

        if (node->value==')') {
            //this gives the tree it back to the caller of subtree
            break;
        }

        if (!grouping && node->value=='*') {
            insert(current,node);
            continue;
        }

        if (node->precedence == 0 || node->precedence == 998) {
            if (!implicitConcat){
                current->children[RIGHT]=node;
                implicitConcat=true;
                continue;
            }
                auto concat=std::make_shared<Node>('>',2);
                concat->children[RIGHT]=node;
                node=concat;
        }

        if (node->precedence != 0) {
            if (node->precedence >= current->precedence) {
                i=start;
                break;
            }
            insert(current,constructNFA(input,i,node,implicitConcat));
        }
    }
    if (!current->children[RIGHT]) {
        return std::make_shared<Node>('^',0);
    }
        return current;
}




void Tokenizer::insert(const std::shared_ptr<Node>& parent, const std::shared_ptr<Node>& child) {
        child->children[LEFT]=parent->children[RIGHT];
        parent->children[RIGHT]=child;
}





std::string Tokenizer::traverse(const std::shared_ptr<Node>& root) {
    std::string out;
    std::vector<std::pair<const Node*, bool>> stack;
    if (root) stack.emplace_back(root.get(), false);

    while (!stack.empty()) {
        auto [n, visited] = stack.back();
        stack.pop_back();
        if (visited) { out += n->value; continue; }
        stack.emplace_back(n, true);                          // node after children
        if (n->children[RIGHT]) stack.emplace_back(n->children[RIGHT].get(), false);
        if (n->children[LEFT])  stack.emplace_back(n->children[LEFT].get(),  false);
    }
    return out;
}
//could rework this as a way to make it less ambigious
short Tokenizer::findPrecedence(const std::shared_ptr<Node>& node) {
    switch (node->value) {
        case '+':
            return 3;
            break;
        case '>':
            return 2;
            break;
        case '*':
            return 1;
            break;
        case '(':
            [[fallthrough]];
        case ')':
            return 998;
            break;
        default:
            return node->precedence;
            break;
    }
}


std::shared_ptr<Tokenizer::Node> Tokenizer::subtree(const std::string& input, size_t& i) {
    ++i;                                              // skip '('
    const auto res = constructNFA(input, i);
    const auto sub = res->children[RIGHT];
    if (i < input.length() && input[i] == ')') ++i;   // skip ')'
    return sub ? sub : res;                           // res is the '^' node for "()"
}



