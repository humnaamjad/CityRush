#ifndef CSVVALUES_H
#define CSVVALUES_H

#include <string>
#include <stdexcept>
#include <cmath>
using namespace std;

inline void checkNumberEnd(const string& value, size_t end)
{
    if(value.find_first_not_of(" \t\r", end) != string::npos)
        throw invalid_argument("Invalid number");
}

inline int readInt(const string& value)
{
    size_t end;
    int number = stoi(value, &end);
    checkNumberEnd(value, end);
    return number;
}

inline long long readID(const string& value)
{
    size_t end;
    long long number = stoll(value, &end);
    checkNumberEnd(value, end);
    return number;
}

inline double readNumber(const string& value)
{
    size_t end;
    double number = stod(value, &end);
    checkNumberEnd(value, end);
    if(!isfinite(number))
        throw invalid_argument("Invalid number");
    return number;
}

#endif
