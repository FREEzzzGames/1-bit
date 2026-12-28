#pragma once
#include <vector>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
class Preferences{
 std::vector<uint8_t> data;
public:bool begin(const char*,bool){return true;}size_t getBytesLength(const char*){return data.size();}
size_t putBytes(const char*,const void* p,size_t n){const uint8_t*a=(const uint8_t*)p;data.assign(a,a+n);return n;}
size_t getBytes(const char*,void*p,size_t n){if(n>data.size())return 0;memcpy(p,data.data(),n);return n;}
};
