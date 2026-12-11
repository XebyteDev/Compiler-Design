//
// Created by Jonah Guymon on 9/21/26.
//

#include "tokenizer.hpp"

#include <print>
#include <vector>




// returns the start of the substring and offset is also changed
ssize_t Tokenizer::computeOffset(const std::string &input, ssize_t* start) {
    //TODO: operators get removed implicitly and whitespaces can be added anywhere
    while ((*start)<input.length() && input.at(*start) == ' ') {
        (*start)++;
    }
    auto offset=(*start);
    //two-character comparisons (== != <= >=) are one token, not two
    if (offset + 1 < input.length() && input.at(offset + 1) == '='
        && std::string("=!<>").find(input.at(offset)) != std::string::npos) {
        return offset + 2;
    }
    if (delimiters.contains(input.at(offset))) {
        return offset + 1;
    }
    while (offset < input.length() && !delimiters.contains(input.at(offset))) {
        offset++;
    }

    return offset;
}


std::vector<Tokenizer::Token> Tokenizer::tokenize(const std::string& input) {
    //TODO: fix plz to work as a delimiter; thx should only activate if there is no else after it 
    if (input.empty()) {
        return {};
    }
    std::vector<Token> tokens;
    ssize_t start=0;
    ssize_t* computeStart=&start;
    do {

        try {
            auto offset=computeOffset(input,(computeStart));
            if (start!=0 && input.at(start-1)=='"') {
                while (offset<input.length() && input.at(offset)!='"') {
                    offset++;
                }
            }
                std::string substring=input.substr(start,offset-start);
                tokens.emplace_back(substring,delimiters.contains(substring.at(0))?OPERATOR:WORD);
                start = offset;
        }catch (std::out_of_range&) {
            tokens.emplace_back("eof",EoF);
        }
        if (tokens.back().type==EoF) break;
    }while(true);

    return tokens;
}
