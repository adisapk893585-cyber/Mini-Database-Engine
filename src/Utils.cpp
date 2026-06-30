#include "Utils.h"

string Utils::trim(string str)
{
    while(!str.empty() && isspace(str.front()))
        str.erase(str.begin());

    while(!str.empty() && isspace(str.back()))
        str.pop_back();

    return str;
}