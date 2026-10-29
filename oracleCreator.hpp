//
// Created by Jonah Guymon on 9/17/26.
//
#pragma once
#include <iostream>
#include <map>
#include <ranges>
#include <unordered_map>
#include <vector>
#include <unordered_set>
#include "tokenizer.hpp"

class OracleCreator {


    using oracle=std::unordered_map<std::string, std::unordered_map<std::string, int>>;
    using parseSet=std::unordered_map<std::string,std::unordered_set<std::string>>;
    using productionsSet=std::unordered_map<std::string, std::vector<std::unordered_set<std::string>>>;


    const std::map<std::string,std::vector<std::string>> productions
        {
            {"Goal",{"Line"}},
            {"Line",{"Name", "LinePrime"}},
            {"Line",{"if","(","Expr",")","plz"}},
            {"Line",{"thx"}},
            {"LinePrime",{"DeclareVar"}},
            {"LinePrime",{"AssignVar"}},
            {"LinePrime",{"FunctionCall"}},
            {"DeclareVar",{":","Type","AssignVar"}},
            {"AssignVar",{"=","Expr"}},
            {"FunctionCall",{"(","Expr",")"}},
            {"Args",{"ArgsPrime"}},
            {"Args",{"Epsilon"}},
            {"ArgsPrime",{"Epsilon"}},
            {"Type",{"int32"}},
            {"Type",{"string80"}},
            {"Type",{"bool"}},
            {"Expr",{"Term", "ExprPrime"}},
            {"Expr",{"Epsilon"}},
            {"ExprPrime",{"Term", "ExprPrime"}},
            {"ExprPrime",{"+","Term","ExprPrime"}},
            {"ExprPrime",{"-","Term","ExprPrime"}},
            {"ExprPrime",{"Epsilon"}},
            {"Term",{"Factor","TermPrime"}},
            {"TermPrime",{"*","Factor","TermPrime"}},
            {"TermPrime",{"/","Factor","TermPrime"}},
            {"TermPrime",{"%","Factor","TermPrime"}},
            {"ExprPrime",{"Epsilon"}},
            {"Factor",{"-","Factor"}},
            {"Factor",{"+","Factor"}},
            {"Factor",{"(","Expr",")"}},
            {"Factor",{"\"","string","\""}},
            {"Factor",{"num"}},
            {"Factor",{"boolvalue"}},
            {"Factor",{"name","FactorPrime"}},
            {"FactorPrime",{"FunctionCall"}},
            {"FactorPrime",{"Epsilon"}},
        };

    parseSet nonTerminals = [this]() {
        parseSet temp;
        for (const auto &p: productions| std::views::keys) {
            temp.try_emplace(p);
        }
        return temp;
    }();

    const std::unordered_set<std::string> terminals{"name","num","+","-","*","/","(",")","eof","epsilon"};

    [[nodiscard]]
    parseSet generateFirst() const;

    [[nodiscard]]
    parseSet generateFollow(const parseSet &first) const ;

    [[nodiscard]]
    productionsSet generateFirstPlus(const parseSet &first, const parseSet &follow) const ;

    static std::vector<std::string> split(const std::string &s);

    static std::unordered_set<std::string> firstOf(const std::vector<std::string>& beta,const parseSet &first);

    [[nodiscard]]
    std::string symbolOf(const Tokenizer::Token &t) const ;

public:
    OracleCreator()= default;

    [[nodiscard]]
    bool parse(const std::vector<Tokenizer::Token>& tokens, const oracle &table) const ;


    oracle generateOracleTable();


};
