#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <cctype>

using namespace std;

// 全局配置管理：方便打开或关闭输出功能
namespace Config {
    const bool ENABLE_LEXER_OUTPUT = true; // 设为 true 输出到文件，false 则关闭输出
}

// 词法单元类别码定义
enum TokenType {
    IDENFR, INTCON, STRCON, MAINTK, CONSTTK, INTTK, BREAKTK, CONTINUETK,
    IFTK, ELSETK, NOT, AND, OR, WHILETK, GETINTTK, PRINTFTK, RETURNTK,
    VOIDTK, PLUS, MINU, MULT, DIV, MOD, LSS, LEQ, GRE, GEQ, EQL, NEQ,
    ASSIGN, SEMICN, COMMA, LPARENT, RPARENT, LBRACK, RBRACK, LBRACE, RBRACE
};

// 关键字映射表
map<string, TokenType> keywords = {
    {"main", MAINTK}, {"const", CONSTTK}, {"int", INTTK}, {"break", BREAKTK},
    {"continue", CONTINUETK}, {"if", IFTK}, {"else", ELSETK}, {"while", WHILETK},
    {"getint", GETINTTK}, {"printf", PRINTFTK}, {"return", RETURNTK}, {"void", VOIDTK}
};

// 类别码字符串映射，用于结果输出
string tokenTypeStrings[] = {
    "IDENFR", "INTCON", "STRCON", "MAINTK", "CONSTTK", "INTTK", "BREAKTK", "CONTINUETK",
    "IFTK", "ELSETK", "NOT", "AND", "OR", "WHILETK", "GETINTTK", "PRINTFTK", "RETURNTK",
    "VOIDTK", "PLUS", "MINU", "MULT", "DIV", "MOD", "LSS", "LEQ", "GRE", "GEQ", "EQL", "NEQ",
    "ASSIGN", "SEMICN", "COMMA", "LPARENT", "RPARENT", "LBRACK", "RBRACK", "LBRACE", "RBRACE"
};

struct Token {
    TokenType type;
    string value;
    int line; // 记录单词所在的行号，为后续错误处理预留
};

class Lexer {
private:
    string content;
    int pos;
    int cur_line;
    vector<Token> tokens;

    // 跳过空白字符并处理单行(//)和多行(/* */)注释，同时更新行号
    void skipWhitespaceAndComments() {
        while (pos < content.length()) {
            if (isspace(content[pos])) {
                if (content[pos] == '\n') cur_line++;
                pos++;
            }
            else if (content[pos] == '/' && pos + 1 < content.length()) {
                if (content[pos + 1] == '/') { // 处理单行注释
                    while (pos < content.length() && content[pos] != '\n') pos++;
                }
                else if (content[pos + 1] == '*') { // 处理多行注释
                    pos += 2;
                    while (pos + 1 < content.length() && !(content[pos] == '*' && content[pos + 1] == '/')) {
                        if (content[pos] == '\n') cur_line++;
                        pos++;
                    }
                    pos += 2; // 跳过 */
                }
                else break;
            }
            else break;
        }
    }

    // 将识别到的单词及其行号存入 Token 序列
    void addToken(TokenType type, string val) {
        tokens.push_back({ type, val, cur_line });
    }

public:
    Lexer(string input) : content(input), pos(0), cur_line(1) {}

    // 执行词法分析主循环，识别标识符、数值、字符串和运算符
    void analyze() {
        while (pos < content.length()) {
            skipWhitespaceAndComments();
            if (pos >= content.length()) break;

            char ch = content[pos];
            if (isalpha(ch) || ch == '_') { // 识别标识符或关键字
                string s;
                while (pos < content.length() && (isalnum(content[pos]) || content[pos] == '_')) {
                    s += content[pos++];
                }
                if (keywords.count(s)) addToken(keywords[s], s);
                else addToken(IDENFR, s);
            }
            else if (isdigit(ch)) { // 识别十进制数值常量
                string s;
                while (pos < content.length() && isdigit(content[pos])) {
                    s += content[pos++];
                }
                addToken(INTCON, s);
            }
            else if (ch == '\"') { // 识别格式字符串
                string s;
                s += content[pos++];
                while (pos < content.length() && content[pos] != '\"') {
                    if (content[pos] == '\n') cur_line++;
                    s += content[pos++];
                }
                if (pos < content.length()) s += content[pos++];
                addToken(STRCON, s);
            }
            else { // 识别运算符和分界符
                string op;
                op += ch;
                pos++;
                // 处理双字符运算符如 <=, ==, &&, ||
                if (ch == '!' || ch == '<' || ch == '>' || ch == '=' || ch == '&' || ch == '|') {
                    if (pos < content.length() && (content[pos] == '=' || content[pos] == ch)) {
                        op += content[pos++];
                    }
                }

                if (op == "+") addToken(PLUS, op);
                else if (op == "-") addToken(MINU, op);
                else if (op == "*") addToken(MULT, op);
                else if (op == "/") addToken(DIV, op);
                else if (op == "%") addToken(MOD, op);
                else if (op == "<") addToken(LSS, op);
                else if (op == "<=") addToken(LEQ, op);
                else if (op == ">") addToken(GRE, op);
                else if (op == ">=") addToken(GEQ, op);
                else if (op == "==") addToken(EQL, op);
                else if (op == "!=") addToken(NEQ, op);
                else if (op == "!") addToken(NOT, op);
                else if (op == "&&") addToken(AND, op);
                else if (op == "||") addToken(OR, op);
                else if (op == "=") addToken(ASSIGN, op);
                else if (op == ";") addToken(SEMICN, op);
                else if (op == ",") addToken(COMMA, op);
                else if (op == "(") addToken(LPARENT, op);
                else if (op == ")") addToken(RPARENT, op);
                else if (op == "[") addToken(LBRACK, op);
                else if (op == "]") addToken(RBRACK, op);
                else if (op == "{") addToken(LBRACE, op);
                else if (op == "}") addToken(RBRACE, op);
            }
        }
    }

    // 将分析结果按要求格式输出到指定文件流
    void dump(ostream& out) {
        for (const auto& t : tokens) {
            out << tokenTypeStrings[t.type] << " " << t.value << endl;
        }
    }
};

// 程序主入口：负责文件读写逻辑和调用词法分析器
int main() {
    ifstream infile("testfile.txt");
    if (!infile.is_open()) return 1;

    // 一次性读取文件内容到字符串
    string content((istreambuf_iterator<char>(infile)), istreambuf_iterator<char>());
    infile.close();

    Lexer lexer(content);
    lexer.analyze();

    // 根据配置决定是否生成输出文件
    if (Config::ENABLE_LEXER_OUTPUT) {
        ofstream outfile("output.txt");
        if (outfile.is_open()) {
            lexer.dump(outfile);
            outfile.close();
        }
    }

    return 0;
}