#include "Utils.h"

#include <cctype>

using namespace std;

namespace
{

struct Number
{
    bool negative;
    string whole;      // no leading zeros
    string fraction;   // no trailing zeros
};

Number splitNumber(const string& str)
{
    Number n;
    n.negative = str[0] == '-';

    size_t start = n.negative ? 1 : 0;
    size_t dot = str.find('.');

    n.whole = str.substr(start, dot == string::npos ? string::npos : dot - start);

    if(dot != string::npos)
        n.fraction = str.substr(dot + 1);

    n.whole.erase(0, n.whole.find_first_not_of('0'));

    while(!n.fraction.empty() && n.fraction.back() == '0')
        n.fraction.pop_back();

    if(n.whole.empty() && n.fraction.empty())
        n.negative = false;     // -0 equals 0

    return n;
}

// Reads an integer of up to 18 digits, which always fits in 64 bits.
bool smallInteger(const string& str, long long& value)
{
    size_t start = (!str.empty() && str[0] == '-') ? 1 : 0;

    if(str.size() == start || str.size() - start > 18)
        return false;

    value = 0;

    for(size_t i = start; i < str.size(); i++)
    {
        if(str[i] < '0' || str[i] > '9')
            return false;

        value = value * 10 + (str[i] - '0');
    }

    if(start)
        value = -value;

    return true;
}

int compareNumbers(const Number& a, const Number& b)
{
    if(a.negative != b.negative)
        return a.negative ? -1 : 1;

    int result;

    // Without leading zeros, the longer whole part is the larger number
    if(a.whole.size() != b.whole.size())
        result = a.whole.size() < b.whole.size() ? -1 : 1;
    else if(a.whole != b.whole)
        result = a.whole.compare(b.whole);
    else
        result = a.fraction.compare(b.fraction);

    return a.negative ? -result : result;
}

}

string Utils::toUpper(string str)
{
    for(char& ch : str)
        ch = static_cast<char>(toupper(static_cast<unsigned char>(ch)));

    return str;
}

bool Utils::isNumber(const string& str)
{
    size_t i = (!str.empty() && str[0] == '-') ? 1 : 0;
    bool digitBefore = false;

    while(i < str.size() && isdigit(static_cast<unsigned char>(str[i])))
    {
        digitBefore = true;
        i++;
    }

    if(!digitBefore)
        return false;

    if(i == str.size())
        return true;

    if(str[i] != '.' || i + 1 == str.size())
        return false;

    for(i++; i < str.size(); i++)
    {
        if(!isdigit(static_cast<unsigned char>(str[i])))
            return false;
    }

    return true;
}

int Utils::compareValues(const string& a, const string& b)
{
    // Fast path: ordinary integers, compared without allocating memory
    long long x, y;

    if(smallInteger(a, x) && smallInteger(b, y))
        return x < y ? -1 : x > y ? 1 : 0;

    bool aIsNumber = isNumber(a);
    bool bIsNumber = isNumber(b);

    if(aIsNumber && bIsNumber)
        return compareNumbers(splitNumber(a), splitNumber(b));

    if(aIsNumber != bIsNumber)
        return aIsNumber ? -1 : 1;

    return a.compare(b);
}
