#ifndef COMMON_H
#define COMMON_H

#include <string>
#include <vector>
#include <map>

enum TokenType {
    IDENFR, INTCON, STRCON, MAINTK, CONSTTK, INTTK, BREAKTK, CONTINUETK,
    IFTK, ELSETK, NOT, AND, OR, WHILETK, GETINTTK, PRINTFTK, RETURNTK,
    VOIDTK, PLUS, MINU, MULT, DIV, MOD, LSS, LEQ, GRE, GEQ, EQL, NEQ,
    ASSIGN, SEMICN, COMMA, LPARENT, RPARENT, LBRACK, RBRACK, LBRACE, RBRACE
};

extern std::string tokenTypeStrings[];

struct Token {
    TokenType type;
    std::string value;
    int line;
};

enum Op {
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
    OP_ASSIGN, OP_GETINT, OP_PRINT_STR, OP_PRINT_INT,
    OP_LABEL, OP_GOTO, OP_RET
};

struct Quat {
    Op op;
    std::string res, arg1, arg2;
};

#endif