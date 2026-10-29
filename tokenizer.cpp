//
// Created by Jonah Guymon on 9/21/26.
//

#include "tokenizer.hpp"

#include <print>
#include <vector>




// returns the start of the substring and offset is also changed
size_t Tokenizer::computeOffset(const std::string &input, size_t* start) {
    //TODO: operators get removed implicitly and whitespaces can be added anywhere
    while ((*start)<input.length()&&input.at(*start) == ' ') {
        (*start)++;
    }
    auto offset=(* start);
    if (delimiters.contains(input.at(offset))) {
        return offset + 1;
    }
    while (offset < input.length()&&!delimiters.contains(input.at(offset))) {
        offset++;
    }

    return offset;
}


std::vector<Tokenizer::Token> Tokenizer::tokenize(const std::string& input) {
    //TODO: REMOVE COMMENTS DURING TOKENIZING AND MAKE WORDS WITHIN PAREN ALL ONE STRING
    //maybe optimize allocations on string copies later??
    std::vector<Token> tokens;
    size_t start=0;
    size_t* computeStart=&start;
    do {
        try {
            auto offset=computeOffset(input,(computeStart));
            std::string substring=input.substr(start,offset-start);
            //auto type=getType(substring);
            tokens.emplace_back(substring,delimiters.contains(substring.at(0))?OPERATOR:WORD);
            start = offset;
        }catch (std::out_of_range& e) {
            tokens.emplace_back("eof",EoF);
        }
        if (tokens.back().type==EoF) break;
    }while(true);

    return tokens;
}






