#include "symboltable.h"

void SymbolTable::addVariable(const std::string &name, const std::string &type) {
    table[name] = type;
}

bool SymbolTable::exists(const std::string &name) {
    return table.find(name) != table.end();
}

void SymbolTable::print() {
    std::cout << "\n--- Symbol Table ---\n";
    for (auto &entry : table) {
        std::cout << entry.first << " : " << entry.second << "\n";
    }
}

