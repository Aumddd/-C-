#include "Parser.h"
#include <iostream>

// --- 构造与辅助函数 ---
Parser::Parser(std::vector<Token>& t, std::ofstream& out) : tokens(t), outfile(out) {}

Token Parser::peek(int offset) {
    if (pos + offset >= (int)tokens.size()) return { VOIDTK, "", -1 };
    return tokens[pos + offset];
}

void Parser::consume() {
    outfile << tokenTypeStrings[tokens[pos].type] << " " << tokens[pos].value << std::endl;
    pos++;
}

void Parser::outputComp(std::string name) {
    // 过滤掉文法要求不输出的中间非终结符
    if (name != "<BlockItem>" && name != "<Decl>" && name != "<BType>") {
        outfile << name << std::endl;
    }
}

// --- 语义动作辅助函数 ---
std::string Parser::newTemp() {
    std::string t = "temp_" + std::to_string(tempCount++);
    addSymbol(t); // 临时变量也在栈中分配空间
    return t;
}

void Parser::addSymbol(std::string name) {
    if (symTable.find(name) == symTable.end()) {
        // 每个 int 占用 4 字节，currentOffset 记录相对于帧指针的偏移
        symTable[name] = { name, currentOffset };
        currentOffset -= 4;
    }
}

// --- 语法/语义分析核心逻辑 ---

void Parser::parseCompUnit() {
    while (pos < (int)tokens.size()) {
        if (peek(0).type == CONSTTK) parseDecl();
        else if (peek(0).type == INTTK && peek(1).type == MAINTK) parseMainFuncDef();
        else if (peek(0).type == INTTK && peek(1).type == IDENFR && peek(2).type != LPARENT) parseDecl();
        else break;
    }
    outputComp("<CompUnit>");
}

void Parser::parseDecl() {
    if (peek(0).type == CONSTTK) parseConstDecl();
    else parseVarDecl();
}

void Parser::parseConstDecl() {
    consume(); // const
    consume(); // int (BType)
    parseConstDef();
    while (peek(0).type == COMMA) {
        consume();
        parseConstDef();
    }
    consume(); // ;
    outputComp("<ConstDecl>");
}

void Parser::parseConstDef() {
    std::string name = tokens[pos].value;
    consume(); // ident
    addSymbol(name);
    consume(); // =
    std::string val = parseExp();
    quats.push_back({ OP_ASSIGN, name, val, "" });
    outputComp("<ConstDef>");
}

void Parser::parseVarDecl() {
    consume(); // int
    parseVarDef();
    while (peek(0).type == COMMA) {
        consume();
        parseVarDef();
    }
    consume(); // ;
    outputComp("<VarDecl>");
}

void Parser::parseVarDef() {
    std::string name = tokens[pos].value;
    consume(); // ident
    addSymbol(name);
    if (peek(0).type == ASSIGN) {
        consume();
        std::string src = parseExp();
        quats.push_back({ OP_ASSIGN, name, src, "" });
    }
    outputComp("<VarDef>");
}

void Parser::parseMainFuncDef() {
    consume(); // int
    consume(); // main
    consume(); // (
    consume(); // )
    parseBlock();
    outputComp("<MainFuncDef>");
}

void Parser::parseBlock() {
    consume(); // {
    while (peek(0).type != RBRACE) {
        parseBlockItem();
    }
    consume(); // }
    outputComp("<Block>");
}

void Parser::parseBlockItem() {
    if (peek(0).type == CONSTTK || peek(0).type == INTTK) parseDecl();
    else parseStmt();
}

void Parser::parseStmt() {
    if (peek(0).type == PRINTFTK) {
        consume(); consume(); // printf, (
        std::string format = tokens[pos].value;
        consume(); // STRCON

        if (peek(0).type == COMMA) {
            consume();
            std::string var = parseExp();
            // 找到 %d 的位置，拆分字符串
            size_t pos_d = format.find("%d");
            if (pos_d != std::string::npos) {
                std::string pre = format.substr(0, pos_d);
                if (pre != "\"") quats.push_back({ OP_PRINT_STR, "", pre + "\"", "" });
                quats.push_back({ OP_PRINT_INT, "", var, "" });
                std::string post = format.substr(pos_d + 2);
                if (post != "\"") quats.push_back({ OP_PRINT_STR, "", "\"" + post, "" });
            }
        }
        else {
            quats.push_back({ OP_PRINT_STR, "", format, "" });
        }
        consume(); consume(); // ), ;
    }
    else if (peek(0).type == IDENFR && peek(1).type == ASSIGN) {
        std::string name = tokens[pos].value;
        consume(); consume(); // name, =
        if (peek(0).type == GETINTTK) {
            consume(); consume(); consume();
            quats.push_back({ OP_GETINT, name, "", "" });
        }
        else {
            std::string src = parseExp();
            quats.push_back({ OP_ASSIGN, name, src, "" });
        }
        consume(); // ;
    }
    else if (peek(0).type == RETURNTK) {
        consume(); if (peek(0).type != SEMICN) parseExp(); consume();
        quats.push_back({ OP_RET, "", "", "" });
    }
    outputComp("<Stmt>");
}

// --- 表达式部分：返回结果变量名并生成四元式 ---

std::string Parser::parseExp() {
    std::string res = parseAddExp();
    outputComp("<Exp>");
    return res;
}

std::string Parser::parseAddExp() {
    std::string left = parseMulExp();
    outputComp("<AddExp>");
    while (peek(0).type == PLUS || peek(0).type == MINU) {
        TokenType opType = peek(0).type;
        consume();
        std::string right = parseMulExp();
        std::string target = newTemp();
        quats.push_back({ (opType == PLUS ? OP_ADD : OP_SUB), target, left, right });
        left = target;
        outputComp("<AddExp>");
    }
    return left;
}

std::string Parser::parseMulExp() {
    std::string left = parseUnaryExp();
    outputComp("<MulExp>");
    while (peek(0).type == MULT || peek(0).type == DIV || peek(0).type == MOD) {
        TokenType opType = peek(0).type;
        consume();
        std::string right = parseUnaryExp();
        std::string target = newTemp();
        Op op = (opType == MULT ? OP_MUL : (opType == DIV ? OP_DIV : OP_MOD));
        quats.push_back({ op, target, left, right });
        left = target;
        outputComp("<MulExp>");
    }
    return left;
}

std::string Parser::parseUnaryExp() {
    std::string res;
    if (peek(0).type == PLUS || peek(0).type == MINU || peek(0).type == NOT) {
        TokenType opType = peek(0).type;
        consume();
        std::string operand = parseUnaryExp();
        if (opType == MINU) {
            res = newTemp();
            quats.push_back({ OP_SUB, res, "0", operand });
        }
        else if (opType == PLUS) {
            res = operand;
        }
        // NOT 暂不处理，题目要求仅涉及基本运算
    }
    else {
        res = parsePrimaryExp();
    }
    outputComp("<UnaryExp>");
    return res;
}

std::string Parser::parsePrimaryExp() {
    std::string res;
    if (peek(0).type == LPARENT) {
        consume(); res = parseExp(); consume();
    }
    else if (peek(0).type == INTCON) {
        res = parseNumber();
    }
    else {
        res = parseLVal();
    }
    outputComp("<PrimaryExp>");
    return res;
}

std::string Parser::parseLVal() {
    std::string name = tokens[pos].value;
    consume(); // ident
    outputComp("<LVal>");
    return name;
}

std::string Parser::parseNumber() {
    std::string val = tokens[pos].value;
    consume();
    outputComp("<Number>");
    return val;
}