//
// Created by Jonah Guymon on 9/21/26.
//
#pragma once
#include <string>
#include <vector>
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

        friend std::ostream& operator<<(std::ostream& os, const Token& t) {
                return os << t.value;
            }


    };
private:
    const std::unordered_set<char> delimiters={'+','-',' ',':','*','/',';','(',')','"',',','=','<','>','!','%'};

    ssize_t computeOffset(const std::string& input, ssize_t* offset);


    public:
    Tokenizer() = default;
    std::vector<Token> tokenize(const std::string& input);
};
