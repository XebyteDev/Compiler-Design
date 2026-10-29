#include "oracleCreator.hpp"
#include "tokenizer.hpp"
#include <iostream>
#include <fstream>
#include <iterator>
#include <stack>
#include <__ranges/transform_view.h>


int main() {
    Tokenizer t;
    OracleCreator oc;
    std::ifstream input("../tests/inputs.txt");
    if (!input.is_open()) throw std::runtime_error("Could not open file");
    char ch;
    std::string line;
    while (input.good()) {
        while (input.get(ch) && ch !=';') {
            if (ch < 30) {ch=32;}

            line+=ch;
        }
        auto tokens= t.tokenize(line);
        for (auto token: tokens) {
            std::cout<<token.value<<",";
        }
    }

    // while (std::getline(input, line)) {
    //     auto tokens=t.tokenize(line);
    //     auto table{oc.generateOracleTable()};
    //
    //     std::cout<<std::boolalpha;
    //     std::cout<<"validParse:"<<oc.parse(tokens,table)<<", \tInput:  '"<<line<<"'\n Tokens:[";
    //
    //     auto formattedView= tokens | std::ranges::views::transform([](const Tokenizer::Token &t) {
    //         return t.value+",";
    //     });
    //     std::ranges::copy(formattedView, std::ostream_iterator<std::string>(std::cout,""));
    //     std::cout<<"]"<<std::endl;
    // }
    //     input.close();
    //
    //
    // std::string line2;
    // std::ifstream input2("../tests/ll1_invalid_book.txt");
    // while (std::getline(input2, line2)) {
    //     if (!line2.empty() && line2.back() == '\r') {
    //         line2.pop_back();
    //     }
    //
    //
    //     auto tokens=t.tokenize(line2);
    //     auto table{oc.generateOracleTable()};
    //     std::cout<< std::boolalpha;
    //     std::cout<<"validParse:"<<oc.parse(tokens,table)<<", \tInput:  '"<<line2<<"'\n Tokens:[";
    //
    //     auto formattedView= tokens | std::ranges::views::transform([](const Tokenizer::Token &t) {
    //         return t.value;
    //     });
    //     std::ranges::copy(formattedView, std::ostream_iterator<std::string>(std::cout,","));
    //     std::cout<<"]"<<std::endl;
    // }
    // input2.close();

     return 0;
}
