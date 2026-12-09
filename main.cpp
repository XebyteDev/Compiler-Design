#include "oracleCreator.hpp"
#include "tokenizer.hpp"
#include <iostream>
#include <fstream>
#include "printer.hpp"
#include "deadCodeElim.hpp"
int main() {
    Tokenizer t;
    OracleCreator oc;
    DeadCodeElim dc;
    std::ifstream input("../tests/example.txt");
    std::vector<Node*> lines;
    auto oracle= oc.generateOracleTable();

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
                    //check the last 3 letters and compare it to plz or thx

                    if (line.length()>=3) {
                        auto scopeCheck= line.substr(line.length()-3, 3);
                        if (scopeCheck=="plz" || scopeCheck=="thx") {
                            break;
                        }
                    }


                }
            }
            while (isComment && input.get(ch)) {
                if (ch=='\n') {
                    isComment=false;
                    line="";
                }
            }
            auto tokens = t.tokenize(line);
        std::cout<<line<<std::endl;
        if (!tokens.empty()) {
            //this tree went through its first reduction steps and is functionally ready to be used as a IR
            auto root = oc.parse(tokens,oracle);
            root=root->children.at(0);
            //the print function was made by prompting claude because I hate interfaces
            printTree(root);

            lines.push_back(root);

        }
    }while (input.good());

    for (int i =0; i<lines.size(); i++) {
        const auto& line = lines.at(i);


        if (line->children.empty()) {
            continue;
        }
            //declareVar
            if (line->children[0]->lexeme == ":") {
                dc.updateIdenTable(line);
            }
        //assignVar
        if (line->lexeme == "=") {
            dc.updateSSA(line,i);
        }

        printTree(line);
        std::cout.flush();

    }






     return 0;
}


/*Assignment 4 Discussion
 * we need to start turning our parse tree into a series of assembly instructions
 *
 * when we jump to a new label via a function call we should save the rbp so we can come back to this point
 * in the program later
 *          push rbp
 *          mov  rbo,rsp
 *          sub  rsp,10
 *          mov  DWORD PTR [rbp-0xc], 0x2 # offsets the rpb by 12 bytes and then adds the value places the value 0x2
 *          mov  DWORD PTR [rbp-0x8], 0x3
 *          {....}
 *          call 0x555555555129 <mul>
 *              What is going on in this instruction
 *                  rbp: 0x..ffe210         rsp: 0x..ffe200
 *                  we go 4 words behind the stack points and we can find our inputs
 *                  when we step into <mul>
 *                      rbp stays the same, rsp now at 0x..fe1f8 effectively adding 8 bytes to the stack
 *                          call stores the instruction on the stack it was last on so that it can jump back
 *                           when done with the function
 *
 *                  everytime we push/pop the rsp gets offset by 8 bytes(64 bit address)
 *                  return pops off of rsp to main()'s rip (mains current instruction pointer    )
 *
 *
 */
