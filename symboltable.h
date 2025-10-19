#ifndef SYMBOLTABLE_H
#define SYMBOLTABLE_H

#include <string>
#include <unordered_map>
#include <iostream>

class SymbolTable {
public:
    void addVariable(const std::string &name, const std::string &type);
    bool exists(const std::string &name);
    void print();
private:
    std::unordered_map<std::string, std::string> table;
};

#endif

