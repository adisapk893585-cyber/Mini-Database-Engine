#ifndef PARSER_H
#define PARSER_H

#include <string>
#include <vector>

#include "Lexer.h"
#include "Statement.h"

// Recursive descent parser: one function per grammar rule.
// It only understands syntax. It never touches a table.
class Parser
{
public:
    explicit Parser(const std::string& query);

    // Throws std::runtime_error if the query is not valid.
    Statement parse();

private:
    std::vector<Token> tokens;
    std::size_t position = 0;

    CreateStatement parseCreate();
    InsertStatement parseInsert();
    SelectStatement parseSelect();
    UpdateStatement parseUpdate();
    DeleteStatement parseDelete();
    std::vector<Condition> parseWhere();
    Condition parseCondition();

    const Token& current() const;

    // accept: consume the token if it matches, and say whether it did.
    // expect: consume the token, or throw.
    bool acceptKeyword(const std::string& keyword);
    bool acceptSymbol(const std::string& symbol);
    void expectKeyword(const std::string& keyword);
    void expectSymbol(const std::string& symbol);
    std::string expectName();
    std::string expectValue();

    [[noreturn]] void fail(const std::string& expected) const;
};

#endif
