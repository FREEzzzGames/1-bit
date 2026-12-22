#include <cassert>
#include "../firmware/CueClub/Arcade.h"
using namespace cue;
static Arcade a;
static Screen tall,land;
void check(){
    land.wide=true;
    a.render(tall,{});a.render(land,{});
    int dots=0;
    for(int y=0;y<240;y++)for(int x=0;x<135;x++){
        auto p=tall.pix[y*135+x];
        assert(p==land.pix[(134-x)*240+y]);dots+=p!=0;
    }
    assert(dots>100);
}
void controls(){
    a.boot(1);
    for(int j=0;j<24;j++){
        a.id=j;a.page=Menu;check();a.start(j);check();
        auto& w=a.game.w;
        for(int k=0;k<w.n;k++)assert(w.active(k)&&w.clear(w.ball[k].p,k));
        a.page=Guide;for(int page=0;page<3;page++){a.helpPage=page;check();}
    }
    a.settings.format=Practice;a.start(0);
    float v=a.angle;Input in;in.twist=50;
    for(int i=0;i<60;i++)a.tick(in);
    assert(fabsf(a.angle-v)>.24f);
    in.tap=Lock;a.tick(in);v=a.angle;in.tap=0;a.tick(in);assert(a.angle==v);
    in.held=Right|Down;a.tick(in);assert(a.angle>v);
    v=a.angle;in.held=Fire;
    for(int i=0;i<110;++i)a.tick(in);
    assert(a.angle==v&&a.power>.5f);
    a.tick({});assert(a.game.w.moving);
    for(int i=0;i<550;i++)a.tick({});
    assert(!a.game.w.moving);in={};in.tap=Undo;a.tick(in);assert(a.game.w.live()==16);
    a.settings.format=Robot;
    puts("PASS table layouts, both display buffers, gyro, fine aim, lock, charge, release, undo");
}
int main(){
    controls();a.boot(345);
    int completed=0;
    for(int id=0;id<24;id++){
        a.start(id);int n=0,fouls=0;
        auto& g=a.game;
        for(;n<230&&!g.finished();n++){
            g.hand=Fixed;
            if((g.w.mode==Bumper||g.w.mode==FreePyr)&&n%3==0)g.changeCue();
            a.plans.build(g);assert(a.plans.size>0);
            a.bot.start(g,a.plans,1);a.thinking=a.power=0;
            while(!g.w.moving){a.playBot();assert(a.thinking<300);}
            while(!g.w.tick()){}
            g.judge();fouls+=g.foul;
            if(!g.finished())assert(g.w.active(g.w.cueId));
            for(int j=0;j<g.w.n;j++)if(g.w.active(j)){
                auto p=g.w.ball[j].p;
                assert(isfinite(p.x+p.y)&&g.w.bounded(p*.999f));
            }
        }
        printf("%2d %s shots %d fouls %d score %d/%d\n",id,book[id].code,n,fouls,g.score[0],g.score[1]);
        if(g.finished())++completed;
        a.page=End;check();
    }
    assert(completed==24);printf("PASS %d complete games\n",completed);
}
