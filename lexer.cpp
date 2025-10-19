#include "lexer.h"
#include <cctype>

Lexer::Lexer(const std::string &input) : code(input), pos(0), line(1) {}

char Lexer::currentChar() {
    if (pos >= code.size()) return '\0';
    return code[pos];
}

void Lexer::advance() { pos++; }

bool Lexer::isKeyword(const std::string &s) {
    return s == "int" || s == "if" || s == "while" || s == "void";
}

Token Lexer::getNextToken() {
    while (currentChar() != '\0') {
        // Track new lines
        if (currentChar() == '\n') { advance(); line++; continue; }

        if (isspace(currentChar())) { advance(); continue; }

        // Identifiers / keywords
        if (isalpha(currentChar())) {
            std::string id;
            while (isalnum(currentChar())) { id += currentChar(); advance(); }
            if (isKeyword(id)) return {KEYWORD, id, line};
            else return {IDENTIFIER, id, line};
        }

        // Numbers
        if (isdigit(currentChar())) {
            std::string num;
            while (isdigit(currentChar())) { num += currentChar(); advance(); }
            return {NUMBER, num, line};
        }

        // Operators
        char c = currentChar();
        advance();
        if (c == '+' || c == '-' || c == '*' || c == '/' || c == '=' || c == '>' || c == '<')
            return {OPERATOR, std::string(1,c), line};

        // Separators
        if (c == ';' || c == '(' || c == ')' || c == '{' || c == '}')
            return {SEPARATOR, std::string(1,c), line};
    }

    return {END_OF_FILE, "", line};
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    Token t = getNextToken();
    while (t.type != END_OF_FILE) {
        tokens.push_back(t);
        t = getNextToken();
    }
    return tokens;
}


