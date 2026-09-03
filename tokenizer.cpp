//
// Created by Jonah Guymon on 9/1/26.
//
#include "tokenizer.h"
#include <iostream>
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

std::shared_ptr<Tokenizer::Node> Tokenizer::postfix(std::string input, int offset) {
    bool isLastBinaryOp=true;
    Child insertSide=LEFT;
    std::shared_ptr<Node> root=std::make_shared<Node>(' ',ROOT);
    auto current=root;

    for (int i=offset; i<input.length(); i++) {
        auto node = std::make_shared<Node>(input[i],operators.contains(input[i])? OP:IDEN,999);
        if (node->type==IDEN) {
           if (!isLastBinaryOp) {
               // iterator node becomes the right leaf of implicit concatenation node then implicit concatenation becomes iterator node
               auto concat = std::make_shared<Node>('>',OP,2);
               concat->children[RIGHT]=node;
               node=concat;
           }
               //insert iterator node to the side of the operation it need to go to
            if (current->type!=ROOT) {
                insertSide=!current->children[LEFT] ? LEFT:RIGHT;
            }else {
                insertSide=LEFT;
            }
                insert(node,current, insertSide);
                isLastBinaryOp=false;


        }else if (node->type==OP){
            //explicit concatenate / explicit or
                //hierarchy of precedence goes as follows identifier/root nodes(999)->'*'(3) -> implicit '>'(2) -> explicit '>'(1) -> '+'(0)
                //grabs all nodes with lower or equal precedence and then puts it on its left
                //the rest of the expression will go on its right
            if (node->value=='+'||node->value=='>') {
                node->precedence = node->value=='+'? 0:1;
                isLastBinaryOp=true;
            }
            //recursive call on grouping start
                // returns the child of the recursive root node
                // attach returned node to the side of the expression still open
                // if the parent node is not an operator, a implicit concatenation must be added

            //return statement on grouping end
                //if a recursive call opens and then closes immediately it should append the null character to the tree

            //closure
                //kleene closure becomes the parent of the last node added to the tree
            if (node->value=='*') {
                insert(node,current,insertSide);
            }
        }

    }



    return root;
}

    void Tokenizer::insert(std::shared_ptr<Node> appendNode, std::shared_ptr<Node> root, Tokenizer::Child side){
        // if (root->precedence > appendNode->precedence) {
        //     side= side==LEFT ? RIGHT:LEFT;
        // }
        appendNode->children[side]=root->children[side];
        root->children[side]=appendNode;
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









