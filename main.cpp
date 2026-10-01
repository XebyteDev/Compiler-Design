#include "oracleCreator.hpp"
#include "tokenizer.hpp"
#include <iostream>
#include <fstream>
#include <stack>


int main() {
    Tokenizer t;
    OracleCreator oc;
    std::ifstream input("../tests/valid_book.txt");
    std::string line;

    while (std::getline(input, line)) {
        auto tokens=t.tokenize(line);
        auto table{oc.generateOracleTable()};

        std::cout << std::boolalpha;
        std::cout<<"input: '"<<line<<"' isValidParse:"<<oc.parse(tokens,table)<<std::endl;
    }

    input.close();



    std::string line2;
    std::ifstream input2("../tests/ll1_invalid_book.txt");
    while (std::getline(input2, line2)) {
        if (!line2.empty() && line2.back() == '\r') {
            line2.pop_back();
        }


        auto tokens=t.tokenize(line2);
        auto table{oc.generateOracleTable()};
        std::cout<< std::boolalpha;
        std::cout<<"isValidParse:"<<oc.parse(tokens,table)<<", input=' "<<line2<<std::endl;
    }
    input2.close();

     return 0;
}
