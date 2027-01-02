#pragma once
#include "Model.h"
#include <strings.h>
#include <new>
namespace mono {
#ifdef ARDUINO
constexpr char Root[]="/sd/FREEzzzSampler";
#else
constexpr char Root[]="FREEzzzSampler";
#endif
inline void fullName(char (&out)[160],const char*rel){
 snprintf(out,sizeof(out),"%s/%s",Root,rel);
}
inline FILE* openFile(const char*rel,const char*mode="rb"){
 if(!safeName(rel)||strlen(rel)>125)return nullptr;
 char path[160];fullName(path,rel);return fopen(path,mode);
}
inline bool exists(const char*rel){
 char name[160];fullName(name,rel);struct stat st{};return stat(name,&st)==0;
}
inline void makeDirs(){
 mkdir(Root,0775);
 for(auto sub:{"Samples","Projects","Recordings","Exports"}){
  char name[160];fullName(name,sub);mkdir(name,0775);
 }
}
inline int split(char* text,char**cols,int n){
 text[strcspn(text,"\r\n")]=0;int i=0;
 while(i<n){cols[i++]=text;char*next=strchr(text,'\t');if(!next)break;*next=0;text=next+1;}
 return i;
}
inline uint16_t u16(const uint8_t*b){return b[0]+(uint16_t(b[1])<<8);}
inline uint32_t u32(const uint8_t*b){return u16(b)+(uint32_t(u16(b+2))<<16);}
inline void put32(uint8_t*b,uint32_t x){for(int i=0;i<4;i++)b[i]=uint8_t(x>>(i*8));}
inline bool wavInfo(FILE*f,uint32_t&offset,uint32_t&frames){
 uint8_t h[16];bool valid=false;
 if(!f||fseek(f,0,SEEK_END))return false;
 long total=ftell(f);
 if(total<46||fseek(f,0,SEEK_SET)||fread(h,1,12,f)!=12||memcmp(h,"RIFF",4)||memcmp(h+8,"WAVE",4))return false;
 for(int k=0;k<64;++k){
  if(fread(h,1,8,f)!=8)break;
  long pos=ftell(f);uint32_t n=u32(h+4);
  if(pos<0||pos>total||n>uint32_t(total-pos))break;
  if(!memcmp(h,"fmt ",4)&&n>=16){
   if(fread(h,1,16,f)!=16)break;
   valid=u16(h)==1&&u16(h+2)==1&&u32(h+4)==Hz&&u16(h+12)==2&&u16(h+14)==16;
  }else if(!memcmp(h,"data",4)&&valid&&n>=2&&!(n&1)){
   offset=uint32_t(pos);frames=n/2;return true;
  }
  if(fseek(f,pos+n+(n&1),SEEK_SET))break;
 }
 return false;
}
inline bool readPad(Pad&p,const char*file){
 FILE*f=openFile(file);if(!f)return false;
 uint32_t off=0,n=0;bool ok=wavInfo(f,off,n);fclose(f);if(!ok)return false;
 Pad q{};copy(q.file,file);q.frames=q.hi=n;
 const char*base=strrchr(file,'/');base=base?base+1:file;
 for(int i=0;i<8&&base[i]&&base[i]!='.';i++)q.label[i]=toupper((unsigned char)base[i]);
 p=q;return true;
}
inline void builtin(Pad&p,int i){
 p=Pad{};p.internal=i+1;copy(p.label,kitName[i]);p.hi=p.frames=Hz*(i==3||i==13?10:i==4||i==15?69:42)/100;
 p.choke=(i==3||i==4)?1:0;
}
inline int kit(Session&s,int &count){
 count=0;int used=0;char line[384];char*c[18];
 FILE*f=openFile("Kits/Factory.tsv");
 if(f){
  while(fgets(line,sizeof line,f)){
   if(split(line,c,10)!=10||c[0][0]<'A'||c[0][0]>'H'||strlen(c[0])!=1||strlen(c[3])>=96||!safeName(c[3]))continue;
   int slot=atoi(c[1])-1;if(slot<0||slot>=16)continue;
   Pad&p=s.pads[(c[0][0]-'A')*16+slot];
   p=Pad{};copy(p.label,c[2]);copy(p.file,c[3]);p.gate=strcmp(c[5],"GATE")==0;
   p.loopA=bound(atoi(c[6]),0,0x3fffffff);p.loopB=bound(atoi(c[7]),0,0x3fffffff);
   p.choke=bound(atoi(c[8]),0,255);p.gain=bound(atoi(c[9]),0,512);
  }
  fclose(f);
 }
 f=openFile("Library.tsv");
 if(f){
  while(fgets(line,sizeof line,f)){
   if(split(line,c,17)!=17||!isdigit((unsigned char)c[0][0]))continue;
   int frames=atoi(c[5]);if(frames<=0||frames>0x3fffffff)continue;
   ++count;
   for(auto &p:s.pads)if(p.file[0]&&strcmp(p.file,c[4])==0){
    p.hi=p.frames=frames;p.peaks=atoi(c[15]);
   }
  }
  fclose(f);
 }
 for(int i=0;i<Slots;i++){
  Pad&p=s.pads[i];
  if(p.file[0]&&!p.frames){
   FILE*fp=openFile(p.file);uint32_t off;
   if(fp){if(wavInfo(fp,off,p.frames))p.hi=p.frames;fclose(fp);}
   if(!p.frames)p=Pad{};
  }
  if(p.filled())++used;else if(i<16)builtin(p,i);
 }
 return used;
}
// Non-destructive wave preview. Factory samples use their precomputed signed
// min/max pairs. Zoom reads small windows at actual source positions.
inline bool waveform(const Pad&p,int8_t*out,uint32_t from,uint32_t end){
 memset(out,0,240);
 if(end<=from||end>p.frames)return false;
 if(p.peaks>=0&&!from&&end==p.frames){
  FILE*f=openFile("Peaks.bin");
  if(f){
   bool ok=!fseek(f,p.peaks,SEEK_SET)&&fread(out,1,240,f)==240;
   fclose(f);if(ok)return true;
  }
 }
 if(p.internal)return false;
 FILE*f=openFile(p.file);uint32_t off,n;
 if(!f)return false;
 if(!wavInfo(f,off,n)||n<end){fclose(f);return false;}
 int16_t window[192];
 for(int i=0;i<120;i++){
  uint32_t a=from+uint64_t(end-from)*i/120,b=from+uint64_t(end-from)*(i+1)/120;
  if(fseek(f,off+a*2,SEEK_SET))break;
  size_t got=fread(window,2,bound(int(b-a),1,192),f);
  int low=0,high=0;
  for(size_t j=0;j<got;j++){if(window[j]<low)low=window[j];if(window[j]>high)high=window[j];}
  out[i*2]=low>>8;out[i*2+1]=high>>8;
 }
 fclose(f);return true;
}
struct Folder {
 char path[96]{};Entry item[6]{};int index=0,top=0,size=0;bool more=false;
 DIR*dir=nullptr;
 void closeDir(){if(dir){closedir(dir);dir=nullptr;}}
 bool next(Entry& e){
  if(!dir)return false;
  while(auto d=readdir(dir)){
   const char*s=d->d_name;int n=strlen(s);
   if(!n||s[0]=='.'||!safeName(s)||n+strlen(path)>=96)continue;
   bool folder=d->d_type==DT_DIR;
   if(d->d_type==DT_UNKNOWN){char rel[100];snprintf(rel,sizeof rel,"%s%s",path,s);char full[160];fullName(full,rel);struct stat st{};folder=!stat(full,&st)&&S_ISDIR(st.st_mode);}
   if(!folder&&(n<5||strcasecmp(s+n-4,".wav")))continue;
   if(folder&&n+strlen(path)>=95)continue;
   copy(e.name,s);e.dir=folder;return true;
  }
  closeDir();return false;
 }
 void load(int start=0){
  closeDir();char name[160];fullName(name,path);
  name[strlen(name)-1]=0;dir=opendir(name);
  top=start;index=start;size=0;Entry skip;
  for(int i=0;i<start;i++)if(!next(skip))break;
  while(size<6&&next(item[size]))++size;
  if(!size&&start)load(0);
 }
 void move(int delta){
  if(!size)return;
  int i=index+delta;
  if(i<0)return;
  if(i<top){load(top-6);index=top+size-1;}
  else if(i>=top+size){
   Entry first;if(!next(first))return;
   top+=size;item[0]=first;size=1;index=top;
   while(size<6&&next(item[size]))++size;
  }else index=i;
 }
 void up(){
  if(!*path)return;
  path[strlen(path)-1]=0;auto s=strrchr(path,'/');if(s)s[1]=0;else path[0]=0;load();
 }
 bool pick(char(&out)[96]){
  if(!size)return false;
  Entry&e=item[index-top];copy(out,path);strcat(out,e.name);
  if(e.dir){strcat(out,"/");copy(path,out);load();return false;}
  return true;
 }
};
struct Writer {
 FILE*f=nullptr;uint32_t frames=0;char rel[64]{};bool error=false;
 bool header(){
  uint8_t h[44]={'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,1,0};
  put32(h+4,36+frames*2);put32(h+24,Hz);put32(h+28,2*Hz);
  h[32]=2;h[34]=16;memcpy(h+36,"data",4);put32(h+40,frames*2);
  return fseek(f,0,SEEK_SET)==0&&fwrite(h,1,44,f)==44;
 }
 bool begin(bool mic,bool song=false){
  if(f)return false;
  frames=0;error=false;
  for(int i=1;i<=9999;i++){
   snprintf(rel,sizeof rel,"%s/%s%04d.wav",mic?"Recordings":"Exports",mic?"MIC":song?"SONG":"LOOP",i);
   if(exists(rel))continue;
   f=openFile(rel,"wb");if(!f)return false;
   if(header())return true;
   finish(false);return false;
  }
  return false;
 }
 bool append(const int16_t*pcm,int n){
  if(!f||error||n<=0)return false;
  if(fwrite(pcm,2,n,f)!=size_t(n)){error=true;return false;}
  frames+=n;return true;
 }
 bool finish(bool keep=true){
  if(!f)return false;
  bool ok=keep&&!error&&frames&&header()&&fflush(f)==0;
  if(fclose(f))ok=false;
  f=nullptr;
  if(!ok){char path[160];fullName(path,rel);remove(path);}
  return ok;
 }
};
struct FileHeader {uint32_t magic=0x314f4e4d,size=sizeof(Session),check=0;};
inline void projectName(char (&s)[48],int slot){snprintf(s,sizeof s,"Projects/MONO%02d.mno",slot);}
inline bool occupied(int slot){char s[48];projectName(s,slot);return exists(s);}
inline bool saveProject(const Session&s,int slot){
 if(!s.valid()||occupied(slot))return false;
 char path[48];projectName(path,slot);
 FILE*f=openFile(path,"wb");if(!f)return false;
 FileHeader h;h.check=hashBytes(&s,sizeof s);
 bool ok=fwrite(&h,sizeof h,1,f)==1&&fwrite(&s,sizeof s,1,f)==1&&!fflush(f);
 if(fclose(f))ok=false;
 if(!ok){char full[160];fullName(full,path);remove(full);}
 return ok;
}
inline bool loadProject(Session&s,int slot){
 char path[48];projectName(path,slot);
 FILE*f=openFile(path);if(!f)return false;
 FileHeader h;
 bool ok=fread(&h,sizeof h,1,f)==1&&h.magic==0x314f4e4d&&h.size==sizeof s;
 auto*tmp=ok?new(std::nothrow) Session:nullptr;
 ok=tmp&&fread(tmp,sizeof s,1,f)==1&&hashBytes(tmp,sizeof s)==h.check&&tmp->valid();
 fclose(f);if(ok)memcpy(&s,tmp,sizeof s);
 delete tmp;return ok;
}
}

