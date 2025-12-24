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

#endif