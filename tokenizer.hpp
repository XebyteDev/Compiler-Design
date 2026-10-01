//
// Created by Jonah Guymon on 9/21/26.
//
#pragma once
#include <string>
#include <unordered_set>
#include <utility>


class Tokenizer {
public:
    enum TokenType {
        WORD,
        OPERATOR,
        EoF,

    };


    struct Token {
            std::string value;
            TokenType type;
            Token(std::string  v, TokenType t): value(std::move(v)), type(t) {}
    };
private:

//TODO: REMOVE NEWLINE CHAR
    const std::unordered_set<char> delimiters={'+','-',' ','.','^','*','/',';','(',')','\n'};

    size_t computeOffset(const std::string& input,size_t& offset);

    TokenType getType(const std::string& token);



    public:
        Tokenizer() = default;
    std::vector<Token> tokenize(const std::string& input);

};
