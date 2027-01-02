#include <cstdio>
#include "App.h"
#include "pilot.h"
#include "Sound.h"
using namespace air;
static Game g;
static Audio audio;
int main(){
 FILE *v=fopen("demo.rgb","wb"),*a=fopen("demo.pcm","wb");
 auto frame=[&](int level,int n){
  int16_t pcm[800];g.draw();audio.generate(g,g.sound,pcm,800);g.sound=0;
  fwrite(g.pix,2,W*H,v);for(int j=0;j<800;j++)pcm[j]=int16_t(pcm[j]*unit(level*.37f)*unit(n*.37f));
  fwrite(pcm,2,800,a);
 };
 for(int s=0;s<8;s++){
  int times[]={55,86,118,32,104,61,142,100};
  int jobs0[]={0,0,6,6,0,4,5,3};
  int lights[]={0,0,0,0,1,1,0,2};
  int skip[]={0,195,186,289,290,0,0,1550};
  g=Game{};Pilot pilot;g.log.mission=jobs0[s];g.log.plane=g.job().plane;g.log.light=lights[s];g.log.cam=s==4;
  if(s>0)g.start();else g.age=30;
  if(s==4)g.log.plane=5;
  for(int n=-skip[s];n<times[s]*2;n++){
   Input in={};
   if((s==2||s==3||s==5||s==6||s==7)&&g.page==AIR)in=pilot.decide(g);
   if(s==3&&n==0)in.tap=Input::mask('m');
   if(s==1){
    if(n==3)in.tap=Input::mask('t');
    if(n>44&&n<69)in.held=Input::mask('a');
    if(n>110&&n<132)in.held=Input::mask('d');
   }
   if(s==4){
    if(n>40&&n<78)in.held=Input::mask('a');
    if(n>106&&n<136)in.held=Input::mask('d');
   }
   g.tick(in);
   if(n>=0&&n%2==0)frame(n/2,times[s]-n/2-1);
  }
  printf("Scene %d, screen %d   %s\n",s,int(g.page),g.f.reason);
 }
 fclose(v);fclose(a);
}
