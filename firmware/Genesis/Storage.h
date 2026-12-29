#pragma once
#include "Game.h"
namespace gen {
struct Stamp {
 uint32_t magic,version,bytes,sequence,epoch,archived,crc;
};
inline uint32_t crc32(uint32_t state,const void*data,size_t size){
 auto p=static_cast<const uint8_t*>(data);
 while(size--){
  state^=*p++;
  for(int j=0;j<8;j++)state=(state>>1)^((state&1)?0xedb88320UL:0);
 }
 return state;
}
inline uint32_t checksum(const Stamp&h,const Save&s){
 return ~crc32(crc32(0xffffffff,&h,sizeof(Stamp)-4),&s,sizeof(Save));
}
inline int away(uint32_t now,uint32_t then,bool paused){
 if(paused||then<1700000000||now<=then)return 0;
 return low(1000,int((now-then)/360));
}
template<class Disk>
struct Storage {
 Disk&fs;
 uint32_t seq=0,archived=0;
 int active=-1;
 Save stage{};
 explicit Storage(Disk&disk):fs(disk){}
 void path(char*out,int slot,int index){
  snprintf(out,48,"/GENESIS/world%d%c.sav",slot+1,index?'B':'A');
 }
 bool read(const char*name,Stamp&h){
  auto f=fs.open(name,"r");
  if(!f)return false;
  bool ok=f.size()==sizeof h+sizeof stage&&f.read((uint8_t*)&h,sizeof h)==sizeof h&&
    h.magic==0x47535a46&&h.version==1&&h.bytes==sizeof stage&&
    f.read((uint8_t*)&stage,sizeof stage)==sizeof stage&&
    checksum(h,stage)==h.crc&&stage.valid()&&h.archived<=stage.world.totalNotes;
  f.close();return ok;
 }
 void load(Game&g,uint32_t now){
  active=-1;seq=0;archived=0;g.loaded=false;g.archiveOK=true;g.backup=false;g.loadError=false;
  g.changed=false;uint32_t epoch=0;int broken=0;
  if(g.sdOK)for(int j=0;j<2;j++){
   char name[48];path(name,g.opt.slot,j);
   if(!fs.exists(name))continue;
   Stamp h{};
   if(!read(name,h)){broken++;continue;}
   if(active==-1||h.sequence>seq){
    active=j;seq=h.sequence;archived=h.archived;g.save=stage;epoch=h.epoch;
   }
  }
  g.loadReq=false;
  if(active<0){g.loadError=broken>0;if(broken)g.msg("СБОЙ ОБЕИХ КОПИЙ");return;}
  g.loadDone();
  if(broken){g.backup=true;g.msg("КОПИЯ ВОССТАНОВЛЕНА");}
  int years=away(now,epoch,g.save.paused);
  if(years)g.prepareSkip(years);
  else if(now&&!epoch)g.saveReq=true;
 }
 bool log(Game&g){
  auto&w=g.w;
  if(archived==w.totalNotes)return true;
  char name[64];snprintf(name,sizeof name,"/GENESIS/%d-%08X.txt",g.opt.slot+1,unsigned(w.seed));
  auto f=fs.open(name,"a");if(!f)return false;
  if(w.totalNotes-archived>NH)archived=w.totalNotes-NH;
  char buf[192];
  bool ok=true;
  for(;archived<w.totalNotes;archived++){
   auto&r=w.history(w.totalNotes-1-archived);
   int n=snprintf(buf,sizeof buf,"%u | %u | %s | %s | %s | %u,%u\n",
    unsigned(archived+1),unsigned(r.year),r.who(),events[r.type],r.detail(),r.x,r.y);
   if(n<1||n>=int(sizeof buf)||f.write((const uint8_t*)buf,n)!=size_t(n)){ok=false;break;}
  }
  f.flush();f.close();return ok;
 }
 bool commit(Game&g,uint32_t now){
  g.saveReq=false;
  if(!g.loaded||!g.sdOK||!g.save.valid())return false;
  g.archiveOK=log(g);
  Stamp h{0x47535a46,1,sizeof(Save),seq+1,now,archived,0};
  h.crc=checksum(h,g.save);
  int index=active==0?1:0;
  char file[48];path(file,g.opt.slot,index);
  // Only the older copy is opened for writing, never the active snapshot.
  auto f=fs.open(file,"w");
  if(!f)return false;
  bool ok=f.write((const uint8_t*)&h,sizeof h)==sizeof h&&f.write((const uint8_t*)&g.save,sizeof g.save)==sizeof g.save;
  f.flush();f.close();
  Stamp test{};
  if(!ok||!read(file,test)||test.crc!=h.crc||memcmp(&stage,&g.save,sizeof stage))return false;
  active=index;seq=h.sequence;g.changed=false;g.backup=false;
  return true;
 }
};
} // namespace gen
