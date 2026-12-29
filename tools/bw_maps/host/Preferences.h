#pragma once
#include <map>
#include <string>
#include <stdint.h>
class Preferences{std::map<std::string,int>v;public:bool begin(const char*,bool){return true;}bool getBool(const char*k,bool d){return v.count(k)?bool(v[k]):d;}uint8_t getUChar(const char*k,uint8_t d){return v.count(k)?v[k]:d;}int32_t getInt(const char*k,int32_t d){return v.count(k)?v[k]:d;}void putBool(const char*k,bool a){v[k]=a;}void putUChar(const char*k,uint8_t a){v[k]=a;}void putInt(const char*k,int32_t a){v[k]=a;}};
