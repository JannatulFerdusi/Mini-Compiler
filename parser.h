#ifndef PARSER_H
#define PARSER_H

#include <vector>
#include <string>
#include "token.h"
#include "symboltable.h"

class Parser {
private:
    std::vector<Token> tokens;
    size_t pos;                  // For tracking current token position
    SymbolTable& symbolTable;    // Reference to symbol table
    std::vector<std::string> intermediate;

    Token currentToken();
    void advance();
    void arithmeticExpression(const std::string& varName);
    void statement();
    void expression();

public:
    Parser(const std::vector<Token>& tks, SymbolTable& symTab);
    void parse();
    std::vector<std::string> getIntermediateCode();
};

#endif
