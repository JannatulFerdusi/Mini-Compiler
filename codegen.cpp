#include "codegen.h"
#include <iostream>
#include <sstream>
#include <map>
#include <cctype>

void CodeGenerator::generate(const std::vector<std::string> &intermediate) {
    std::cout << "\n; Assembly Code Generated\n";
    std::cout << "section .data\n";
    std::cout << "section .text\n";
    std::cout << "global _start\n";
    std::cout << "_start:\n";

    std::map<std::string, std::string> regMap;
    int regCount = 1;

    auto getReg = [&](const std::string &name) -> std::string {
        if (name.empty()) return "";
        if (isdigit(name[0])) {
            return name; // number literal
        }
        if (regMap.find(name) == regMap.end()) {
            regMap[name] = "R" + std::to_string(regCount++);
        }
        return regMap[name];
    };

    for (auto &line : intermediate) {
        if (line.empty()) continue;

        std::istringstream iss(line);
        std::string token;
        iss >> token;

        // Handle label
        if (!token.empty() && token.back() == ':') {
            std::cout << token << "\n";
            continue;
        }

        // Handle GOTO
        if (token == "goto") {
            std::string label;
            iss >> label;
            std::cout << "    JMP " << label << "\n";
            continue;
        }

        // Handle IF_FALSE
        if (token == "if_false") {
            std::string cond, wordGoto, label;
            iss >> cond >> wordGoto >> label;
            std::string rcond = getReg(cond);
            std::cout << "    CMP " << rcond << ", 0\n";
            std::cout << "    JE " << label << "\n";
            continue;
        }

        // Handle PRINT
        if (token == "print" || token == "PRINT") {
            std::string var;
            iss >> var;
            std::string r = getReg(var);
            std::cout << "    PRINT " << r << "\n";
            continue;
        }

        // Otherwise it’s an assignment or arithmetic
        std::string lhs = token, eq, op1, op, op2;
        iss >> eq >> op1;

        if (!(iss >> op >> op2)) {
            // Simple assignment: x = 10 or x = y
            std::string rsrc = getReg(op1);
            std::string rdest = getReg(lhs);
            std::cout << "    MOV " << rdest << ", " << rsrc << "\n";
        } else {
            // Arithmetic or comparison
            std::string r1 = getReg(op1);
            std::string r2 = getReg(op2);
            std::string rres = getReg(lhs);

            if (op == "+") {
                std::cout << "    ADD " << rres << ", " << r1 << ", " << r2 << "\n";
            } else if (op == "-") {
                std::cout << "    SUB " << rres << ", " << r1 << ", " << r2 << "\n";
            } else if (op == "*") {
                std::cout << "    MUL " << rres << ", " << r1 << ", " << r2 << "\n";
            } else if (op == "/") {
                std::cout << "    DIV " << rres << ", " << r1 << ", " << r2 << "\n";
            } else if (op == "<") {
                std::cout << "    CMP " << r1 << ", " << r2 << "\n";
                std::cout << "    SET< " << rres << "\n";
            } else if (op == ">") {
                std::cout << "    CMP " << r1 << ", " << r2 << "\n";
                std::cout << "    SET> " << rres << "\n";
            } else if (op == "==") {
                std::cout << "    CMP " << r1 << ", " << r2 << "\n";
                std::cout << "    SETE " << rres << "\n";
            }
        }
    }

    std::cout << "    MOV EAX, 1\n";
    std::cout << "    INT 0x80\n";
}
