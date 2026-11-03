//
// Created by Jonah Guymon on 11/2/26.
//
#include "condenseTree.hpp"



    // Detach the remembered operand from where it sits, leaving a hole to compact later.
    OracleCreator::Node* CondenseTree::takeOperand(Remembered& mem) {
        if (!mem.node) return nullptr;
        auto& kids = mem.parent->children;
        *std::find(kids.begin(), kids.end(), mem.node) = nullptr;
        Node* out = mem.node;
        mem = {};
        return out;
    }

    // Condenses n's subtree. Returns what replaces n in its parent (nullptr = remove n).
    OracleCreator::Node* CondenseTree::condense(Node* n, Remembered& mem) {
        Node* pending = nullptr;  // the "mark": operator in n still waiting for its right operand

        for (size_t i = 0; i < n->children.size(); ++i) {
            Node* c = n->children[i];
            if (!c) continue;  // hole left by takeOperand

            switch (c->pt) {
            case productionType::Delimiter:          // ( ) ; are structure only, drop them
                delete c;
                n->children[i] = nullptr;
                break;

            case productionType::Terminal:           // operand: remember it, never pair it yet
                mem = {n, c};
                break;

            case productionType::Operator:
                if (!c->isUnary) {                    // binary: grab the left operand right away
                    Node* left = takeOperand(mem);
                    if (!left) throw std::runtime_error("'" + c->lexeme + "' has no left operand");
                    c->children.push_back(left);
                }
                mem = {};  // its right operand must come after it, so forget anything older
                if (pending) throw std::runtime_error("two unmatched operators under " + n->data);
                pending = c;                          // mark n
                break;

                case productionType::NonTerminal: {
                    Node* r = condense(c, mem);
                    n->children[i] = r;
                    if (r) mem = {n, r};  // whole subtree is one value; replaces anything remembered inside it
                    break;
                }
            default:
                break;
            }

            // Back at a marked nonterminal: pair if an operand is waiting.
            if (pending && mem.node) {
                pending->children.push_back(takeOperand(mem));
                mem = {n, pending};                   // the finished operator is now an operand
                pending = nullptr;                    // unmark
            }
        }

        if (pending) throw std::runtime_error("'" + pending->lexeme + "' has no right operand");

        auto& kids = n->children;
        kids.erase(std::remove(kids.begin(), kids.end(), nullptr), kids.end());

        if (kids.empty()) { delete n; return nullptr; }          // epsilon or fully drained
        if (kids.size() == 1) {                                   // single-child nonterminal: splice out
            Node* only = kids[0];
            kids.clear();  // so a future ~Node() that deletes children can't free it
            delete n;
            return only;   // caller re-remembers it if it's an operand, so mem never dangles
        }
        return n;
    }


    void CondenseTree::reduceTree(Node* root) {
        Remembered mem;
        for (auto& child : root->children)
            if (child && child->pt == productionType::NonTerminal)
                child = condense(child, mem);
        auto& kids = root->children;
        kids.erase(std::remove(kids.begin(), kids.end(), nullptr), kids.end());
    }

