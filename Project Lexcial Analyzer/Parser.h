#ifndef PARSER_H
#define PARSER_H

#include "Common.h"
#include <fstream>
#include <vector>

class Parser {
private:
    std::vector<Token> tokens;
    int pos = 0;
    std::ofstream& outfile;

    // 辅助函数声明
    Token peek(int offset = 0);
    void consume();
    void outputComp(std::string name);

public:
    Parser(std::vector<Token>& t, std::ofstream& out);

    // 声明所有在 .cpp 中定义的函数
    void parseCompUnit();
    void parseDecl();
    void parseConstDecl();
    void parseConstDef();
    void parseConstInitVal();
    void parseVarDecl();
    void parseVarDef();
    void parseInitVal();
    void parseFuncDef();
    void parseMainFuncDef();
    void parseFuncType();
    void parseFuncFParams();
    void parseFuncFParam();
    void parseBlock();
    void parseBlockItem();
    void parseStmt();
    void parseExp();
    void parseCond();
    void parseLVal();
    void parsePrimaryExp();
    void parseNumber();
    void parseUnaryExp();
    void parseUnaryOp();
    void parseFuncRParams();
    void parseMulExp();
    void parseAddExp();
    void parseRelExp();
    void parseEqExp();
    void parseLAndExp();
    void parseLOrExp();
    void parseConstExp();
};

#endif