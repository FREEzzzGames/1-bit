#pragma once
#include "Model.h"
#include <stddef.h>
namespace aq {
inline uint32_t crc32(const void*p,size_t n){
 const uint8_t*s=(const uint8_t*)p;uint32_t c=0xffffffff;
 while(n--){c^=*s++;for(int i=0;i<8;i++)c=(c>>1)^((c&1)?0xedb88320u:0);}
 return ~c;
}
struct Record{
 uint32_t magic,version,bytes,sequence;
 State state;
 uint32_t crc;
 uint32_t checksum()const{return crc32(this,offsetof(Record,crc));}
 bool valid()const{
  return magic==0x41515541&&version==1&&bytes==sizeof(State)&&sequence!=0&&crc==checksum()&&state.valid();
 }
};
template<class Media>struct Storage{
 Media&io;
 int active[2]={-1,-1};
 int last=-1,broken=0;
 uint32_t seq=0;
 Record temp{},check{};
 explicit Storage(Media&d):io(d){}
 bool load(State&s){
  seq=0;last=-1;broken=0;
  for(int m=0;m<2;m++){
   active[m]=-1;uint32_t best=0;
   if(!io.ready(m))continue;
   for(int j=0;j<2;j++){
    if(!io.exists(m,j))continue;
    if(!io.read(m,j,temp)||!temp.valid()){broken++;continue;}
    if(temp.sequence>best){best=temp.sequence;active[m]=j;}
    if(temp.sequence>seq){seq=temp.sequence;s=temp.state;last=m;}
   }
  }
  return last>=0;
 }
 int save(const State&s){
  if(!s.valid())return -1;
  temp={};temp.magic=0x41515541;temp.version=1;temp.bytes=sizeof(State);temp.sequence=seq+1;
  temp.state=s;temp.crc=temp.checksum();
  for(int m=0;m<2;m++){
   if(!io.ready(m))continue;
   int j=active[m]==0?1:0;
   if(!io.write(m,j,temp)||!io.read(m,j,check)||!check.valid()||memcmp(&temp,&check,sizeof temp))continue;
   active[m]=j;seq=temp.sequence;last=m;return m;
  }
  return -1;
 }
};
} // namespace aq
