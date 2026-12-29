#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <math.h>

namespace BW {
static constexpr uint32_t NONE=0xffffffffU, INF=0x7fffffffU, MAXX=524288, SNAP=2048;
struct Pt {int32_t x,y;};
struct Road {uint32_t off,count,meters;};
struct Idx {uint32_t off,count;};
struct Snap {int32_t x,y;uint32_t start,end;};
struct CHNode {uint32_t f,b;};
struct Arc {uint32_t head,weight,a,b;};
struct Place {int32_t x,y;uint8_t rank,pad[3];char name[52];};
struct Meta {char magic[8]; uint32_t version,nodes,f,b,roads,places,snapCount,restricted;int32_t minX,minY,maxX,maxY;char date[16];};
#pragma pack(push,1)
struct Segment {uint16_t x1,y1,x2,y2;uint8_t style;};
#pragma pack(pop)
static_assert(sizeof(Meta)==72&&sizeof(Place)==64&&sizeof(Segment)==9,"map format");
enum FileID { META,CH_NODE,CH_F,CH_B,ROAD_IDX,ROAD_BIN,SNAP_IDX,SNAP_BIN,PLACES,MAP0_IDX,MAP0_BIN,MAP1_IDX,MAP1_BIN,MAP2_IDX,MAP2_BIN,MAP3_IDX,MAP3_BIN,PLACE_IDX,PLACE_BIN,FILE_COUNT };
static const char* const filenames[FILE_COUNT]={"meta.bin","ch_nodes.bin","ch_f.bin","ch_b.bin","roads.idx","roads.bin","snap.idx","snap.bin","places.bin","map0.idx","map0.bin","map1.idx","map1.bin","map2.idx","map2.bin","map3.idx","map3.bin","place_grid.idx","place_grid.bin"};
inline Pt project(double lat,double lon){return {int32_t(lround((lon-7.)*74000.)),int32_t(lround((lat-47.)*111000.))};}
inline bool valid(Pt p){return p.x>=0&&p.x<int32_t(MAXX)&&p.y>=0&&p.y<int32_t(MAXX);}
inline uint64_t dist2(Pt a,Pt b){int64_t dx=int64_t(a.x)-b.x,dy=int64_t(a.y)-b.y;return dx*dx+dy*dy;}
inline int minI(int a,int b){return a<b?a:b;}
inline int maxI(int a,int b){return a>b?a:b;}
inline int clampI(int v,int a,int b){return minI(b,maxI(v,a));}
template<class IO,class T> bool item(IO&io,int f,uint32_t index,T&v){
 if(uint64_t(index)*sizeof(T)>0xffffffffULL-sizeof(T))return false;
 return io.readAt(f,index*sizeof(T),&v,sizeof(v));
}
template<class IO> bool validatePack(IO&io,Meta&m){
 if(!item(io,META,0,m)||memcmp(m.magic,"FZMAPS1",7)||m.version!=1||m.nodes==0||m.nodes>=0x80000000U||m.f==0||m.b==0||m.roads==0||m.places==0||m.snapCount==0)return false;
 if(m.minX<0||m.minY<0||m.maxX>=int32_t(MAXX)||m.maxY>=int32_t(MAXX)||m.minX>=m.maxX||m.minY>=m.maxY)return false;
 if(io.size(CH_NODE)!=uint64_t(m.nodes+1)*sizeof(CHNode)||io.size(CH_F)!=uint64_t(m.f)*sizeof(Arc)||io.size(CH_B)!=uint64_t(m.b)*sizeof(Arc)||io.size(ROAD_IDX)!=uint64_t(m.roads)*sizeof(Road)||io.size(SNAP_IDX)!=uint64_t(MAXX/SNAP)*(MAXX/SNAP)*sizeof(Idx)||io.size(SNAP_BIN)!=uint64_t(m.snapCount)*sizeof(Snap)||io.size(PLACES)!=uint64_t(m.places)*sizeof(Place))return false;
 for(int k=0;k<4;k++){int tile=2048<<(2*k);if(k==3)tile=65536;int n=MAXX/tile;if(io.size(MAP0_IDX+k*2)!=uint64_t(n)*n*sizeof(Idx)||io.size(MAP0_BIN+k*2)%sizeof(Segment))return false;}
 if(io.size(PLACE_IDX)!=uint64_t(MAXX/8192)*(MAXX/8192)*sizeof(Idx)||io.size(PLACE_BIN)!=uint64_t(m.places)*sizeof(Place))return false;
 CHNode last{};return item(io,CH_NODE,m.nodes,last)&&last.f==m.f&&last.b==m.b;
}
template<class IO> bool nearest(IO&io,const Meta&m,Pt p,Snap&best,uint32_t&meters){
 if(!valid(p))return false;int N=MAXX/SNAP,gx=p.x/SNAP,gy=p.y/SNAP;uint64_t d2=UINT64_MAX;bool found=false;
 // Scan successive rings, stopping only when every unseen tile is farther than the best point.
 for(int ring=0;ring<=3;ring++){
  for(int yy=gy-ring;yy<=gy+ring;yy++)for(int xx=gx-ring;xx<=gx+ring;xx++){
   if(xx<0||yy<0||xx>=N||yy>=N)continue;
   if(ring&&xx>gx-ring&&xx<gx+ring&&yy>gy-ring&&yy<gy+ring)continue;
   Idx ix{};if(!item(io,SNAP_IDX,yy*N+xx,ix)||uint64_t(ix.off)+ix.count>m.snapCount)return false;
   for(uint32_t i=0;i<ix.count;i++){Snap s;if(!item(io,SNAP_BIN,ix.off+i,s))return false;uint64_t d=dist2(p,{s.x,s.y});if(d<d2&&s.start<m.nodes&&s.end<m.nodes){d2=d;best=s;found=true;}}
  }
  int edge=minI(minI(p.x-(gx-ring)*int(SNAP),(gx+ring+1)*int(SNAP)-p.x),minI(p.y-(gy-ring)*int(SNAP),(gy+ring+1)*int(SNAP)-p.y));
  if(found&&d2<=uint64_t(edge)*edge)break;
 }
 if(!found||d2>25000000ULL)return false;meters=(uint32_t)sqrt((double)d2);return true;
}
enum RouteStatus { OK, NO_PATH, TOO_LARGE, DATA_ERROR, CANCELLED, NO_RAM };
struct RouteResult {RouteStatus status=NO_PATH;uint32_t seconds=0,meters=0,points=0,visited=0;Pt min{INT32_MAX,INT32_MAX},max{INT32_MIN,INT32_MIN};};
struct Label {uint32_t key,dist,arc;uint16_t prev,pos;};
static_assert(sizeof(Label)==16,"label size");
template<class IO,class Emit,class KeepGoing> class Solver {
 IO&io; const Meta&m;Emit&emit;KeepGoing&keep;
 Label* table=nullptr;uint16_t *heaps=nullptr;
 static constexpr uint16_t NIL=0xffff;uint32_t cap=0,mask=0,used=0,hs[2]{0,0};
 uint32_t best=INF,meet=NONE;bool error=false,limit=false,cancel=false;RouteResult res;
 Pt last{};bool hasPoint=false;uint32_t popped=0;
 uint32_t hash(uint32_t k){k^=k>>16;k*=0x7feb352d;k^=k>>15;k*=0x846ca68b;k^=k>>16;return k&mask;}
 uint16_t lookup(uint32_t k,bool insert){
  uint32_t h=hash(k);for(uint32_t i=0;i<cap;i++,h=(h+1)&mask){
   if(table[h].key==k)return (uint16_t)h;
   if(table[h].key==NONE){if(!insert)return NIL;if(used>=cap*82/100){limit=true;return NIL;}table[h]={k,INF,NONE,NIL,0};used++;return h;}
  }limit=true;return NIL;
 }
 uint16_t& heap(int side,uint32_t i){return heaps[side*cap+i];}
 uint32_t top(int side){return hs[side]?table[heap(side,1)].dist:INF;}
 void swapHeap(int side,uint32_t a,uint32_t b){uint16_t x=heap(side,a),y=heap(side,b);heap(side,a)=y;heap(side,b)=x;table[x].pos=b;table[y].pos=a;}
 void bubble(int side,uint32_t pos){while(pos>1&&table[heap(side,pos)].dist<table[heap(side,pos/2)].dist){swapHeap(side,pos,pos/2);pos/=2;}}
 void push(int side,uint16_t l){
  if(table[l].pos){bubble(side,table[l].pos);return;}
  if(hs[side]+1>=cap){limit=true;return;}uint32_t p=++hs[side];heap(side,p)=l;table[l].pos=p;bubble(side,p);
 }
 uint16_t pop(int side){
  uint16_t l=heap(side,1);table[l].pos=0;uint16_t last=heap(side,hs[side]--);
  if(hs[side]){heap(side,1)=last;table[last].pos=1;uint32_t p=1;while(p*2<=hs[side]){uint32_t c=p*2;if(c+1<=hs[side]&&table[heap(side,c+1)].dist<table[heap(side,c)].dist)c++;if(table[heap(side,p)].dist<=table[heap(side,c)].dist)break;swapHeap(side,p,c);p=c;}}
  return l;
 }
 bool range(uint32_t u,int side,uint32_t&a,uint32_t&b){CHNode p{},q{};if(u>=m.nodes||!item(io,CH_NODE,u,p)||!item(io,CH_NODE,u+1,q)){error=true;return false;}a=side?p.b:p.f;b=side?q.b:q.f;if(a>b||b>(side?m.b:m.f)){error=true;return false;}return true;}
 bool readArc(int side,uint32_t id,Arc&a){if(id>=(side?m.b:m.f)||!item(io,side?CH_B:CH_F,id,a)||a.head>=m.nodes||a.weight>=INF){error=true;return false;}return true;}
 void consider(uint32_t u,uint16_t l,int side){uint16_t r=lookup(u|(uint32_t(1-side)<<31),false);if(r!=NIL&&table[r].dist<INF&&table[l].dist<INF){uint64_t sum=uint64_t(table[r].dist)+table[l].dist;if(sum<best){best=sum;meet=u;}}}
 // Stalling is optional for correctness. Opposite-side arcs represent edges arriving
 // from a higher rank. A strictly shorter known path through one proves this label need not expand.
 bool stall(uint32_t u,uint32_t d,int side){
  uint32_t a,b;if(!range(u,1-side,a,b))return false;for(;a<b;a++){Arc x;if(!readArc(1-side,a,x))return false;uint16_t r=lookup(x.head|(uint32_t(side)<<31),false);if(r!=NIL&&uint64_t(table[r].dist)+x.weight<d)return true;}return false;
 }
 void step(int side){
  uint16_t l=pop(side);uint32_t u=table[l].key&0x7fffffffU,d=table[l].dist;
  consider(u,l,side);if(++popped%64==0&&!keep()){cancel=true;return;}
  if(d>=best||stall(u,d,side)||error)return;
  uint32_t a,b;if(!range(u,side,a,b))return;
  for(;a<b&&!limit&&!error;a++){Arc x;if(!readArc(side,a,x))return;if(x.head<=u){error=true;return;}uint64_t nd=uint64_t(d)+x.weight;if(nd>=best||nd>=INF)continue;
    auto r=lookup(x.head|(uint32_t(side)<<31),true);if(r==NIL)return;if(nd<table[r].dist){table[r].dist=nd;table[r].arc=a;table[r].prev=l;push(side,r);consider(x.head,r,side);}
  }
 }
 bool emitRoad(uint32_t id){
  if(id==NONE)return true;
  Road r;if(id>=m.roads||!item(io,ROAD_IDX,id,r)||r.count<2||uint64_t(r.off)+r.count>io.size(ROAD_BIN)/sizeof(Pt)){error=true;return false;}
  res.meters+=r.meters;
  for(uint32_t i=0;i<r.count;i++){Pt p;if(!item(io,ROAD_BIN,r.off+i,p)||!valid(p)){error=true;return false;}
   if(i==0&&hasPoint){if(last.x!=p.x||last.y!=p.y){error=true;return false;}continue;}
   res.min.x=minI(res.min.x,p.x);res.min.y=minI(res.min.y,p.y);res.max.x=maxI(res.max.x,p.x);res.max.y=maxI(res.max.y,p.y);
   if(!emit(p)){error=true;return false;}last=p;hasPoint=true;res.points++;
  }
  return true;
 }
 bool unpack(int side,uint32_t id,unsigned depth=0){
  if(depth>128){error=true;return false;}Arc a;if(!readArc(side,id,a))return false;
  if(a.b==NONE)return emitRoad(a.a);
  return unpack(1,a.a,depth+1)&&unpack(0,a.b,depth+1);
 }
 bool path(){
  uint16_t l=lookup(meet,false);if(l==NIL)return false;
  uint32_t up[1024];uint32_t count=0;
  while(table[l].prev!=NIL){if(count>=1024)return false;up[count++]=table[l].arc;l=table[l].prev;}
  while(count){if(!unpack(0,up[--count]))return false;}
  l=lookup(meet|0x80000000U,false);if(l==NIL)return false;
  while(table[l].prev!=NIL){if(!unpack(1,table[l].arc))return false;l=table[l].prev;}
  return true;
 }
public:
 Solver(IO&r,const Meta&meta,Emit&e,KeepGoing&k):io(r),m(meta),emit(e),keep(k){}
 ~Solver(){free(table);free(heaps);}
 RouteResult run(uint32_t from,uint32_t to,uint32_t capacity=8192){
  if(from>=m.nodes||to>=m.nodes||capacity<256||capacity>32768||(capacity&(capacity-1))){res.status=DATA_ERROR;return res;}
  cap=capacity;mask=cap-1;table=(Label*)malloc(cap*sizeof(Label));heaps=(uint16_t*)malloc(2*cap*sizeof(uint16_t));if(!table||!heaps){res.status=NO_RAM;return res;}memset(table,0xff,cap*sizeof(Label));
  uint16_t a=lookup(from,true),b=lookup(to|0x80000000U,true);table[a].dist=0;table[b].dist=0;push(0,a);push(1,b);consider(from,a,0);
  while(!error&&!limit&&!cancel&&(top(0)<best||top(1)<best)){
   int side=top(0)<=top(1)?0:1;step(side);
  }
  res.visited=used;if(cancel){res.status=CANCELLED;return res;}if(limit){res.status=TOO_LARGE;return res;}if(error){res.status=DATA_ERROR;return res;}
  if(meet==NONE){res.status=NO_PATH;return res;}res.seconds=best;
  res.status=path()?OK:DATA_ERROR;return res;
 }
};
}
