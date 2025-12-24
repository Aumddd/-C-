#include "Lexer.h"
#include <cctype>
#include <iostream>

// 构造函数：初始化成员变量并加载关键字表
Lexer::Lexer(std::string input) : content(input), pos(0) {
    keywords = {
        {"main", MAINTK}, {"const", CONSTTK}, {"int", INTTK}, {"break", BREAKTK},
        {"continue", CONTINUETK}, {"if", IFTK}, {"else", ELSETK}, {"while", WHILETK},
        {"getint", GETINTTK}, {"printf", PRINTFTK}, {"return", RETURNTK}, {"void", VOIDTK}
    };
}

// 跳过空白字符、单行注释 (//) 和多行注释 (/* ... */)
void Lexer::skipWhitespaceAndComments() {
    while (pos < content.length()) {
        if (isspace(content[pos])) {
            pos++;
        }
        else if (content[pos] == '/' && pos + 1 < content.length()) {
            if (content[pos + 1] == '/') {
                // 跳过单行注释
                while (pos < content.length() && content[pos] != '\n') pos++;
            }
            else if (content[pos + 1] == '*') {
                // 跳过多行注释
                pos += 2;
                while (pos + 1 < content.length() && !(content[pos] == '*' && content[pos + 1] == '/')) {
                    pos++;
                }
                pos += 2; // 跳过最后两个字符 '*/'
            }
            else break;
        }
        else break;
    }
}

// 核心扫描逻辑
void Lexer::analyze() {
    while (pos < content.length()) {
        skipWhitespaceAndComments();
        if (pos >= content.length()) break;

        char ch = content[pos];

        // 1. 识别标识符和关键字
        if (isalpha(ch) || ch == '_') {
            std::string s;
            while (pos < content.length() && (isalnum(content[pos]) || content[pos] == '_')) {
                s += content[pos++];
            }
            if (keywords.count(s)) tokens.push_back({ keywords[s], s });
            else tokens.push_back({ IDENFR, s });
        }
        // 2. 识别整数常量 (INTCON)
        else if (isdigit(ch)) {
            std::string s;
            while (pos < content.length() && isdigit(content[pos])) {
                s += content[pos++];
            }
            tokens.push_back({ INTCON, s });
        }
        // 3. 识别格式化字符串 (STRCON)
        else if (ch == '\"') {
            std::string s;
            s += content[pos++];
            while (pos < content.length() && content[pos] != '\"') {
                s += content[pos++];
            }
            if (pos < content.length()) s += content[pos++];
            tokens.push_back({ STRCON, s });
        }
        // 4. 识别运算符和分界符
        else {
            std::string op;
            op += ch;
            pos++;

            // 处理双字符运算符 (如 <=, ==, &&, || 等)
            if (ch == '!' || ch == '<' || ch == '>' || ch == '=' || ch == '&' || ch == '|') {
                if (pos < content.length() && (content[pos] == '=' || (content[pos] == ch && (ch == '&' || ch == '|')))) {
                    op += content[pos++];
                }
            }

            if (op == "+") tokens.push_back({ PLUS, op });
            else if (op == "-") tokens.push_back({ MINU, op });
            else if (op == "*") tokens.push_back({ MULT, op });
            else if (op == "/") tokens.push_back({ DIV, op });
            else if (op == "%") tokens.push_back({ MOD, op });
            else if (op == "<") tokens.push_back({ LSS, op });
            else if (op == "<=") tokens.push_back({ LEQ, op });
            else if (op == ">") tokens.push_back({ GRE, op });
            else if (op == ">=") tokens.push_back({ GEQ, op });
            else if (op == "==") tokens.push_back({ EQL, op });
            else if (op == "!=") tokens.push_back({ NEQ, op });
            else if (op == "!") tokens.push_back({ NOT, op });
            else if (op == "&&") tokens.push_back({ AND, op });
            else if (op == "||") tokens.push_back({ OR, op });
            else if (op == "=") tokens.push_back({ ASSIGN, op });
            else if (op == ";") tokens.push_back({ SEMICN, op });
            else if (op == ",") tokens.push_back({ COMMA, op });
            else if (op == "(") tokens.push_back({ LPARENT, op });
            else if (op == ")") tokens.push_back({ RPARENT, op });
            else if (op == "[") tokens.push_back({ LBRACK, op });
            else if (op == "]") tokens.push_back({ RBRACK, op });
            else if (op == "{") tokens.push_back({ LBRACE, op });
            else if (op == "}") tokens.push_back({ RBRACE, op });
        }
    }
}

// 返回识别到的所有 Token 序列
std::vector<Token>& Lexer::getTokens() {
    return tokens;
}