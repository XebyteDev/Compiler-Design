#include "oracleCreator.hpp"
#include "tokenizer.hpp"
#include <iostream>
#include <fstream>


int main() {
    Tokenizer t;
    OracleCreator oc;
    std::ifstream input("../tests/inputs.txt");
    auto oracle=oc.generateOracleTable();
    if (!input.is_open()) throw std::runtime_error("Could not open file");
        char ch;
        std::string line;
        bool isComment=false;
       do{
            line="";
            while (input.get(ch) && ch !=';'){
                if (ch=='#'){isComment=true;}
                if (ch <= 31) {
                    ch=32;
                }
                if (!isComment){
                    line+=ch;
                }
            }
            while (isComment && input.get(ch)) {
                if (ch=='\n') {
                    isComment=false;
                    line="";
                }
            }
            auto tokens = t.tokenize(line);
       }while (input.good());





     return 0;
}
