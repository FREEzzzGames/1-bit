// Raw 135 x 240 RGB565 stream of real game frames for ffmpeg, at 25 fps.
#include "App.h"
static aq::App sim;
void keys(const char*s){for(;*s;s++)sim.key(*s);}
void show(int frames){
 for(int i=0;i<frames;i++){
  sim.update(40);sim.draw();
  fwrite(&sim.pix,1,sizeof sim.pix,stdout);
 }
}
int main(){
 sim.begin();sim.dest=0;
 show(70);keys("ddd ");show(130);
 keys("g");show(20);keys("ddd");show(22);keys("\n");show(17);
 for(int j=0;j<12;j++){keys("dz");show(2);}
 keys("x\n");show(40);keys("2");show(100);
 keys("3");show(85);keys("1");show(50);
 keys("fddd");show(28);keys("\n");show(74);
 keys("l");show(41);keys("l");show(47);
}
