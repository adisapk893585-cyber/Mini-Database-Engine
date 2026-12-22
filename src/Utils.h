#ifndef UTILS_H
#define UTILS_H

#include <string>

class Utils
{
public:
    static std::string toUpper(std::string str);

    // True for integers and decimals such as 42, -7 and 3.5
    static bool isNumber(const std::string& str);

    // Returns a negative number, zero or a positive number, like strcmp.
    // Numbers compare by value and come before text. Works on the digits
    // directly, so it cannot overflow however long the number is.
    static int compareValues(const std::string& a, const std::string& b);
};

#endif
