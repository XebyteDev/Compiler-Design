//
// Created by Jonah Guymon on 9/17/26.
//
#pragma once
#include <map>
#include <stack>
#include <unordered_map>
#include <vector>
#include "tokenizer.hpp"
#include <unordered_set>

class OracleCreator {


    using oracle=std::unordered_map<std::string, std::unordered_map<std::string, int>>;
    using parseSet=std::unordered_map<std::string,std::unordered_set<std::string>>;
    using productionsSet=std::unordered_map<std::string, std::vector<std::unordered_set<std::string>>>;

    enum Table {
        FIRST,
        FOLLOW,
        FIRSTPLUS,
    };


    const std::map<std::string,std::vector<std::string>> productions
        {
        {"Goal",{"Expr"}},
        {"Expr",{"Term ExprPrime",}},
        {"ExprPrime",{"+ Term ExprPrime","- Term ExprPrime","epsilon"}},
        {"Term",{"Factor TermPrime",}},
        {"TermPrime",{"* Factor TermPrime","/ Factor TermPrime","epsilon"}},
        {"Factor",{"name","num","( Expr )"}},
        };
public:
    std::unordered_map<std::string, std::unordered_set<std::string>> nonTerminals = [this]() {
        std::unordered_map<std::string, std::unordered_set<std::string> > temp;
        for (const auto &p: productions) {
            temp.try_emplace(p.first);
        }
        return temp;
    }();
private:
    const std::unordered_set<std::string> terminals{"name","num","+","-","*","/","(",")","eof","epsilon"};





    std::unordered_map<std::string, std::unordered_set<std::string>> generateFirst();

    std::unordered_map<std::string, std::unordered_set<std::string>> generateFollow(
        std::unordered_map<std::string, std::unordered_set<std::string> > &first);

    std::unordered_map<std::string, std::vector<std::unordered_set<std::string>>> generateFirstPlus(
        std::unordered_map<std::string, std::unordered_set<std::string> > &first, std::unordered_map<std::string, std::
            unordered_set<std::string> > &follow);

    static std::vector<std::string> split(const std::string &s);

    static std::unordered_set<std::string> firstOf(std::vector<std::string> beta,
                         std::unordered_map<std::string, std::unordered_set<std::string>> &first);



public:
    OracleCreator(){

    }

    bool parse(std::vector<Tokenizer::Token> tokens, const oracle &table);

    std::string symbolOf(const Tokenizer::Token &t);

    oracle generateOracleTable();


};
