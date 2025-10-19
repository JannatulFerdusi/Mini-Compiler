#ifndef LEXER_H
#define LEXER_H

#include <string>
#include <vector>
#include "token.h"

class Lexer {
public:
    Lexer(const std::string &input);
    std::vector<Token> tokenize();
private:
    std::string code;
    int pos;
    int line;  // current line number
    char currentChar();
    void advance();
    Token getNextToken();
    bool isKeyword(const std::string &s);
};

#endif

