// Host-only asset compiler. The S3 never allocates a mesh or decodes a PNG.
// Input sheets: straight RGBA8888 for specimens and props, RGB888 for scenes.
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cassert>
#include <vector>
#include <array>
#include <string>
using namespace std;
using Byte=uint8_t;
using Buffer=vector<Byte>;
constexpr float pi=3.14159265f;
struct Shape{int w,h;float peduncle,girth;};
// Length, height, position of caudal peduncle, half breadth / length.
constexpr Shape fish[]={{45,26,.47f,.115f},{34,37,.32f,.087f},{24,11,.23f,.115f},
 {45,27,.45f,.085f},{34,29,.24f,.105f},{30,16,.39f,.075f},{36,19,.24f,.127f},
 {38,23,.23f,.108f},{40,20,.29f,.112f},{28,15,.25f,.118f},{35,20,.24f,.113f},{35,17,.24f,.111f}};
constexpr int decor[][2]={{42,47},{32,25},{20,18},{26,23},{23,20},{41,32},{47,45},{28,25},
 {39,41},{40,35},{21,20},{43,42},{32,30},{35,33},{26,22},{34,44}};
static Buffer atlasBytes;
struct Icon{size_t start;int w,h;};
static vector<Icon> sprites;
Buffer load(string path,size_t n){
 FILE*f=fopen(path.c_str(),"rb");assert(f);Buffer b(n);
 assert(fread(b.data(),1,n,f)==n&&fgetc(f)==EOF);fclose(f);return b;
}
struct Color{float r=0,g=0,b=0,a=0;};
inline float sat(float a){return clamp(a,0.f,1.f);}
inline int color565(float r,float g,float b){
 return int(sat(r)*31+.5f)*2048+int(sat(g)*63+.5f)*32+int(sat(b)*31+.5f);
}
void writePixel(Color c){
 if(c.a<.05f){atlasBytes.insert(atlasBytes.end(),{0,0,0});return;}
 float r=c.r/c.a,g=c.g/c.a,b=c.b/c.a,m=(r+g+b)/3;
 int col=color565(r+(r-m)*.08f,g+(g-m)*.08f,b+(b-m)*.08f);
 atlasBytes.insert(atlasBytes.end(),{Byte(col),Byte(col>>8),Byte(sat(c.a*1.075f)*255+.5f)});
}
Color sample(const Byte*src,int width,int height,float x,float y){
 float xx=clamp(x*width-.5f,0.f,width-1.001f),yy=clamp(y*height-.5f,0.f,height-1.001f);
 int u=int(xx),v=int(yy);float a=xx-u,b=yy-v;Color c;
 for(int i=0;i<2;i++)for(int j=0;j<2;j++){
  const Byte*p=src+4*((v+i)*width+u+j);
  float q=(j?a:1-a)*(i?b:1-b)*sat((p[3]-8.f)/240.f);
  c.r+=q*p[0]/255;c.g+=q*p[1]/255;c.b+=q*p[2]/255;c.a+=q;
 }
 return c;
}
void prop(const Byte*tex,int w,int h){
 sprites.push_back({atlasBytes.size(),w,h});
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){
  Color c;
  for(int a=0;a<4;a++)for(int b=0;b<4;b++){
   Color p=sample(tex,62,62,(i*4+a+.5f)/(4*w),(j*4+b+.5f)/(4*h));
   c.r+=p.r/16;c.g+=p.g/16;c.b+=p.b/16;c.a+=p.a/16;
  }
  writePixel(c);
 }
}
void pose(const Byte*tex,Shape s,float scale,int frame){
 const bool turning=frame>=12;
 const float phase=turning?0:pi*frame/6, yaw=turning?(frame-11)*pi/10:0;
 const float len=s.w*scale,ht=s.h*scale;
 const int w=ceil(len*(turning?cosf(yaw)+2*s.girth*sinf(yaw):1))+2,h=ceil(ht)+2;
 int pitch=w*3;
 vector<Color> cells(pitch*h*3);vector<float> zbuff(pitch*h*3,-1000);
 // A chain of vertebrae transmitting a travelling wave from the gill plate.
 // Project transverse elliptical sections with independent thin ray fins.
 int n=ceil(len*6);
 float x=len*.5f*cosf(yaw),z=len*.5f*sinf(yaw);
 for(int j=n;j>=0;j--){
  float u=float(j)/n,t=1-u,tail=sat(1-u/s.peduncle);
  float bend=(turning?.15f:.07f+.76f*t*t*t)*sin(phase-5.8f*t);
  float angle=yaw+bend,co=cosf(angle),si=sinf(angle);
  float q=sat((u-s.peduncle)/(1-s.peduncle));
  float radius=s.girth*len*sqrtf(sat(4*q*(1-q)));
  for(int i=0;i<=int(ht*6);i++){
   float v=i/(ht*6);
   Color c=sample(tex,80,54,u,v);if(c.a<.11f)continue;
   float b=(v-.5f)/(.22f+.17f*q),thickness=radius*sqrtf(sat(1-b*b));
   float fin=(1-sat(thickness/(len*.035f)))*(.25f+tail*.75f);
   float lift=fin*ht*.055f*sinf(phase*1.0f+u*5+v*3);
   int y=int((h*.5f+(v-.5f)*ht+lift)*3);if(y<0||y>=h*3)continue;
   float glow=1+.09f*cosf(phase-4*t)*tail+.10f*(.55f-v);
   c.r*=glow;c.g*=glow;c.b*=glow;
   // During yaw sample the visible sides of the snout, with depth testing.
   int sides=turning?1+int(thickness*7*si):0;
   for(int l=0;l<=sides;l++){
    float a=sides?1-2.f*l/sides:1;
    float lateral=a*thickness;
    int col=int((w*.5f+x-lateral*si)*3);
    if(col<0||col>=pitch)continue;
    int idx=col+pitch*y;float depth=z+lateral*co;
    if(depth>=zbuff[idx]){zbuff[idx]=depth;cells[idx]=c;}
   }
  }
  x-=len*co/n;z-=len*si/n;
 }
 sprites.push_back({atlasBytes.size(),w,h});
 for(int v=0;v<h;v++)for(int u=0;u<w;u++){
  Color c;
  for(int a=0;a<3;a++)for(int b=0;b<3;b++){
   Color p=cells[(v*3+a)*pitch+u*3+b];
   c.r+=p.r/9;c.g+=p.g/9;c.b+=p.b/9;c.a+=p.a/9;
  }
  writePixel(c);
 }
}
int main(){
 printf("#pragma once\n#include <stdint.h>\nnamespace aq {\nstruct Icon{uint32_t start;uint8_t w,h;};\n");
 printf("alignas(4) static const uint16_t water[3][32400]={\n");
 for(int i=0;i<3;i++){
  Buffer b=load("tools/aquarium/assets/scene"+to_string(i)+".raw",135*240*3);
  printf("{");
  for(int j=0;j<32400;j++){
   if(j%40==0)puts("");
   printf("%d,",color565(b[j*3]/255.f,b[j*3+1]/255.f,b[j*3+2]/255.f));
  }
  puts("},");
 }
 puts("};");
 for(int i=0;i<12;i++){
  Buffer b=load("tools/aquarium/assets/fish"+to_string(i/3)+".raw",3*80*54*4);
  for(float size:{.76f,1.f,1.22f})for(int p=0;p<17;p++)pose(b.data()+i%3*80*54*4,fish[i],size,p);
 }
 for(int i=0;i<16;i++){
  Buffer b=load("tools/aquarium/assets/item"+to_string(i/4)+".raw",4*62*62*4);
  for(float size:{.73f,1.f,1.34f})prop(b.data()+i%4*62*62*4,int(decor[i][0]*size+.5f),int(decor[i][1]*size+.5f));
 }
 puts("static const Icon sprites[]={");
 for(auto t:sprites)printf("{%zu,%d,%d},\n",t.start,t.w,t.h);
 puts("};\nalignas(4) static const uint8_t texels[]={");
 for(size_t j=0;j<atlasBytes.size();j++){printf("%u,",atlasBytes[j]);if(j%72==71)puts("");}
 puts("};\n}");
 fprintf(stderr,"%zu poses / icons, %zu bytes incl scenery\n",sprites.size(),atlasBytes.size()+194400);
 assert(atlasBytes.size()<2160000&&sprites.size()==660);
}
