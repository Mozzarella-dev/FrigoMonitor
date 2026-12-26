#pragma once
#include <string>
#include <cstring>
#include <cstdio>
#include <cstdint>
#include <climits>
#include <cstdlib>
#include <algorithm>
#include <ctime>
using std::min; using std::max;
#define __attribute__(x)
inline void yield(){}
inline tm* gmtime_r(const time_t*t,tm*o){gmtime_s(o,t);return o;}
struct String:std::string{ using std::string::string; String(){} String(const std::string&s):std::string(s){}
 String(int v):std::string(std::to_string(v)){} String(unsigned v):std::string(std::to_string(v)){} String(long v):std::string(std::to_string(v)){} String(unsigned long v):std::string(std::to_string(v)){}
 operator const char*()const{return c_str();} };
inline String operator+(const String&a,const String&b){return String(std::string(a)+std::string(b));}
inline String operator+(const char*a,const String&b){return String(std::string(a)+std::string(b));}
inline String operator+(const String&a,const char*b){return String(std::string(a)+b);}
