#pragma once
#include "SPI.h"
#include <map>
#include <string>
#include <algorithm>
enum {FILE_APPEND,FILE_WRITE};
struct File {
    std::string* data;
    explicit operator bool()const{return data!=nullptr;}
    size_t size(){return data->size();}
    size_t write(const uint8_t* d,size_t n){data->append((const char*)d,n);return n;}
    void flush(){} int getWriteError(){return 0;}
    void close(){}
};
struct FakeSD {
    bool card=false;bool ready=false;
    std::map<std::string,std::string> files;
    bool begin(int pin,FakeSPI& bus,int hz){assert(pin==12&& &bus==&SPI&&hz==25000000);return ready=card;}
    bool exists(const char* p){return card&&ready&&files.count(p)!=0;}
    bool mkdir(const char* p){if(!card||!ready)return false;files[p]="";return true;}
    File open(const char* p,int kind){if(!ready||!card)return {nullptr};
        if(kind==FILE_WRITE)assert(!exists(p));
        return {&files[p]};}
    void end(){ready=false;}
} SD;
