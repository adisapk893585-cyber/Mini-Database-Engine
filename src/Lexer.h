#ifndef LEXER_H
#define LEXER_H

#include <string>
#include <vector>

enum class TokenType
{
    Word,       // SELECT, students
    Number,     // 42, -7, 3.5
    String,     // 'Kumar, A'
    Symbol,     // ( ) , ; * = != < <= > >=
    End
};

struct Token
{
    TokenType type;
    std::string text;
};

// Splits a query into tokens. The last token is always End.
// Throws std::runtime_error on characters it does not understand.
std::vector<Token> tokenize(const std::string& query);

#endif
