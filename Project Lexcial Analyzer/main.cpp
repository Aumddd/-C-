#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <cctype>

using namespace std;

namespace Config {
    const bool ENABLE_PARSER_OUTPUT = true;
}

enum TokenType {
    IDENFR, INTCON, STRCON, MAINTK, CONSTTK, INTTK, BREAKTK, CONTINUETK,
    IFTK, ELSETK, NOT, AND, OR, WHILETK, GETINTTK, PRINTFTK, RETURNTK,
    VOIDTK, PLUS, MINU, MULT, DIV, MOD, LSS, LEQ, GRE, GEQ, EQL, NEQ,
    ASSIGN, SEMICN, COMMA, LPARENT, RPARENT, LBRACK, RBRACK, LBRACE, RBRACE
};

string tokenTypeStrings[] = {
    "IDENFR", "INTCON", "STRCON", "MAINTK", "CONSTTK", "INTTK", "BREAKTK", "CONTINUETK",
    "IFTK", "ELSETK", "NOT", "AND", "OR", "WHILETK", "GETINTTK", "PRINTFTK", "RETURNTK",
    "VOIDTK", "PLUS", "MINU", "MULT", "DIV", "MOD", "LSS", "LEQ", "GRE", "GEQ", "EQL", "NEQ",
    "ASSIGN", "SEMICN", "COMMA", "LPARENT", "RPARENT", "LBRACK", "RBRACK", "LBRACE", "RBRACE"
};

struct Token {
    TokenType type;
    string value;
    int line;
};

class Lexer {
private:
    string content;
    int pos = 0;
    int cur_line = 1;
    vector<Token> tokens;
    map<string, TokenType> keywords;

public:
    Lexer(string input) : content(input) {
        keywords = {
            {"main", MAINTK}, {"const", CONSTTK}, {"int", INTTK}, {"break", BREAKTK},
            {"continue", CONTINUETK}, {"if", IFTK}, {"else", ELSETK}, {"while", WHILETK},
            {"getint", GETINTTK}, {"printf", PRINTFTK}, {"return", RETURNTK}, {"void", VOIDTK}
        };
    }

    void analyze() {
        while (pos < content.length()) {
            char ch = content[pos];
            if (isspace(ch)) {
                if (ch == '\n') cur_line++;
                pos++;
            }
            else if (ch == '/' && pos + 1 < content.length() && content[pos + 1] == '/') {
                while (pos < content.length() && content[pos] != '\n') pos++;
            }
            else if (ch == '/' && pos + 1 < content.length() && content[pos + 1] == '*') {
                pos += 2;
                while (pos + 1 < content.length() && !(content[pos] == '*' && content[pos + 1] == '/')) {
                    if (content[pos] == '\n') cur_line++;
                    pos++;
                }
                pos += 2;
            }
            else if (isalpha(ch) || ch == '_') {
                string s;
                while (pos < content.length() && (isalnum(content[pos]) || content[pos] == '_')) s += content[pos++];
                if (keywords.count(s)) tokens.push_back({ keywords[s], s, cur_line });
                else tokens.push_back({ IDENFR, s, cur_line });
            }
            else if (isdigit(ch)) {
                string s;
                while (pos < content.length() && isdigit(content[pos])) s += content[pos++];
                tokens.push_back({ INTCON, s, cur_line });
            }
            else if (ch == '\"') {
                string s; s += content[pos++];
                while (pos < content.length() && content[pos] != '\"') s += content[pos++];
                if (pos < content.length()) s += content[pos++];
                tokens.push_back({ STRCON, s, cur_line });
            }
            else {
                string op; op += ch; pos++;
                if (pos < content.length() && ((ch == '!' || ch == '<' || ch == '>' || ch == '=') && content[pos] == '=')) op += content[pos++];
                else if (pos < content.length() && (ch == '&' && content[pos] == '&')) op += content[pos++];
                else if (pos < content.length() && (ch == '|' && content[pos] == '|')) op += content[pos++];
                static map<string, TokenType> ops = {
                    {"+",PLUS},{"-",MINU},{"*",MULT},{"/",DIV},{"%",MOD},{"<",LSS},{"<=",LEQ},
                    {">",GRE},{">=",GEQ},{"==",EQL},{"!=",NEQ},{"!",NOT},{"&&",AND},{"||",OR},
                    {"=",ASSIGN},{";",SEMICN},{",",COMMA},{"(",LPARENT},{")",RPARENT},
                    {"[",LBRACK},{"]",RBRACK},{"{",LBRACE},{"}",RBRACE}
                };
                if (ops.count(op)) tokens.push_back({ ops[op], op, cur_line });
            }
        }
    }
    vector<Token>& getTokens() { return tokens; }
};

class Parser {
private:
    vector<Token> tokens;
    int pos = 0;
    ofstream& outfile;

    Token peek(int offset = 0) {
        if (pos + offset >= tokens.size()) return { VOIDTK, "", -1 };
        return tokens[pos + offset];
    }

    void consume() {
        if (Config::ENABLE_PARSER_OUTPUT) {
            outfile << tokenTypeStrings[tokens[pos].type] << " " << tokens[pos].value << endl;
        }
        pos++;
    }

    void outputComp(string name) {
        if (Config::ENABLE_PARSER_OUTPUT) {
            if (name != "<BlockItem>" && name != "<Decl>" && name != "<BType>") {
                outfile << name << endl;
            }
        }
    }

public:
    Parser(vector<Token>& t, ofstream& out) : tokens(t), outfile(out) {}

    void parseCompUnit() {
        while (pos < tokens.size()) {
            if (peek(0).type == CONSTTK) {
                parseDecl();
            }
            else if (peek(0).type == INTTK && peek(1).type == MAINTK) {
                parseMainFuncDef();
            }
            else if (peek(0).type == INTTK && peek(1).type == IDENFR && peek(2).type != LPARENT) {
                parseDecl();
            }
            else {
                parseFuncDef();
            }
        }
        outputComp("<CompUnit>");
    }

    void parseDecl() {
        if (peek(0).type == CONSTTK) parseConstDecl();
        else parseVarDecl();
    }

    void parseConstDecl() {
        consume(); // const
        consume(); // int
        parseConstDef();
        while (peek(0).type == COMMA) { consume(); parseConstDef(); }
        consume(); // ;
        outputComp("<ConstDecl>");
    }

    void parseConstDef() {
        consume(); // ident
        while (peek(0).type == LBRACK) { consume(); parseConstExp(); consume(); }
        consume(); // =
        parseConstInitVal();
        outputComp("<ConstDef>");
    }

    void parseConstInitVal() {
        if (peek(0).type == LBRACE) {
            consume();
            if (peek(0).type != RBRACE) {
                parseConstInitVal();
                while (peek(0).type == COMMA) { consume(); parseConstInitVal(); }
            }
            consume();
        }
        else parseConstExp();
        outputComp("<ConstInitVal>");
    }

    void parseVarDecl() {
        consume(); // int
        parseVarDef();
        while (peek(0).type == COMMA) { consume(); parseVarDef(); }
        consume(); // ;
        outputComp("<VarDecl>");
    }

    void parseVarDef() {
        consume(); // ident
        while (peek(0).type == LBRACK) { consume(); parseConstExp(); consume(); }
        if (peek(0).type == ASSIGN) { consume(); parseInitVal(); }
        outputComp("<VarDef>");
    }

    void parseInitVal() {
        if (peek(0).type == LBRACE) {
            consume();
            if (peek(0).type != RBRACE) {
                parseInitVal();
                while (peek(0).type == COMMA) { consume(); parseInitVal(); }
            }
            consume();
        }
        else parseExp();
        outputComp("<InitVal>");
    }

    void parseFuncDef() {
        parseFuncType();
        consume(); // ident
        consume(); // (
        if (peek(0).type != RPARENT) parseFuncFParams();
        consume(); // )
        parseBlock();
        outputComp("<FuncDef>");
    }

    // --- 修改此处：不再在 main 前强行添加 FuncType 节点 ---
    void parseMainFuncDef() {
        consume(); // 消费 'int'，输出 INTTK int，但不输出 <FuncType>
        consume(); // 消费 'main'，输出 MAINTK main
        consume(); // (
        consume(); // )
        parseBlock();
        outputComp("<MainFuncDef>");
    }

    void parseFuncType() {
        consume(); // 消费 'int' 或 'void'
        outputComp("<FuncType>");
    }

    void parseFuncFParams() {
        parseFuncFParam();
        while (peek(0).type == COMMA) { consume(); parseFuncFParam(); }
        outputComp("<FuncFParams>");
    }

    void parseFuncFParam() {
        consume(); // int
        consume(); // ident
        if (peek(0).type == LBRACK) {
            consume(); consume(); // [ ]
            while (peek(0).type == LBRACK) { consume(); parseConstExp(); consume(); }
        }
        outputComp("<FuncFParam>");
    }

    void parseBlock() {
        consume(); // {
        while (peek(0).type != RBRACE) parseBlockItem();
        consume(); // }
        outputComp("<Block>");
    }

    void parseBlockItem() {
        if (peek(0).type == CONSTTK || peek(0).type == INTTK) parseDecl();
        else parseStmt();
    }

    void parseStmt() {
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
            consume(); if (peek(0).type != SEMICN) parseExp(); consume();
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
            int ptr = pos;
            bool isAssign = false;
            while (ptr < tokens.size() && tokens[ptr].type != SEMICN) {
                if (tokens[ptr].type == ASSIGN) { isAssign = true; break; }
                ptr++;
            }
            if (isAssign) {
                parseLVal(); consume(); // =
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

    void parseExp() { parseAddExp(); outputComp("<Exp>"); }
    void parseCond() { parseLOrExp(); outputComp("<Cond>"); }
    void parseLVal() {
        consume(); // ident
        while (peek(0).type == LBRACK) { consume(); parseExp(); consume(); }
        outputComp("<LVal>");
    }
    void parsePrimaryExp() {
        if (peek(0).type == LPARENT) { consume(); parseExp(); consume(); }
        else if (peek(0).type == INTCON) parseNumber();
        else parseLVal();
        outputComp("<PrimaryExp>");
    }
    void parseNumber() { consume(); outputComp("<Number>"); }
    void parseUnaryExp() {
        if (peek(0).type == PLUS || peek(0).type == MINU || peek(0).type == NOT) {
            parseUnaryOp(); parseUnaryExp();
        }
        else if (peek(0).type == IDENFR && peek(1).type == LPARENT) {
            consume(); consume();
            if (peek(0).type != RPARENT) parseFuncRParams();
            consume();
        }
        else parsePrimaryExp();
        outputComp("<UnaryExp>");
    }
    void parseUnaryOp() { consume(); outputComp("<UnaryOp>"); }
    void parseFuncRParams() {
        parseExp();
        while (peek(0).type == COMMA) { consume(); parseExp(); }
        outputComp("<FuncRParams>");
    }
    void parseMulExp() {
        parseUnaryExp(); outputComp("<MulExp>");
        while (peek(0).type == MULT || peek(0).type == DIV || peek(0).type == MOD) {
            consume(); parseUnaryExp(); outputComp("<MulExp>");
        }
    }
    void parseAddExp() {
        parseMulExp(); outputComp("<AddExp>");
        while (peek(0).type == PLUS || peek(0).type == MINU) {
            consume(); parseMulExp(); outputComp("<AddExp>");
        }
    }
    void parseRelExp() {
        parseAddExp(); outputComp("<RelExp>");
        while (peek(0).type == LSS || peek(0).type == LEQ || peek(0).type == GRE || peek(0).type == GEQ) {
            consume(); parseAddExp(); outputComp("<RelExp>");
        }
    }
    void parseEqExp() {
        parseRelExp(); outputComp("<EqExp>");
        while (peek(0).type == EQL || peek(0).type == NEQ) {
            consume(); parseRelExp(); outputComp("<EqExp>");
        }
    }
    void parseLAndExp() {
        parseEqExp(); outputComp("<LAndExp>");
        while (peek(0).type == AND) {
            consume(); parseEqExp(); outputComp("<LAndExp>");
        }
    }
    void parseLOrExp() {
        parseLAndExp(); outputComp("<LOrExp>");
        while (peek(0).type == OR) {
            consume(); parseLAndExp(); outputComp("<LOrExp>");
        }
    }
    void parseConstExp() { parseAddExp(); outputComp("<ConstExp>"); }
};

int main() {
    ifstream infile("testfile.txt");
    ofstream outfile("output.txt");
    if (!infile.is_open()) return 1;
    string content((istreambuf_iterator<char>(infile)), istreambuf_iterator<char>());
    Lexer lexer(content);
    lexer.analyze();
    Parser parser(lexer.getTokens(), outfile);
    parser.parseCompUnit();
    return 0;
}