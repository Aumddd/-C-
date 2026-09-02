#ifndef PARSER_H
#define PARSER_H

#include "Common.h"
#include <fstream>
#include <vector>
#include <map>

// 简单的符号项，记录偏移量
struct Symbol {
    std::string name;
    int offset;
};

class Parser {
private:
    std::vector<Token> tokens;
    int pos = 0;
    std::ofstream& outfile;

    // --- 新增语义分析成员 ---
    std::vector<Quat> quats;
    std::map<std::string, Symbol> symTable;
    int currentOffset = 0;
    int tempCount = 0;

    // 辅助函数
    Token peek(int offset = 0);
    void consume();
    void outputComp(std::string name);

    // 生成临时变量名
    std::string newTemp();
    // 注册变量到符号表并分配栈偏移
    void addSymbol(std::string name);

public:
    Parser(std::vector<Token>& t, std::ofstream& out);

    void parseCompUnit();
    void parseDecl();
    void parseConstDecl();
    void parseConstDef();
    void parseConstInitVal(std::string name); // 传入变量名用于赋值
    void parseVarDecl();
    void parseVarDef();
    void parseInitVal(std::string name);

    void parseMainFuncDef();
    void parseBlock();
    void parseBlockItem();
    void parseStmt();

    // --- 表达式函数现在返回结果所在的变量名 ---
    std::string parseExp();
    std::string parseAddExp();
    std::string parseMulExp();
    std::string parseUnaryExp();
    std::string parsePrimaryExp();
    std::string parseLVal();
    std::string parseNumber();

    // 其他辅助解析
    void parseCond();
    void parseLOrExp();
    void parseLAndExp();
    void parseEqExp();
    void parseRelExp();
    std::string parseUnaryOp();

    // 获取生成的中间代码供 Generator 使用
    std::vector<Quat> getQuats() { return quats; }
    std::map<std::string, Symbol> getSymTable() { return symTable; }
};

#endif