#include "oracleCreator.hpp"
#include "tokenizer.hpp"
#include <iostream>
#include <fstream>
#include "printer.hpp"
#include "deadCodeElim.hpp"
#include "scopeTracker.hpp"
int main() {
    Tokenizer t;
    OracleCreator oc;
    DeadCodeElim dc;
    ScopeTracker st; //the constructor already enters the global scope
    std::ifstream input("../tests/inputs_optimize.txt");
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
        //a whitespace-only line (e.g. the end of the file) tokenizes to just eof
        if (tokens.size() > 1) {
            //this tree went through its first reduction steps and is functionally ready to be used as a IR
            auto root = oc.parse(tokens,oracle);
            if (root==nullptr) {
                std::cerr<<"syntax error, skipping:"<<line<<std::endl;
                //its thx is still coming, so a skipped line that opens a block must still open a scope
                if (line.ends_with("plz")) {
                    auto* open = new Node("plz", OracleCreator::productionType::Terminal);
                    open->lexeme = "plz";
                    lines.push_back(open);
                }
                continue;
            }
            root=root->children.at(0);
            //the print function was made by prompting claude because I hate interfaces
            printTree(root);

            lines.push_back(root);

        }
    }while (input.good());

    //Line[if, ...], Line[elif, ...], Line[else, plz] -> "if" / "elif" / "else"; "" for anything else
    auto keyword = [](const Node* n) -> std::string {
        if (n->data != "Line" || n->children.empty()) return "";
        const auto& head = n->children[0]->data;
        return head == "if" || head == "elif" || head == "else" ? head : "";
    };
    //one entry per open plz: true if it belongs to an if/elif/else
    std::vector<bool> blockIsBranch;

    for (int i =0; i<lines.size(); i++) {
        const auto& line = lines.at(i);

        auto kw = keyword(line);
        if (!kw.empty()) {
            bool isBranch = true;
            if (kw == "if") dc.beginIf(line, i, st);
            else if (kw == "elif") isBranch = dc.beginElif(line, i, st);
            else isBranch = dc.beginElse(i);
            //either way the line ends in plz, so it opens a block
            st.newScope(true);
            blockIsBranch.push_back(isBranch);
            continue;
        }

        if (line->data=="Line") {
            dc.lockDAG(line,i, st);
        }
        if (line->data == "plz") {
            st.newScope(true);
            blockIsBranch.push_back(false);
            dc.updateSSA(line, i, st);
            continue;
        }
        if (line->data == "thx") {
            bool closesBranch = !blockIsBranch.empty() && blockIsBranch.back();
            if (!blockIsBranch.empty()) blockIsBranch.pop_back();
            st.newScope(false);
            if (closesBranch) {
                //the chain goes on if the next line is an elif or else
                bool continues = i + 1 < lines.size()
                    && (keyword(lines[i + 1]) == "elif" || keyword(lines[i + 1]) == "else");
                dc.endBranch(i, st, continues);
            } else {
                dc.updateSSA(line,i, st);
            }
            continue;
        }


            //declareVar
            if (line->children[0]->lexeme == ":") {
                dc.updateIdenTable(line, st);
            }
        //assignVar
        if (line->lexeme == "=") {
            dc.updateSSA(line,i, st);
        }


        printTree(line);
        std::cout.flush();
    }

    std::vector<std::string> marked;
    for (auto node: dc.graph ) {
        if (node.second.immutable) {
            continue;
        }
        marked.push_back(node.first);
    }
    for (auto identifier : marked) {
        dc.graph.erase(identifier);
    }


    //drop names the sweep erased, then print what's left in program order
    std::erase_if(dc.order, [&](const std::string& name) { return !dc.graph.contains(name); });
    for (const auto& name : dc.order) {
        std::cout<<name<<std::endl;
    }

    //next to tests/, like the input path above (relative to where the program runs)
    dc.writeAsm("../output.asm");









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
