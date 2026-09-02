#include <iostream>
#include <fstream>
#include <sstream>
#include "Lexer.h"
#include "Parser.h"
#include "MipsGenerator.h" // 包含新头文件

std::string tokenTypeStrings[] = {
    "IDENFR", "INTCON", "STRCON", "MAINTK", "CONSTTK", "INTTK", "BREAKTK", "CONTINUETK",
    "IFTK", "ELSETK", "NOT", "AND", "OR", "WHILETK", "GETINTTK", "PRINTFTK", "RETURNTK",
    "VOIDTK", "PLUS", "MINU", "MULT", "DIV", "MOD", "LSS", "LEQ", "GRE", "GEQ", "EQL", "NEQ",
    "ASSIGN", "SEMICN", "COMMA", "LPARENT", "RPARENT", "LBRACK", "RBRACK", "LBRACE", "RBRACE"
};

int main() {
    std::ifstream infile("testfile.txt");
    std::ofstream outfile("output.txt"); // 原有的语法分析输出
    std::ofstream mipsfile("mips.txt");  // 新增的 MIPS 输出

    if (!infile.is_open()) return 1;

    std::stringstream buffer;
    buffer << infile.rdbuf();

    // 1. 词法分析
    Lexer lexer(buffer.str());
    lexer.analyze();

    // 2. 语法分析 + 语义分析（生成四元式和符号表）
    Parser parser(lexer.getTokens(), outfile);
    parser.parseCompUnit();

    // 3. 代码生成（从四元式到 MIPS）
    auto quats = parser.getQuats();
    auto symTable = parser.getSymTable();
    MipsGenerator::generate(quats, symTable, mipsfile);

    return 0;
}