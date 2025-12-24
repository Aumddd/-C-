#include "Parser.h"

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

// --- 核心入口：编译单元 ---
void Parser::parseCompUnit() {
    while (pos < (int)tokens.size()) {
        if (peek(0).type == CONSTTK) {
            parseDecl();
        }
        else if (peek(0).type == INTTK && peek(1).type == MAINTK) {
            parseMainFuncDef();
        }
        else if (peek(0).type == INTTK && peek(1).type == IDENFR && peek(2).type != LPARENT) {
            parseDecl();
        }
        else if (peek(0).type == VOIDTK || peek(0).type == INTTK) {
            parseFuncDef();
        }
        else break;
    }
    outputComp("<CompUnit>");
}

// --- 声明与变量定义 ---
void Parser::parseDecl() {
    if (peek(0).type == CONSTTK) parseConstDecl();
    else parseVarDecl();
}

void Parser::parseConstDecl() {
    consume(); // const
    consume(); // int
    parseConstDef();
    while (peek(0).type == COMMA) {
        consume();
        parseConstDef();
    }
    consume(); // ;
    outputComp("<ConstDecl>");
}

void Parser::parseConstDef() {
    consume(); // ident
    while (peek(0).type == LBRACK) {
        consume(); // [
        parseConstExp();
        consume(); // ]
    }
    consume(); // =
    parseConstInitVal();
    outputComp("<ConstDef>");
}

void Parser::parseConstInitVal() {
    if (peek(0).type == LBRACE) {
        consume();
        if (peek(0).type != RBRACE) {
            parseConstInitVal();
            while (peek(0).type == COMMA) {
                consume();
                parseConstInitVal();
            }
        }
        consume();
    }
    else parseConstExp();
    outputComp("<ConstInitVal>");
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
    consume(); // ident
    while (peek(0).type == LBRACK) {
        consume();
        parseConstExp();
        consume();
    }
    if (peek(0).type == ASSIGN) {
        consume();
        parseInitVal();
    }
    outputComp("<VarDef>");
}

void Parser::parseInitVal() {
    if (peek(0).type == LBRACE) {
        consume();
        if (peek(0).type != RBRACE) {
            parseInitVal();
            while (peek(0).type == COMMA) {
                consume();
                parseInitVal();
            }
        }
        consume();
    }
    else parseExp();
    outputComp("<InitVal>");
}

// --- 函数定义 ---
void Parser::parseFuncDef() {
    parseFuncType();
    consume(); // ident
    consume(); // (
    if (peek(0).type != RPARENT) parseFuncFParams();
    consume(); // )
    parseBlock();
    outputComp("<FuncDef>");
}

void Parser::parseMainFuncDef() {
    // 按照要求：手动消费 'int'，不输出 <FuncType>
    consume(); // INTTK int
    consume(); // MAINTK main
    consume(); // (
    consume(); // )
    parseBlock();
    outputComp("<MainFuncDef>");
}

void Parser::parseFuncType() {
    consume(); // void or int
    outputComp("<FuncType>");
}

void Parser::parseFuncFParams() {
    parseFuncFParam();
    while (peek(0).type == COMMA) {
        consume();
        parseFuncFParam();
    }
    outputComp("<FuncFParams>");
}

void Parser::parseFuncFParam() {
    consume(); // int
    consume(); // ident
    if (peek(0).type == LBRACK) {
        consume(); // [
        consume(); // ]
        while (peek(0).type == LBRACK) {
            consume();
            parseConstExp();
            consume();
        }
    }
    outputComp("<FuncFParam>");
}

// --- 语句 Block / Stmt ---
void Parser::parseBlock() {
    consume(); // {
    while (peek(0).type != RBRACE) parseBlockItem();
    consume(); // }
    outputComp("<Block>");
}

void Parser::parseBlockItem() {
    if (peek(0).type == CONSTTK || peek(0).type == INTTK) parseDecl();
    else parseStmt();
}

void Parser::parseStmt() {
    if (peek(0).type == IFTK) {
        consume(); consume(); parseCond(); consume(); parseStmt();
        if (peek(0).type == ELSETK) { consume(); parseStmt(); }
    }
    else if (peek(0).type == WHILETK) {
        consume(); consume(); parseCond(); consume(); parseStmt();
    }
    else if (peek(0).type == BREAKTK || peek(0).type == CONTINUETK) {
        consume(); consume();
    }
    else if (peek(0).type == RETURNTK) {
        consume();
        if (peek(0).type != SEMICN) parseExp();
        consume();
    }
    else if (peek(0).type == PRINTFTK) {
        consume(); consume(); consume();
        while (peek(0).type == COMMA) { consume(); parseExp(); }
        consume(); consume();
    }
    else if (peek(0).type == LBRACE) {
        parseBlock();
    }
    else if (peek(0).type == SEMICN) {
        consume();
    }
    else {
        // 区分赋值语句与表达式语句
        int ptr = pos;
        bool isAssign = false;
        while (ptr < (int)tokens.size() && tokens[ptr].type != SEMICN) {
            if (tokens[ptr].type == ASSIGN) { isAssign = true; break; }
            ptr++;
        }
        if (isAssign) {
            parseLVal();
            consume(); // =
            if (peek(0).type == GETINTTK) { consume(); consume(); consume(); }
            else parseExp();
            consume();
        }
        else {
            parseExp(); consume();
        }
    }
    outputComp("<Stmt>");
}

// --- 表达式层级 (关键点：级联输出顺序) ---
void Parser::parseExp() {
    parseAddExp();
    outputComp("<Exp>");
}

void Parser::parseConstExp() {
    parseAddExp();
    outputComp("<ConstExp>");
}

void Parser::parseCond() {
    parseLOrExp();
    outputComp("<Cond>");
}

void Parser::parseLVal() {
    consume(); // ident
    while (peek(0).type == LBRACK) {
        consume();
        parseExp();
        consume();
    }
    outputComp("<LVal>");
}

void Parser::parsePrimaryExp() {
    if (peek(0).type == LPARENT) {
        consume();
        parseExp();
        consume();
    }
    else if (peek(0).type == INTCON) {
        parseNumber(); // 核心：数字后接 <Number>
    }
    else {
        parseLVal();
    }
    outputComp("<PrimaryExp>");
}

void Parser::parseNumber() {
    consume();
    outputComp("<Number>");
}

void Parser::parseUnaryExp() {
    if (peek(0).type == PLUS || peek(0).type == MINU || peek(0).type == NOT) {
        parseUnaryOp();
        parseUnaryExp();
    }
    else if (peek(0).type == IDENFR && peek(1).type == LPARENT) {
        consume(); consume();
        if (peek(0).type != RPARENT) parseFuncRParams();
        consume();
    }
    else parsePrimaryExp();
    outputComp("<UnaryExp>");
}

void Parser::parseUnaryOp() {
    consume();
    outputComp("<UnaryOp>");
}

void Parser::parseFuncRParams() {
    parseExp();
    while (peek(0).type == COMMA) {
        consume();
        parseExp();
    }
    outputComp("<FuncRParams>");
}

// 左递归文法转换的级联输出逻辑
void Parser::parseMulExp() {
    parseUnaryExp();
    outputComp("<MulExp>");
    while (peek(0).type == MULT || peek(0).type == DIV || peek(0).type == MOD) {
        consume();
        parseUnaryExp();
        outputComp("<MulExp>");
    }
}

void Parser::parseAddExp() {
    parseMulExp();
    outputComp("<AddExp>");
    while (peek(0).type == PLUS || peek(0).type == MINU) {
        consume();
        parseMulExp();
        outputComp("<AddExp>");
    }
}

void Parser::parseRelExp() {
    parseAddExp();
    outputComp("<RelExp>");
    while (peek(0).type == LSS || peek(0).type == LEQ || peek(0).type == GRE || peek(0).type == GEQ) {
        consume();
        parseAddExp();
        outputComp("<RelExp>");
    }
}

void Parser::parseEqExp() {
    parseRelExp();
    outputComp("<EqExp>");
    while (peek(0).type == EQL || peek(0).type == NEQ) {
        consume();
        parseRelExp();
        outputComp("<EqExp>");
    }
}

void Parser::parseLAndExp() {
    parseEqExp();
    outputComp("<LAndExp>");
    while (peek(0).type == AND) {
        consume();
        parseEqExp();
        outputComp("<LAndExp>");
    }
}

void Parser::parseLOrExp() {
    parseLAndExp();
    outputComp("<LOrExp>");
    while (peek(0).type == OR) {
        consume();
        parseLAndExp();
        outputComp("<LOrExp>");
    }
}