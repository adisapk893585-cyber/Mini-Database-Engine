#include "Lexer.h"

#include <cctype>
#include <stdexcept>

using namespace std;

namespace
{

bool isDigit(char ch)
{
    return isdigit(static_cast<unsigned char>(ch));
}

bool isWordStart(char ch)
{
    return isalpha(static_cast<unsigned char>(ch)) || ch == '_';
}

bool isWordChar(char ch)
{
    return isWordStart(ch) || isDigit(ch);
}

}

vector<Token> tokenize(const string& query)
{
    vector<Token> tokens;
    size_t i = 0;

    // Character at position p, or '\0' past the end
    auto at = [&](size_t p) { return p < query.size() ? query[p] : '\0'; };

    while(i < query.size())
    {
        char ch = query[i];

        if(isspace(static_cast<unsigned char>(ch)))
        {
            i++;
        }
        else if(isWordStart(ch))
        {
            size_t start = i;

            while(isWordChar(at(i)))
                i++;

            tokens.push_back({TokenType::Word, query.substr(start, i - start)});
        }
        else if(isDigit(ch) || (ch == '-' && isDigit(at(i + 1))))
        {
            size_t start = i++;

            while(isDigit(at(i)))
                i++;

            if(at(i) == '.' && isDigit(at(i + 1)))
            {
                i++;

                while(isDigit(at(i)))
                    i++;
            }

            // Reject 12abc and 20-06-2026 rather than guessing
            if(isWordChar(at(i)) || at(i) == '-' || at(i) == '.')
                throw runtime_error("Put quotes around values like '" +
                                    query.substr(start, i - start + 1) + "...'");

            tokens.push_back({TokenType::Number, query.substr(start, i - start)});
        }
        else if(ch == '\'')
        {
            string text;
            i++;

            while(true)
            {
                if(i >= query.size())
                    throw runtime_error("Missing closing quote");

                if(query[i] != '\'')
                    text += query[i++];
                else if(at(i + 1) == '\'')      // '' means one quote
                {
                    text += '\'';
                    i += 2;
                }
                else
                    break;
            }

            i++;
            tokens.push_back({TokenType::String, text});
        }
        else
        {
            string two = query.substr(i, 2);

            if(two == "!=" || two == "<=" || two == ">=")
            {
                tokens.push_back({TokenType::Symbol, two});
                i += 2;
            }
            else if(string("(),;*=<>").find(ch) != string::npos)
            {
                tokens.push_back({TokenType::Symbol, string(1, ch)});
                i++;
            }
            else
                throw runtime_error(string("Unexpected character '") + ch + "'");
        }
    }

    tokens.push_back({TokenType::End, "end of query"});
    return tokens;
}
