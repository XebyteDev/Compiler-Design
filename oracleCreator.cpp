//
// Created by Jonah Guymon on 9/17/26.
//
#include "oracleCreator.hpp"

#include <iostream>
#include <sstream>
#include <ranges>
#include "tokenizer.hpp"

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
                    if (w=="epsilon") {
                        continue;
                    }
                    auto [iter, inserted]= oracleTable[A].emplace(w,static_cast<int>(i));
                    if (!inserted && iter->second!=static_cast<int>(i)) {
                        throw std::runtime_error("Not LL(1): "+ A +" on '"+w+"'");
                    }
                }
            }
            ++index;
    }





    return oracleTable;
}

 OracleCreator::parseSet OracleCreator::generateFirst() {
     std::unordered_map<std::string, std::unordered_set<std::string>> first = nonTerminals;
    for (const auto& t: terminals) {
        first[t]={t};
    }
    first["epsilon"]={"epsilon"};


    bool setChanged=true;
    while (setChanged) {
        setChanged=false;
        std::unordered_set<std::string> rhs;
        for (const auto& [A,reductions]: productions ) {
            for (const auto& reduced : reductions) {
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

std::unordered_map<std::string, std::unordered_set<std::string>> OracleCreator::generateFollow(parseSet &first) {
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
                        if (firstBeta.contains("epsilon")) {
                            trailer.insert(firstBeta.begin(),firstBeta.end());
                            trailer.erase("epsilon");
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

OracleCreator::productionsSet OracleCreator::generateFirstPlus(parseSet &first, parseSet &follow) {
    productionsSet firstPlus;

    for (const auto& [A,beta]: productions) {
        auto& sets=firstPlus[A];
        sets.clear();
        for (const auto& reductions:beta) {
            auto fp= firstOf(split(reductions),first);
            if (fp.contains("epsilon")) {
                const auto& fa= follow.at(A);
                fp.insert(fa.begin(),fa.end());
            }
            sets.push_back(fp);
        }
    }
    return firstPlus;
}


std::vector<std::string> OracleCreator::split(const std::string &s) {
    std::istringstream in(s);
    std::vector<std::string> out;
    std::string w;

    while (in >> w) {
        out.push_back(w);
    }
    return out;
}



std::unordered_set<std::string> OracleCreator::firstOf(std::vector<std::string> beta, parseSet& first) {
    auto k=beta.size();

    auto rhs=first.at(beta.at(0));
    rhs.erase("epsilon");

    size_t i=0;
    while (i<k-1 && first.at(beta.at(i)).contains("epsilon")) {
        for (const auto& s: first.at(beta.at(i+1))) {
            if (s!= "epsilon") {
                rhs.insert(s);
            }
        }
        ++i;
    }
    if (i==k-1 && first.at(beta.at(k-1)).contains("epsilon")) {
        rhs.insert("epsilon");
    }
    return rhs;
}


bool OracleCreator::parse(std::vector<Tokenizer::Token> tokens,const oracle& table) {
    size_t i =0;
    auto word= tokens.at(i);
    auto sym=symbolOf(word);
    std::stack<std::string> stack;
    stack.emplace("eof");
    stack.emplace("Goal");

    auto focus = stack.top();

    while (true) {
        if (focus=="eof" && word.value=="eof") {
            return true;
        }

        if (focus=="eof"|| terminals.contains(focus)) {
            if (focus != sym) {
                return false;
            }
            stack.pop();
            word=tokens.at(++i);
            sym=symbolOf(word);

        }else {
            auto row = table.find(focus);
            if (row==table.end()) {
                return false;
            }



            auto cell = row->second.find(sym);
            if (cell==row->second.end()) {
                return false;
            }
            const auto& alternatives= productions.at(focus);
            auto beta =split(alternatives.at(cell->second));
            stack.pop();
            for (size_t i=beta.size(); i-- >0; ) {
                if (beta.at(i) != "epsilon") {
                    stack.push(beta.at(i));
                }
            }
        }
        focus=stack.top();
    }

}

std::string OracleCreator::symbolOf(const Tokenizer::Token& t) {
    const auto& v = t.value;
    if (v == "eof" || terminals.contains(v)) return v;   // eof, operators, parens
    if (std::isdigit(static_cast<unsigned char>(v[0]))) return "num";
    if (v.contains('.')||v.contains('^')||v.at(0)=='_') return " ";
    return "name";
}