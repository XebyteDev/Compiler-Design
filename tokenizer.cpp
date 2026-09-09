//
// Created by Jonah Guymon on 9/1/26.
//
#include "tokenizer.h"
#include <algorithm>
#include <iostream>
#include <print>
#include <unordered_set>


static const std::unordered_set operators={'(',')','+','>','*'};




//Lexer rules
//1. If a char is added, bias the left side of the tree
//1 '(',')','*' are all unary operators, '>','+' are binary operators
//2. If 2 chars are not broken by a binary operator, there is an implicit concatenation
//3. If there is no value in a tree, return "^"
//4. '+' has a higher precedence than '>'
//5. '(' opens a sub-problem and ')' closes subproblems
//6. '*' is appended on the lst node inserted before it
//7. nodes with lower precedence go down and nodes with higher precedence go up the tree
const auto root=std::make_shared<Tokenizer::Node>(' ',Tokenizer::ROOT,-1);
auto parentIden=root;
std::shared_ptr<Tokenizer::Node> Tokenizer::postfix
    (std::string input, size_t& i, std::optional<std::shared_ptr<Node>> curr) {
    bool seqId=true;
    auto current=curr.value_or(root);

    if (curr.has_value()) {
        if (current->precedence==2) {
            seqId=false;
        }
    }

    for (; i<input.length(); i++) {
        //1. create a node every iteration
        char c=input[i]; bool isOp=operators.contains(c);
        auto node =std::make_shared<Node>(c,isOp?OP:IDEN);
        //2. check if the node is an identifier or an operator
        if (node->value=='*') {
            node->precedence=3;
            insert(parentIden,parentIden->children[RIGHT]?RIGHT:LEFT,node);
            continue;
        }


        if (node->type==IDEN) {
            //3.a check if there was an identifier before this one
            if (!seqId) {
                //3.a.i if there was an identifier before it create a concatenate node and append the identifier to the right side
                auto concat=std::make_shared<Node>('>',OP);
                concat->children[RIGHT]=node;
                parentIden=concat;
                node=concat;
            }else {
                //3.a.ii If its the first identifier in a sequence, it is inserted on the left of current
                parentIden=current;
                insert(current,LEFT,node);
                seqId=false;
            }

        }
        if (node->type==OP) {
            //3.b find the precedence level of the operator
            node->precedence=findPrecedence(node);
            //4.if precedence < 1 then reset the seqId
            if (node->precedence<1) {
                seqId=true;
            }
            //5. if an operators precedence is lower -> return so the parent can check its precedence
            // additionally you get the offset value of the for loop the program doesnt recompute the tree
             if (node->precedence <= current->precedence){
                i--;
                break;
            //6. if an operators precedence is higher -> add to the right side of the tree and recurse
            }else {
                auto rhs=postfix(input,++i,node);
                    insert(current,RIGHT,rhs,LEFT);

            }


        }




    }
    // return back up the tree when you have finished the insertion of nodes
    return current;
}



















void Tokenizer::insert(std::shared_ptr<Node> parent,Child parentInsert, std::shared_ptr<Node> child,std::optional<Child> childInsert) {
    const Child cs= childInsert.value_or(parentInsert);
    auto tempChild=child;
    while (tempChild->children[cs]!=nullptr) {
        tempChild=tempChild->children[cs];
    }
    tempChild->children[cs]=parent->children[parentInsert];
    parent->children[parentInsert]=child;
}








std::string Tokenizer::traverse(std::shared_ptr<Node> root) {
    std::string output="";
        if (!root) {
            return "";
        }
        output+=traverse(root->children[LEFT]);
        output+=traverse(root->children[RIGHT]);

        return output+=root->value;
    }

short Tokenizer::findPrecedence(const std::shared_ptr<Node>& node) {
    switch (node->value) {
        case '>':
            if (node->children[RIGHT]!=nullptr) {
                return 2;
            }
            return 1;
            break;
        case '+':
            return 0;
            break;
        default:
            return node->precedence;
            break;
    }
}







