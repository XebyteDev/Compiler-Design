#include <iostream>
#include <numbers>
#include <regex>
#include <unordered_set>
#include "tokenizer.h"

//extra testcases for personal testing
const std::vector<std::string> easyTests={
     "",
     "a",
     "abc",
     "a+b",
     "a>b",
     "a*b*c*",
     "(a)",
    "ab+c",
    "a+bc",
    "(ab)*",
    "c(ab)",
    "c*(ab)*"
};

const std::vector<std::string> testcases={
    "a+bc", // abc>+ ; TRUE
    "ab+c", //ab>c+ ; TRUE
    "a*",//a* ; TRUE
    "a*b*c*",//a*b*c*>>; FALSE
    "a+b",//ab+ ; TRUE
    "a+b+c+d+e+f+g",//ab+c+d+e+f+g+ ; TRUE
    "ab",//ab> ; TRUE
    "abcdefg", //ab>c>d>e>f>g> ; FALSE
    "(a)", //a ; TRUE
    "a(b+c)*",//abc+*> ; FALSE
    "ab*",//ab*> ; TRUE
    "(b+c)*",//bc+* ; TRUE
    "(a+b)*a(a+b)*",// ; FALSE
    "c(a+b)*",//cab+*> ; FALSE
    "((()()((a)()(()()()))b))", //ab> ; FALSE
    "((a)()(b))",//ab> ; FALSE
    "a+((bc)*d)",//abc>*d>+ ; FALSE
};
    int main() {

        std::string s="abc*";
        size_t pos=0;
        auto root=Tokenizer::postfix(s,pos);
        std::cout<<Tokenizer::traverse(root)<<std::endl;


        // try {
        //     for (const auto& input: easyTests) {
        //         auto root=Tokenizer::postfix(input,pos);
        //         std::cout << Tokenizer::traverse(root) << std::endl;
        //         pos=0;
        //     }
        // }catch(std::exception& e) {
        //     std::cout<< "that didnt happen..."<<std::endl;
        //
        // }

     return 0;
    }