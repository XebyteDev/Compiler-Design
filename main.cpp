#include <iostream>
#include <numbers>
#include <regex>
#include <unordered_set>
#include "tokenizer.h"

//extra testcases for personal testing
const std::vector<std::string> testcases={
    "a|bc",
    "ab|c",
    "a*",
    "a*b*c*",
    "a|b",
    "a|b|c|d|e|f|g",
    "ab",
    "abcdefg",
    "(a)",
    "a(b|c)*",
    "ab*",
    "(b|c)*",
    "(a|b)*a(a|b)*",
    "c(a|b)*",
    "((()()((a)()(()()()))b))", //TODO this is the last thing needed to be fixed, I think 🙂
    "((a)()(b))",
    "a|((bc)*d)",
};

    int main() {
        std::string input="ab+c";
        std::cout<<Tokenizer::traverse(Tokenizer::postfix(input));


        // try {
        //     for (const auto& input: testcases) {
        //         auto root=postfix(input);
        //         std::cout << traverse(root) << std::endl;
        //         output.clear();
        //     }
        // }catch(std::exception& e) {
        //     std::cerr << e.what() << std::endl;
        // }
     return 0;
    }