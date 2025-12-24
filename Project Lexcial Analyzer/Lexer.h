#ifndef LEXER_H
#define LEXER_H

#include "Common.h"
#include <vector>
#include <string>
#include <map>

class Lexer {
private:
    std::string content;  // 声明变量
    int pos;
    std::vector<Token> tokens;
    std::map<std::string, TokenType> keywords;

    void skipWhitespaceAndComments(); // 声明内部函数

public:
    Lexer(std::string input);
    void analyze();
    std::vector<Token>& getTokens();
    void dump(std::ostream& out);
};

#endif