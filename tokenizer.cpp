//
// Created by Jonah Guymon on 9/1/26.
//
#include "tokenizer.h"
#include <iostream>
#include <unordered_set>

static int depth=0;
static int offset=0;


std::shared_ptr<Tokenizer::Node> Tokenizer::postfix(std::string input) {
    const std::unordered_set operators={'(',')','+','>','*'};
        //intialize the root and current Nodes
        std::shared_ptr<Node> root=std::make_shared<Node>(' ',ROOT,nullptr,nullptr);
        auto current=root;

        for (int i=0; i<input.size(); i++) {
            char c= input[i];
            //declaring a Node and then finding its type using ternary operator
            std::shared_ptr<Node> node=std::make_shared<Node>(c,NONE,nullptr,nullptr);
            operators.contains(c) ? node->type=OP : node->type=IDEN;

            switch (node->type) {
                case OP:
                    switch (c) {
                        case '>':
                            //the only difference between or and concat is precedence
                            node->precedence=2;
                        case '+':
                            node->precedence=1;
                            //TODO: push down the left side of the tree and connect it to the left side of the node and set to current
                            insert(node, current, 'l');
                            current=node;
                            break;
                        case '(':
                            //TODO: recurse until the ending bracket then append the sub-problem to the right
                            depth++;
                            current->right=postfix(input.substr(i,std::string::npos));
                            i+=offset;
                            break;
                        case ')':
                            //TODO: return the pointer of the root node made by the recursive call
                            depth--;
                            offset=input.substr(0, i).size();
                            return root->left;
                            break;
                        case '*':
                            //TODO: push down the right side of the tree and insert the closure symbol
                            if (!current->right) {
                                insert(node, current, 'l');
                            }else {
                                insert(node, current,'r');
                            }
                            break;
                        default:
                    }
                    break;
                case IDEN:
                    // 1 symbol case
                    if (operators.contains(input[i-1])) {
                        current->left=node;
                    }else {
                        // 2+ symbol case
                        auto concat= std::make_shared<Node>('>',OP,nullptr,node);
                        insert(concat,current,'l');
                    }
                    break;
                default:
                    std::cout<<"how did you get here?"<<std::endl;
            }
        }

         return root;
    }

    void Tokenizer::insert(std::shared_ptr<Node> appendNode, std::shared_ptr<Node> root, char side){
        if (side=='r') {
            appendNode->right=root->right;
            root->right=appendNode;
        }else {
            appendNode->left=root->left;
            root->left=appendNode;
        }
    }

    std::string Tokenizer::traverse(std::shared_ptr<Node> root) {
        std::string output;
        //TODO: fix self-appending output
        if (root->left || root->right) {
            //the tree is left-biased if we are reading the vals we assume left is
            //filled before the right side
            output+=traverse(root->left);
        if (root->right) {
            output+=traverse(root->right);
        }
    }
    return output+=root->value;
    }









