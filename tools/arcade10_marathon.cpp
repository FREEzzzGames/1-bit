#include "../firmware/Arcade10/Arcade.h"
#include "arcade10_monitor.h"
#include <cassert>
#include <cstdio>
using namespace arcade;
static Arcade g;
static Monitor m;
static Screen back;
static int ticks=0,frames=0;
void run(Input in){
    ++ticks;g.tick(in);
    if(!(ticks%60)){g.render(back);++frames;}
    m.render(g.s,nullptr);
}
int main(){
    for(int k=0;k<3;k++){
        g.settings.param[Skill]=k;g.settings.param[Soundtrack]=k+1;
        g.boot(0x60021u+k);
        int total=0,scores[10]={};
        for(int iter=0;iter<10;iter++){
            run({0,Marathon});run({0,Fire});int sum=0;
            for(int i=0;i<10;i++){
                assert(g.page==Play&&g.id==i);
                auto& w=g.scene.w;
                assert(w.t==0&&!w.demo);
                for(int t=0;t<3300&&g.page==Play;t++){
                    if(i==3&&w.event==Running&&g.scene.blocks.fall==0&&!g.scene.blocks.blink)
                        g.scene.blocks.plan();
                    run(g.scene.pilot());
                    if(t==179&&g.page==Play){
                        int frozen=w.t;
                        run({0,Info});assert(g.page==Rules);
                        for(int j=0;j<90;j++)run({});
                        run({0,Fire});assert(g.page==Play&&w.t==frozen);
                    }
                }
                assert(w.t<=roundTicks&&g.cup[i]>=0&&g.cup[i]<=1000);
                assert(i==9?g.page==Final:g.page==Between);
                assert(g.cup[i]==low(1000,int(int64_t(w.score)*1000/goals[i])));
                sum+=g.cup[i];scores[i]+=g.cup[i];
                if(i!=9)run({0,Fire});
            }
            assert(g.cupTotal==sum);
            total+=sum;
            run({0,Exit});assert(g.page==Hall);
        }
        auto& m1=g.settings.records[k][10];
        assert(m1.points==uint64_t(total)&&m1.runs==10);
        printf("PASS %s, 10 full runs, average %d. Stage means", skills[k],total/10);
        for(int i:scores){assert(i>0);printf(" %d",i/10);}
        puts("");
    }
    printf("PASS %d ticks, %d rendered frames, all 3 soundtracks\n",ticks,frames);
}
