#ifndef TOKEN_H
#define TOKEN_H

#include <string>

enum TokenType {
    KEYWORD, IDENTIFIER, NUMBER,
    OPERATOR, SEPARATOR, END_OF_FILE
};

struct Token {
    TokenType type;
    std::string value;
    int line;
};

#endif

