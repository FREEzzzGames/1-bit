// Host capture of the game render loop. Redirect stdout to ffmpeg.
#include "Game.h"
using namespace gen;
static Game game;
void show(int frames){
 for(int i=0;i<frames;i++){
  game.update(40);game.draw();
  fwrite(&game.pix,1,sizeof(game.pix),stdout);
 }
}
void keys(const char*s){for(;*s;s++)game.key(*s);}
int main(){
 game.sdOK=true;
 show(36);game.start(11);show(58);
 keys("r");show(33);keys("r");show(46);
 // Jump to a later date using the same simulation as offline catch-up.
 game.prepareSkip(128);while(game.remaining)game.stepSkip();
 show(33);keys("\n\n");game.focusOn(game.chosen());game.save.zoom=2;
 show(79);keys("\n");show(35);keys("\n");show(32);
 keys("\b\bm");show(51);keys("mh");show(33);keys("h");
 keys("nn");show(54);keys("g");show(23);keys("dzzz");show(25);
 keys("\n");show(15);keys(" ");show(102);
 keys("q");show(28);keys("q");show(40);
}
