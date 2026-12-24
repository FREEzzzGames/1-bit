#pragma once
#include <Preferences.h>
#include "Config.h"
namespace rail {
// Alternate slots. The last valid version survives an interrupted save.
struct Journal {
    Preferences nvs;
    uint32_t seq=0;
    bool ok=false;
    const char* key(unsigned n){return (n&1)?"b":"a";}
    bool read(unsigned i,Packet& p){
        return nvs.getBytesLength(key(i))==sizeof(p)&&
            nvs.getBytes(key(i),&p,sizeof(p))==sizeof(p)&&p.good();
    }
    bool open(Data& d){
        ok=nvs.begin("railpov",false);
        if(!ok)return false;
        Packet a{},b{};bool first=read(0,a),second=read(1,b);
        if(!first&&!second)return false;
        const Packet& recent=(!first||(second&&int32_t(b.serial-a.serial)>0))?b:a;
        seq=recent.serial;d=recent.data;return true;
    }
    bool save(const Data& d){
        if(!ok||!d.good())return false;
        Packet p{};p.serial=seq+1;p.data=d;p.checksum=p.sum();
        if(nvs.putBytes(key(p.serial),&p,sizeof(p))!=sizeof(p))return false;
        Packet check{};
        if(!read(p.serial,check)||check.serial!=p.serial||check.checksum!=p.checksum)return false;
        seq=p.serial;return true;
    }
};
} // namespace rail
