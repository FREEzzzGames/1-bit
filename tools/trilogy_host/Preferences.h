#pragma once
#include <vector>
#include <map>
#include <string>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
class Preferences{
 std::string ns;
 inline static std::map<std::string,std::vector<uint8_t>> data;
 std::vector<uint8_t>& item(const char* k){return data[ns+"/"+k];}
public:bool begin(const char* n,bool){ns=n;return true;}size_t getBytesLength(const char* k){return item(k).size();}
size_t putBytes(const char* k,const void* p,size_t n){const uint8_t*a=(const uint8_t*)p;item(k).assign(a,a+n);return n;}
size_t getBytes(const char* k,void*p,size_t n){auto &v=item(k);if(n>v.size())return 0;memcpy(p,v.data(),n);return n;}
};
