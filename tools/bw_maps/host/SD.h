#pragma once
#include <cstdio>
#include <memory>
#include <string>
#include <filesystem>
#include <stdint.h>
#include "SPI.h"
#define FILE_READ "rb"
#define FILE_WRITE "wb"
class File {
 std::shared_ptr<FILE> f;
public:
 File()=default;
 explicit File(const std::string&p,const char* mode){FILE*g=fopen(p.c_str(),mode);if(g)f=std::shared_ptr<FILE>(g,[](FILE*v){fclose(v);});}
 explicit operator bool()const{return bool(f);}
 bool isDirectory()const{return false;}
 size_t size(){if(!f)return 0;auto p=ftell(f.get());fseek(f.get(),0,SEEK_END);auto n=ftell(f.get());fseek(f.get(),p,SEEK_SET);return n;}
 bool seek(uint32_t p){return f&&fseek(f.get(),p,SEEK_SET)==0;}
 size_t read(uint8_t*p,size_t n){return f?fread(p,1,n,f.get()):0;}
 size_t write(const uint8_t*p,size_t n){return f?fwrite(p,1,n,f.get()):0;}
 void close(){f.reset();}
};
struct SDClass {
 std::string root;
 bool begin(int,SPIClass&,uint32_t,const char*,uint8_t,bool){return !root.empty();}
 File open(const char*p,const char*mode){return File(root+p,mode);}
 bool remove(const char*p){return std::filesystem::remove(root+p);}
};
inline SDClass SD;
