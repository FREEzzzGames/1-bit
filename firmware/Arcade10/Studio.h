#pragma once
#include "Fleet.h"
#include "Grid.h"
#include "Paddles.h"
#include "Mosaic.h"
#include "Roads.h"
#include "Jump.h"
#include "Bastion.h"
namespace arcade {
struct Studio {
    World w;
    Fleet fleet;
    Snake snake;
    Breakout bricks;
    Mosaic blocks;
    Ford ford;
    Circuit circuit;
    Duel duel;
    Jump jump;
    Traffic traffic;
    Bastion tanks;
    template<class Self,class F>
    static void visit(Self& a,F fn){
        switch(a.w.id){
          case 0:fn(a.fleet);break; case 1:fn(a.snake);break;
          case 2:fn(a.bricks);break; case 3:fn(a.blocks);break;
          case 4:fn(a.ford);break; case 5:fn(a.circuit);break;
          case 6:fn(a.duel);break; case 7:fn(a.jump);break;
          case 8:fn(a.traffic);break; case 9:fn(a.tanks);break;
        }
    }
    void reset(){visit(*this,[&](auto& game){game.start(w);});}
    void start(int id,int skill,uint32_t seed,bool demo=false){
        static constexpr World initial{};w=initial;w.id=id;w.skill=skill;w.rng.state=seed?seed:42037;
        w.demo=demo;reset();
    }
    void resume(){
        if(w.event==Advance){
            ++w.level;w.age=0;w.shield=0;
            if(w.id!=3)w.lives=low(3,w.lives+1);
            reset();
        }else if(w.event==Crash)visit(*this,[&](auto& game){game.revive(w);});
        w.event=Running;w.eventTime=0;
    }
    Input pilot()const{Input in;if(w.event!=Running)return in;visit(*this,[&](auto& game){in=game.pilot(w);});return in;}
    void tick(Input in){
        w.effects();
        if(w.event!=Running){
            ++w.eventTime;
            if(w.event==Out)return;
            if(w.eventTime==8&&w.event==Advance)w.sound(Chime,1100);
            if(w.eventTime>=(w.demo?26:66))resume();
            return;
        }
        ++w.age;++w.t;
        if(w.shield>0)--w.shield;
        visit(*this,[&](auto& game){game.step(w,in);});
    }
    void paint(Screen& b)const{
        visit(*this,[&](auto& game){game.draw(b,w);});w.drawFX(b);
    }
};
} // namespace arcade
