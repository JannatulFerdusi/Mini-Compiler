#include <iostream>
#include <sstream>
#include "lexer.h"
#include "parser.h"
#include "symboltable.h"
#include "codegen.h"
#include "token.h"

int main() {
    // -----------------------------
    // Take input from the user
    // -----------------------------
    std::cout << "Enter your code (end with an empty line):\n";
    std::string code, line;
    while (true) {
        std::getline(std::cin, line);
        if (line.empty()) break;  // empty line ends input
        code += line + "\n";
    }

    // -----------------------------
    // Lexical Analysis
    // -----------------------------
    Lexer lexer(code);
    std::vector<Token> tokens = lexer.tokenize();

    std::cout << "\n--- Tokens ---\n";
    for (auto &t : tokens) {
        std::string type;
        switch(t.type) {
            case KEYWORD: type = "INT"; break;  // only 'int' for now
            case IDENTIFIER: type = "ID"; break;
            case NUMBER: type = "NUM"; break;
            case OPERATOR: type = "OP"; break;
            case SEPARATOR:
                if (t.value == ";") type = "SEMICOLON";
                else if (t.value == "(") type = "LPAREN";
                else if (t.value == ")") type = "RPAREN";
                else if (t.value == "{") type = "LBRACE";
                else if (t.value == "}") type = "RBRACE";
                break;
            default: type = "UNKNOWN"; break;
        }
        std::cout << type << "\t" << t.value << "\t(line " << t.line << ")\n";
    }

    // -----------------------------
    // Parsing & Symbol Table
    // -----------------------------
    SymbolTable symTab;
    Parser parser(tokens, symTab);
    parser.parse();

    symTab.print();

    // -----------------------------
    // Intermediate Code
    // -----------------------------
    std::vector<std::string> intermediate = parser.getIntermediateCode();
    std::cout << "\n--- Intermediate Code ---\n";
    for (auto &line : intermediate) {
        std::cout << line << "\n";
    }

    // -----------------------------
    // Assembly-like Code Generation
    // -----------------------------
    CodeGenerator codegen;
    codegen.generate(intermediate);

    return 0;
}
