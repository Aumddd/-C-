#include <iostream>
#include <fstream>
#include <sstream>
#include "Lexer.h"
#include "Parser.h"

// 定义全局字符串数组
std::string tokenTypeStrings[] = {
    "IDENFR", "INTCON", "STRCON", "MAINTK", "CONSTTK", "INTTK", "BREAKTK", "CONTINUETK",
    "IFTK", "ELSETK", "NOT", "AND", "OR", "WHILETK", "GETINTTK", "PRINTFTK", "RETURNTK",
    "VOIDTK", "PLUS", "MINU", "MULT", "DIV", "MOD", "LSS", "LEQ", "GRE", "GEQ", "EQL", "NEQ",
    "ASSIGN", "SEMICN", "COMMA", "LPARENT", "RPARENT", "LBRACK", "RBRACK", "LBRACE", "RBRACE"
};

int main() {
    std::ifstream infile("testfile.txt");
    std::ofstream outfile("output.txt");

    if (!infile.is_open()) return 1;

    std::stringstream buffer;
    buffer << infile.rdbuf();

    Lexer lexer(buffer.str());
    lexer.analyze();

    Parser parser(lexer.getTokens(), outfile);
    parser.parseCompUnit();

    return 0;
}