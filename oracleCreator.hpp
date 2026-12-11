//
// Created by Jonah Guymon on 9/17/26.
//
#pragma once
#include <algorithm>
#include <iostream>
#include <map>
#include <ranges>
#include <unordered_map>
#include <utility>
#include <vector>
#include <unordered_set>
#include "tokenizer.hpp"

class OracleCreator {
public:
    enum class productionType: int {
        Terminal,
        NonTerminal,
        Operator,
        Delimiter,
        Sentinel,
    };
private:
    using oracle=std::unordered_map<std::string, std::unordered_map<std::string, int>>;
    using parseSet=std::unordered_map<std::string,std::unordered_set<std::string>>;
    using productionsSet=std::unordered_map<std::string, std::vector<std::unordered_set<std::string>>>;


    const std::map<std::string,std::vector<std::string>> productions
        {
            {"Goal",{"Line"}},
            {"Line",{"name LinePrime","fun FunctionDecl","if BoolCondPlz","elif BoolCondPlz","else plz","plz"," thx"}},
            {"FunctionDecl", {"name FunctionMore"}},
            {"FunctionMore", {"( Params ) FunctionStuff"}},
            {"FunctionStuff", {": Type plz"}},
            {"Params",{"name DeclareParam","Epsilon"}},
            {"DeclareParam",{": Type ParamsPrime"}},
            {"ParamsPrime",{", name DeclareParam","Epsilon"}},
            {"LinePrime",{"DeclareVar ","AssignVar","FunctionCall"}},
            {"DeclareVar",{": Type AssignVar"}},
            {"AssignVar",{"= Expr"}},
            {"FunctionCall",{"( Args )"}},
            {"BoolCondPlz",{"( Expr ) plz"}},
            {"Args",{"Expr ArgsPrime","Epsilon"}},
            {"ArgsPrime",{", Expr ArgsPrime","Epsilon"}},
            {"Type",{"int32","string80","bool"}},
            {"Expr",{"MathExpr BoolOpPrime"}},
            {"BoolOpPrime",{"== MathExpr BoolOpPrime", "!= MathExpr BoolOpPrime","<= MathExpr BoolOpPrime", ">= MathExpr BoolOpPrime","> MathExpr BoolOpPrime","< MathExpr BoolOpPrime", "Epsilon"}},
            {"MathExpr",{"Term MathExprPrime","Epsilon"}},
            {"MathExprPrime",{"+ Term MathExprPrime","- Term MathExprPrime","Epsilon"}},
            {"Term",{"Factor TermPrime"}},
            {"TermPrime",{"* Factor TermPrime","/ Factor TermPrime","% Factor TermPrime","Epsilon"}},
            {"Factor",{"name FactorPrime","\" string \"","num","name","boolvalue","- Factor","+ Factor","( Expr )",}},
            {"FactorPrime",{"FunctionCall","Epsilon"}},
        };

    parseSet nonTerminals = [this]() {
        parseSet temp;
        for (const auto &p: productions| std::views::keys) {
            temp.try_emplace(p);
        }
        return temp;
    }();

    const std::unordered_set<std::string> terminals{
        "if","plz","thx",":","=",
        "string","boolvalue","name","num",
        "+","-","*","/","(",")",
        "eof","Epsilon",",","\"","int32",
        "string80","bool","%","==","!=",
        "<=",">=",">","<", "fun","else","elif"
    };

public:
    struct Node {
        const std::unordered_map<std::string, productionType> symbols = {
            {"+", productionType::Operator}, {"-", productionType::Operator},
            {"*", productionType::Operator}, {"/", productionType::Operator},
            {"%", productionType::Operator}, {":", productionType::Operator},
            {"=", productionType::Operator}, {"<", productionType::Operator},
            {">", productionType::Operator}, {"==", productionType::Operator},
            {"!=", productionType::Operator}, {">=", productionType::Operator},
            {"<=", productionType::Operator},
            {"(", productionType::Delimiter}, {")", productionType::Delimiter},
            {";", productionType::Delimiter}, {",", productionType::Delimiter},
            {",", productionType::Delimiter}, {"\"", productionType::Delimiter},
        };
        std::string data;//token's string
        std::string lexeme;
        productionType pt;//enum for the type of production it is (terminal,nonterminal,operator,delimiter)
        std::vector<std::string> beta; //parent reduces to '...'
        bool isUnary=false;//isUnary flag for unary operators
        std::vector<Node*> children;//token's children


        [[nodiscard]]
        productionType classify() const {
            if (data.empty()) throw std::runtime_error("empty symbol");

            if (std::isupper((unsigned char)data[0])) return productionType::NonTerminal;
            if (const auto it = symbols.find(data); it != symbols.end()) return it->second;
            if (std::all_of(data.begin(), data.end(), [](unsigned char c) {
                    return std::islower(c) || std::isdigit(c) || c == '_';
                }))
                return productionType::Terminal;
            throw std::runtime_error("unknown symbol: " + data);
        }

        [[nodiscard]]
        bool detectUnary() const {
            // operator at the front of a 2-symbol rule: Factor -> - Factor
            return pt == productionType::Operator && beta.size() == 2 && beta[0] == data && beta[0]!="=";
        }

        Node(std::string token, std::vector<std::string> reduction):
        data(std::move(token)),
        pt(classify()),
        beta(std::move(reduction)),
        isUnary(detectUnary())
        {
            children.reserve(3); // most operations have 2 operands one operator
        }

        Node(std::string token, productionType pt):data(std::move(token)), pt(pt){}



    };
private:





    static void freeTree(const Node* n);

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
    Node* parse(const std::vector<Tokenizer::Token>& tokens, const oracle &table) const ;


    static void reduceTree(Node *root);

    oracle generateOracleTable();


};
