#include "../firmware/FlipDeck/Arcade.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <queue>

using namespace flip;
static Arcade game;
static Screen screen,rotated;
static Rng keys;
static bool savePictures=false;
static void picture(const char* type,int n,Input in={}){
    game.render(screen,in);
    rotated.wide=true;game.render(rotated,in);
    int colored=0;
    for(int y=0;y<H;++y)for(int x=0;x<W;++x){
        Ink v=screen.pix[y*W+x];
        assert(v==rotated.pix[(W-1-x)*H+y]);
        colored+=(v!=dark);
    }
    assert(colored>450);
    if(!savePictures)return;
    char path[100];snprintf(path,sizeof(path),"preview/%s%02d.ppm",type,n);
    FILE* fp=fopen(path,"wb");assert(fp);
    fprintf(fp,"P6\n%d %d\n255\n",W,H);
    for(Ink col:screen.pix){
        fputc((col>>11)*255/31,fp);
        fputc(((col>>5)&63)*255/63,fp);
        fputc((col&31)*255/31,fp);
    }
    fclose(fp);
}
static void tap(uint32_t k){game.tick({k,k});game.tick({});}
static void waitSteps(int n){while(n-->0)game.tick({});}
static void screens(){
    game.boot(321);
    for(int i=0;i<10;++i){
        game.id=i;game.colors();waitSteps(58);
        picture("menu",i);
        tap(AcceptKey);assert(game.page==Play);
        if(i<5){
            for(int j=0;j<39;j++)game.tick({Fire});
            game.tick({});
            waitSteps(77);
            if(i==0){game.pin.lit=3;game.pin.balls[0].start({72,155},{0,155});}
        }else if(i==5){
            tap(Fire);for(int j=0;j<54;j++)game.tick({Fire|Left});
        }else if(i==6){
            for(int j=0;j<13;j++){tap(j%2?Left:Right);waitSteps(23);}
        }else if(i==8){tap(Fire);waitSteps(87);}
        else waitSteps(60);
        picture("game",i);
        tap(Pause);picture("pause",i);
        tap(Help);picture("guide",i);
        tap(Help);tap(Exit);assert(game.page==Menu);
    }
}
#ifndef PREVIEW
#include "flipdeck_checks.hpp"
#endif
int main(int argc,char**){
    savePictures=argc>1;
    screens();
#ifndef PREVIEW
    checks();
#endif
    puts("PASS - all 10 games rendered and both panel layouts match.");
}
