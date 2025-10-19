#include "parser.h"
#include <iostream>
#include <sstream>
#include <stack>
#include <algorithm>
#include <cctype>

// temp/label counters (file-local)
static int g_tempCount = 0;
static int g_labelCount = 0;

static std::string newTemp() {
    ++g_tempCount;
    return "t" + std::to_string(g_tempCount);
}

static std::string newLabel() {
    ++g_labelCount;
    return "L" + std::to_string(g_labelCount);
}

// Helper: precedence for operators
static int prec(const std::string &op) {
    if (op == "*" || op == "/") return 2;
    if (op == "+" || op == "-") return 1;
    // relational ops (lower than arithmetic)
    if (op == "<" || op == "<=" || op == ">" || op == ">=" || op == "==" || op == "!=") return 0;
    return -1;
}

// Convert a vector of token-strings (infix) to postfix token-strings (shunting-yard)
static std::vector<std::string> infixToPostfix(const std::vector<std::string> &tokens) {
    std::vector<std::string> output;
    std::stack<std::string> st;

    for (size_t i = 0; i < tokens.size(); ++i) {
        const std::string &tok = tokens[i];

        // operand (identifier or number)
        if (!tok.empty() && (std::isalpha((unsigned char)tok[0]) || std::isdigit((unsigned char)tok[0]))) {
            output.push_back(tok);
        }
        // left parenthesis
        else if (tok == "(") {
            st.push(tok);
        }
        // right parenthesis
        else if (tok == ")") {
            while (!st.empty() && st.top() != "(") {
                output.push_back(st.top());
                st.pop();
            }
            if (!st.empty() && st.top() == "(") st.pop();
        }
        // operator
        else {
            std::string op = tok;
            while (!st.empty() && st.top() != "(" && prec(st.top()) >= prec(op)) {
                output.push_back(st.top());
                st.pop();
            }
            st.push(op);
        }
    }

    while (!st.empty()) {
        output.push_back(st.top());
        st.pop();
    }

    return output;
}

// Generate three-address code from postfix tokens
// returns the name (temp or operand) that represents the result
static std::string generateFromPostfix(const std::vector<std::string> &postfix, std::vector<std::string> &intermediate) {
    std::stack<std::string> eval;
    for (const auto &tok : postfix) {
        // if operator
        if (tok == "+" || tok == "-" || tok == "*" || tok == "/" ||
            tok == "<" || tok == ">" || tok == "<=" || tok == ">=" || tok == "==" || tok == "!=") {
            if (eval.size() < 2) {
                // malformed expression; return empty
                return "";
            }
            std::string right = eval.top(); eval.pop();
            std::string left = eval.top(); eval.pop();
            std::string t = newTemp();
            intermediate.push_back(t + " = " + left + " " + tok + " " + right);
            eval.push(t);
        } else {
            // operand (identifier or number)
            eval.push(tok);
        }
    }

    if (!eval.empty()) return eval.top();
    return "";
}

// Helpers to read an expression from tokens vector starting at pos until a terminator
// terminators: ";" or ")" or "}" depending on context. pos is updated to point to the token AFTER the terminator.
static std::vector<std::string> readExpressionTokens(const std::vector<Token> &tokens, size_t &pos, const std::string &stopAt) {
    std::vector<std::string> exprTokens;
    // collect tokens until stopAt (value) or end
    while (pos < tokens.size()) {
        Token tk = tokens[pos];
        if (!stopAt.empty() && tk.value == stopAt) break;
        // stop also on separators that end expression: ";" or ")" or "{" or "}"
        if (tk.value == ";" || tk.value == ")" || tk.value == "{" || tk.value == "}") {
            break;
        }
        // push token values for identifiers, numbers, and operators/parentheses
        if (tk.type == IDENTIFIER || tk.type == NUMBER || tk.type == OPERATOR || tk.type == SEPARATOR || tk.type == KEYWORD) {
            // treat separators () as tokens too (LPAREN / RPAREN come as SEPARATOR with value "(" or ")")
            exprTokens.push_back(tk.value);
        } else {
            // other tokens: push raw
            exprTokens.push_back(tk.value);
        }
        ++pos;
    }
    // trim trailing whitespace tokens - already using values without whitespace
    return exprTokens;
}

// ---------- Parser implementation ----------

Parser::Parser(const std::vector<Token> &tks, SymbolTable &symTab)
    : tokens(tks), pos(0), symbolTable(symTab) {}

Token Parser::currentToken() {
    if (pos >= tokens.size()) return {END_OF_FILE, "", 0};
    return tokens[pos];
}

void Parser::advance() {
    if (pos < tokens.size()) ++pos;
}

// Forward-declare statement helper because we call it in nested contexts
void Parser::statement() {
    Token tok = currentToken();

    // End / EOF
    if (tok.type == END_OF_FILE) return;

    // -------------------------
    // Declaration: int ID ;
    // or int ID = expression ;
    // -------------------------
    if (tok.type == KEYWORD && tok.value == "int") {
        advance(); // skip 'int'
        Token var = currentToken();
        if (var.type == IDENTIFIER) {
            std::string varName = var.value;
            symbolTable.addVariable(varName, "int");
            advance();
            // initialization?
            if (currentToken().value == "=") {
                advance(); // skip '='
                // read expression until semicolon
                size_t p = pos;
                std::vector<std::string> exprTokens = readExpressionTokens(tokens, p, ";");
                // convert to postfix and generate TAC
                std::vector<std::string> postfix = infixToPostfix(exprTokens);
                std::string result = generateFromPostfix(postfix, intermediate);
                if (result.empty() && !exprTokens.empty()) {
                    // single literal/var
                    result = exprTokens.back();
                }
                // set pos to after expression tokens
                pos = p;
                if (currentToken().value == ";") advance();
                if (!result.empty()) {
                    intermediate.push_back(varName + " = " + result);
                }
            } else {
                if (currentToken().value == ";") advance();
            }
        } else {
            // unexpected token: skip
            advance();
        }
        return;
    }

    // -------------------------
    // print ( expression ) ;
    // -------------------------
    if (tok.type == IDENTIFIER && tok.value == "print") {
        advance(); // skip 'print'
        if (currentToken().value == "(") advance();
        // read expression until ')'
        size_t p = pos;
        std::vector<std::string> exprTokens = readExpressionTokens(tokens, p, ")");
        std::vector<std::string> postfix = infixToPostfix(exprTokens);
        std::string result = generateFromPostfix(postfix, intermediate);
        if (result.empty() && !exprTokens.empty()) result = exprTokens.back();
        pos = p;
        if (currentToken().value == ")") advance();
        if (currentToken().value == ";") advance();
        if (!result.empty()) {
            intermediate.push_back("print " + result);
        }
        return;
    }

    // -------------------------
    // Assignment: ID = expr ;
    // -------------------------
    if (tok.type == IDENTIFIER) {
        std::string lhs = tok.value;
        advance();
        if (currentToken().value == "=") {
            advance(); // skip '='
            size_t p = pos;
            std::vector<std::string> exprTokens = readExpressionTokens(tokens, p, ";");
            std::vector<std::string> postfix = infixToPostfix(exprTokens);
            std::string result = generateFromPostfix(postfix, intermediate);
            if (result.empty() && !exprTokens.empty()) result = exprTokens.back();
            pos = p;
            if (currentToken().value == ";") advance();
            if (!result.empty()) {
                intermediate.push_back(lhs + " = " + result);
            }
        } else {
            // not an assignment — skip to next
            return;
        }
        return;
    }

    // -------------------------
    // If statement: if ( condition ) { statements }
    // -------------------------
    if (tok.type == KEYWORD && tok.value == "if") {
        advance(); // skip 'if'
        if (currentToken().value == "(") advance();
        // read condition tokens until ')'
        size_t p = pos;
        std::vector<std::string> condTokens = readExpressionTokens(tokens, p, ")");
        std::vector<std::string> condPost = infixToPostfix(condTokens);
        std::string condTemp = generateFromPostfix(condPost, intermediate);
        if (condTemp.empty() && !condTokens.empty()) condTemp = condTokens.back();
        pos = p;
        if (currentToken().value == ")") advance();

        // expect '{'
        if (currentToken().value == "{") advance();

        std::string Lfalse = newLabel();
        std::string Lend = newLabel();

        // emit conditional jump
        intermediate.push_back("if_false " + condTemp + " goto " + Lfalse);

        // parse block statements until '}'
        while (currentToken().type != END_OF_FILE && currentToken().value != "}") {
            statement();
        }

        // after body, jump to end (optional depending on structure)
        intermediate.push_back("goto " + Lend);
        // false label
        intermediate.push_back(Lfalse + ":");

        // skip '}'
        if (currentToken().value == "}") advance();

        // end label
        intermediate.push_back(Lend + ":");

        return;
    }

    // -------------------------
    // While loop: while ( condition ) { statements }
    // -------------------------
    if (tok.type == KEYWORD && tok.value == "while") {
        advance(); // skip 'while'
        std::string Lstart = newLabel();
        std::string Lend = newLabel();

        // start label
        intermediate.push_back(Lstart + ":");

        if (currentToken().value == "(") advance();
        size_t p = pos;
        std::vector<std::string> condTokens = readExpressionTokens(tokens, p, ")");
        std::vector<std::string> condPost = infixToPostfix(condTokens);
        std::string condTemp = generateFromPostfix(condPost, intermediate);
        if (condTemp.empty() && !condTokens.empty()) condTemp = condTokens.back();
        pos = p;
        if (currentToken().value == ")") advance();

        if (currentToken().value == "{") advance();

        // if_false cond goto Lend
        intermediate.push_back("if_false " + condTemp + " goto " + Lend);

        // body
        while (currentToken().type != END_OF_FILE && currentToken().value != "}") {
            statement();
        }

        // goto start to loop
        intermediate.push_back("goto " + Lstart);
        // end label
        intermediate.push_back(Lend + ":");

        if (currentToken().value == "}") advance();

        return;
    }

    // -------------------------
    // Other tokens / separators - just advance
    // -------------------------
    advance();
}

void Parser::expression() {
    while (currentToken().type != END_OF_FILE) {
        statement();
    }
}

void Parser::parse() {
    // reset counters between parses if you want fresh numbering each run:
    // (Uncomment if desired)
    // g_tempCount = 0;
    // g_labelCount = 0;

    intermediate.clear();
    expression();
}

std::vector<std::string> Parser::getIntermediateCode() {
    return intermediate;
}
