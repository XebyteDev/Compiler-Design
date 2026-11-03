//
// Created by Jonah Guymon on 9/17/26.
//
#include "oracleCreator.hpp"
#include "condenseTree.hpp"
#include <stack>


OracleCreator::oracle OracleCreator::generateOracleTable() {
    auto first=generateFirst();
    auto follow= generateFollow(first);
    auto firstPlus=generateFirstPlus(first,follow);

    std::unordered_map<std::string,std::unordered_map<std::string,int>> oracleTable;


    for (const auto& A: nonTerminals | std::views::keys ) {
        int index=0;
            auto firstPlusSet=firstPlus.at(A);
            for (size_t i=0; i< firstPlusSet.size(); ++i) {
                for (const auto& w: firstPlusSet.at(i) ) {
                    if (w=="Epsilon") {
                        continue;
                    }
                    oracleTable[A].emplace(w,static_cast<int>(i));
                }
            }
            ++index;
    }





    return oracleTable;
}

 OracleCreator::parseSet OracleCreator::generateFirst() const {
    std::cout<<"Generating first table"<<std::endl;
     std::unordered_map<std::string, std::unordered_set<std::string>> first = nonTerminals;
    for (const auto& t: terminals) {
        first[t]={t};
    }
    first["Epsilon"]={"Epsilon"};


    bool setChanged=true;
    while (setChanged) {
        setChanged=false;
        std::unordered_set<std::string> rhs;
        for (const auto& [A,reductions]: productions ) {
            for (const auto& reduced : reductions) {
                //splits productions into individual Terminal/Nonterminal reductions
                auto beta=split(reduced);

                auto rhs= firstOf(beta,first);

                auto sizeBefore=rhs.size();
                first.at(A).merge(rhs);

                if (sizeBefore!=rhs.size()) {
                    setChanged=true;
                }
            }
        }


    }
    return first;
}

std::unordered_map<std::string, std::unordered_set<std::string>> OracleCreator::generateFollow(const parseSet &first) const {
    std::cout<<"Generating follow table"<<std::endl;
    auto follow= nonTerminals;
    follow["Goal"]={"eof"};

    bool setChanged=true;
    while (setChanged) {
        setChanged=false;
        for (const auto& [A,p]: productions) {
            for (const auto& reductions:p) {
                auto beta=split(reductions);
                auto k=beta.size();
                auto trailer=follow[A];

                for (size_t i=k; i-- > 0; ) {
                    if (nonTerminals.contains(beta.at(i))) {
                        auto& target = follow.at(beta.at(i));
                        size_t sizeBefore = target.size();
                        target.insert(trailer.begin(), trailer.end());
                        if (target.size()!=sizeBefore) {setChanged=true;}


                        auto firstBeta=first.at(beta.at(i));
                        if (firstBeta.contains("Epsilon")) {
                            trailer.insert(firstBeta.begin(),firstBeta.end());
                            trailer.erase("Epsilon");
                        }else {
                            trailer=firstBeta;
                        }
                    }else {
                        trailer=first.at(beta.at(i));
                    }
                }
            }
        }
    }
    return follow;
}

OracleCreator::productionsSet OracleCreator::generateFirstPlus(const parseSet &first, const parseSet &follow) const {
    std::cout<<"Generating firstplus table"<<std::endl;
    productionsSet firstPlus;

    for (const auto& [A,beta]: productions) {
        auto& sets=firstPlus[A];
        sets.clear();
        for (const auto& reductions:beta) {
            auto fp= firstOf(split(reductions),first);
            if (fp.contains("Epsilon")) {
                const auto& fa= follow.at(A);
                fp.insert(fa.begin(),fa.end());
            }
            sets.push_back(fp);
        }
    }
    return firstPlus;
}


std::vector<std::string> OracleCreator::split(const std::string &s) {
    const std::unordered_set delimiters={'+','-',':','*','/',';','(',')','"',',',' '};
    std::vector<std::string> out;
    std::string w;

    for (const auto ch: s) {

        if (delimiters.contains(ch)) {
            if (!w.empty()) {
                out.push_back(w);
            }
            if (ch!=' ') {
                w=ch;
                out.push_back(w);
            }
            w.clear();
        }else {
            w+=ch;
        }
    }
    if (!w.empty()) {
        out.push_back(w);
    }


    return out;
}



std::unordered_set<std::string> OracleCreator::firstOf(const std::vector<std::string>& beta, const parseSet& first) {
    auto k=beta.size();


    auto rhs=first.at(beta.at(0));
    rhs.erase("Epsilon");

    size_t i=0;
    while (i<k-1 && first.at(beta.at(i)).contains("Epsilon")) {
        for (const auto& s: first.at(beta.at(i+1))) {
            if (s!= "Epsilon") {
                rhs.insert(s);
            }
        }
        ++i;
    }
    if (i==k-1 && first.at(beta.at(k-1)).contains("Epsilon")) {
        rhs.insert("Epsilon");
    }
    return rhs;
}



OracleCreator::Node* OracleCreator::parse(const std::vector<Tokenizer::Token>& tokens,
                                          const oracle& table) const {
    auto* root = new Node("Goal", {});
    std::stack<Node*> stack;
    stack.push(root);

    size_t i = 0;
    auto word = tokens.at(i);
    auto sym = symbolOf(word);

    while (!stack.empty()) {
        Node* focus = stack.top();

        if (terminals.contains(focus->data)) {
            if (focus->data != sym) { freeTree(root); return nullptr; }
            focus->lexeme = word.value;
            stack.pop();
            word = tokens.at(++i);
            sym = symbolOf(word);
            continue;
        }

        auto row = table.find(focus->data);
        if (row == table.end()) { freeTree(root); return nullptr; }
        auto cell = row->second.find(sym);
        if (cell == row->second.end()) { freeTree(root); return nullptr; }

        auto beta = split(productions.at(focus->data).at(cell->second));
        stack.pop();
        for (const auto& s : beta)
            if (s != "Epsilon") focus->children.push_back(new Node(s, beta));
        for (auto it = focus->children.rbegin(); it != focus->children.rend(); ++it)
            stack.push(*it);
    }
    if (sym != "eof") { freeTree(root); return nullptr; }  // leftover input

    CondenseTree::reduceTree(root);
    return root;
}


std::string OracleCreator::symbolOf(const Tokenizer::Token& t) const {
    const auto& v = t.value;
    if (v == "eof" || terminals.contains(v)) return v;   // eof, operators, parens
    if (std::isdigit(static_cast<unsigned char>(v[0]))) return "num";
    if (v.contains(' '))return "string";
    if (v.contains('.')||v.contains('^')||v.at(0)=='_') return " ";
    return "name";
}


void OracleCreator::freeTree(const Node *n) {
    if (!n) return;
    for (Node* child : n->children){
        std::cout<<child->data<<"\t";
}
    std::cout<<std::endl;
    for (Node* child : n->children)
        freeTree(child);
    delete n;

}