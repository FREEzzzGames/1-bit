#pragma once
#include "Simulation.h"
#include "Sprites.h"
#include "Terrain.h"

namespace tide {
static_assert(sizeof(terrain)==landH*landW*2,"map needs regeneration");
struct View: SpriteSheet {
    int camX=0,camY=0;
    int xAt(Point p) const { return int(p.x)-camX+120; }
    int yAt(Point p) const { return int(p.y)-camY+68; }
    void map(const Match &g,int x,int y,int w,int h,bool detail) {
        auto mx=[&](Point p){return x+w/2+int(p.x*(w-6)/840);};
        auto my=[&](Point p){return y+h/2+int(p.y*(h-5)/322);};
        box(x,y,w,h,0x081d28);
        int half=w/2+x;
        box(half-w/27,y,w/14,h,0x124766);
        for (int l=0;l<3;++l) {
            int v=my(lanePoint(l,0));
            int a=mx(lanePoint(l,-270));
            int b=mx(lanePoint(l,270));
            line(a,v,b,v,0x597781);
            line(mx(base(0)),y+h/2,a,v,0x597781);
            line(mx(base(1)),y+h/2,b,v,0x597781);
        }
        frame(x,y,w,h,0x476177);
        for (int k=capacity-1;k>=0;--k) {
            const auto &a=g.u[k];
            if (!a.alive()) continue;
            int px=mx(a.p),py=my(a.p);
            Color c=teamColor(a.side);
            if (a.wild() || a.kind==Titan)
                gem(px,py,detail?4:2,detail?4:2,k==shell?lime:k==crown?lilac:amber);
            else if (k>=army) {
                if (detail) dot(px,py,c);
            } else if (a.building()) {
                int r=detail?2:1;
                box(px-r,py-r,2*r,2*r,c);
                if (a.kind==Core) frame(px-r-1,py-r-1,2*r+2,2*r+2,c);
            } else {
                disc(px,py,detail?4:2,ink);
                disc(px,py,detail?3:1,k==g.me?paper:c);
                if (detail) dot(px,py,ink);
            }
        }
        auto p=g.u[g.me].p;
        if (g.u[g.me].alive()) {
            int r=detail?5:2;
            frame(mx(p)-r,my(p)-r,2*r+1,2*r+1,amber);
            dot(mx(p),my(p),paper);
        }
    }
    void ground(const Match &g) {
        const Unit &player=g.u[g.me];
        camX=bound(int(player.p.x),-332,332);
        camY=bound(int(player.p.y),-135,135);
        for (int y=0;y<135;++y)
            memcpy(pix[y],terrain[y+camY+landH/2-68]+camX+landW/2-120,480);
        int t=g.time;
        if (abs(camX)<158) {
            for (int k=0;k<76;++k) {
                int px=(k*53)%57-28;
                int py=(k*31+t/2)%370-185;
                if (abs(py)<18 || abs(abs(py)-132)<18) continue;
                if (abs(abs(py)-66)<24 && abs(px)<25) continue;
                span(xAt({float(px),0}),yAt({0,float(py)}),2+k%4,k%3?0x348e9b:0x5ba9ad);
            }
            for (int pit=shell;pit<=crown;++pit) if (!g.u[pit].alive()) {
                int y=yAt({0,pit==crown?-66.f:66.f});
                int x=xAt({0,0});
                center(x,y-9,pit==crown?"ЛОРД":"ЧЕРЕП.",pit==crown?lilac:lime);
                if (x>0) label(-x,y+3,paper,"%d",(g.u[pit].nextSpawn-t+hz-1)/hz);
            }
        }
        for (int i=towers;i<shell;++i) {
            const auto &a=g.u[i];
            int x=xAt(a.p),y=yAt(a.p);
            if (!a.alive()) {
                gem(x,y,11,5,0x192331);
                box(x-6,y-4,4,5,0x566373);
                box(x+1,y-2,5,4,0x777e81);
                box(x+5,y-6,3,5,0x353c50);
            } else if (a.side && near(a.p,player.p,a.range+48)) {
                ring(x,y,a.range,a.aggro==g.me?coral:g.covered(i)?0x72bab6:0xd6745a,true);
            }
        }
        for (auto &z:g.zones) if (z.life && z.kind!=Barrage) {
            int x=xAt(z.p),y=yAt(z.p);
            Color c=g.u[z.owner].side?coral:g.h[z.owner].type().hue;
            ring(x,y,z.radius,c,true);
            for (int j=0;j<20;++j) {
                int px=(j*31+t/2)%(2*z.radius)-z.radius;
                int py=(j*119-t%400+400)%(2*z.radius)-z.radius;
                if (px*px+py*py<z.radius*z.radius) span(x+px,y+py,2,c);
            }
            if (z.kind==Trap || z.kind==Eruption) gem(x,y,5,4,c);
        }
    }
    void piece(const Match &g,int i) {
        const Unit &a=g.u[i];
        if (!a.alive()) return;
        int x=xAt(a.p),y=yAt(a.p);
        if (x<-26 || x>=266 || y<-10 || y>=159) return;
        Color c=teamColor(a.side);
        int bar=14,width=9;
        bool player=i==g.me;
        int tick=g.time;
        if (i<6) {
            const auto &s=g.h[i];
            bar=24;
            width=player?26:20;
            if (player) {
                c=lime;
                ring(x,y-4,11,amber,true);
                gem(x,y+5,4,3,amber);
            }
            shadow(x,y,8);
            int stride=a.stun?0:((tick/4+i)%3);
            hero(x,y,s.hero,a.facing,stride,a.swing,a.flash>1);
            if (s.barrier>0 || s.guard)
                ring(x,y-9,13,s.guard?amber:cyan,true);
            if (s.rage || s.haste) {
                for (int n=0;n<3;++n) span(x-7*a.facing-2,y-2-n*3,5,s.rage?coral:cyan);
            }
            if (s.recall) ring(x,y-6,6+s.recall/5,cyan);
        } else if (a.building()) {
            width=30;
            bar=35;
            turret(x,y,a.side,a.kind==Core,g.open(i),tick);
        } else if (a.wild() || a.kind==Titan) {
            bool lord=a.kind!=Turtle;
            width=34;
            bar=lord?34:24;
            if (a.wild()) c=lord?lilac:lime;
            beast(x,y,lord,a.flash?paper:c,(tick/7)%2);
        } else {
            soldier(x,y,a.kind,a.flash?paper:c,a.facing,(tick/5+i)%2);
        }
        if (i<army || a.hp<a.maxHp || a.kind==Titan) {
            int bx=x-width/2, by=y-bar;
            box(bx-1,by-1,width+2,4,ink);
            meter(bx,by,width,2,a.hp,a.maxHp,c);
            if (i<6 && g.h[i].barrier) span(bx,by-1,smaller(width,g.h[i].barrier*width/a.maxHp),paper);
            if (i<6 && (a.stun || a.root || a.slow || a.dotTimer)) {
                Color effect=a.stun?amber:a.root?cyan:a.slow?lilac:coral;
                gem(bx-4,by,2,2,effect);
            }
        }
        if (i==g.lock) {
            int yy=y-bar-4;
            gem(x,yy-2,4,3,ink);
            line(x-3,yy-3,x,yy,amber);
            line(x,yy,x+3,yy-3,amber);
            ring(x,y-7,14,amber,true);
        }
    }
    void effects(const Match &g) {
        for (auto &m:g.shots) if (m.left) {
            int x=xAt(m.p),y=yAt(m.p);
            Color c=g.h[m.owner].type().hue;
            line(x,y,x-int(m.v.x)*2,y-int(m.v.y)*2,c);
            disc(x,y,m.radius>=10?4:3,c);
            disc(x,y,1,paper);
        }
        for (auto &f:g.effects) if (f.life) {
            int x=xAt(f.a),y=yAt(f.a)-6,step=f.total-f.life;
            if (x<-130 || x>370 || y<-125 || y>260) continue;
            Color color=blend(f.color,ink,step*120/f.total);
            switch(f.kind) {
            case Bolt: {
                int bx=xAt(f.b),by=yAt(f.b)-6;
                int px=x+(bx-x)*(step+1)/f.total;
                int py=y+(by-y)*(step+1)/f.total;
                line(px,py,(px+x)/2,(py+y)/2,color);
                disc(px,py,1,paper);
                break;
            }
            case Pulse: ring(x,y+4,1+f.amount*(step+1)/f.total,color,step>5); break;
            case Slash: {
                int px=xAt(f.b),py=yAt(f.b)-6;
                line(px-6+step,py+5,px+4,py-6+step,color);
                break;
            }
            case Heal: case Hit:
                y-=25+step;
                x+=f.color==coral?-9:9;
                if (x>6 && x<234 && y>11 && y<108) {
                    label(-x,y+1,ink,"%d",f.amount);
                    label(-x,y,f.color,"%d",f.amount);
                }
                break;
            case Fall:
                for (int n:{-1,1}) for (int k:{-1,1})
                    box(x+n*f.amount*step/14,y+k*step,2,2,color);
                break;
            case Blip:
                ring(x,y+2,3*f.amount+step,color,true);
                break;
            }
        }
    }
    void hud(const Match &g) {
        int now=g.time/hz;
        const auto &s=g.h[g.me];
        auto &a=g.u[g.me];
        box(0,0,240,12,ink);
        span(0,11,240,edge);
        label(3,2,cyan,"%02d",g.score[0]%100);
        text(16,2,"/",dim);
        label(23,2,coral,"%02d",g.score[1]%100);
        label(44,2,paper,"%02d:%02d",(now/60)%100,now%60);
        for (int id=shell;id<=crown;++id) {
            int x=id==shell?84:126;
            Color c=id==shell?lime:lilac;
            text(x,2,id==shell?"Ч":"Л",c);
            if (g.u[id].alive()) text(x+9,2,"БОЙ",c);
            else label(x+9,2,dim,"%d",(g.u[id].nextSpawn-g.time+hz-1)/hz);
        }
        label(173,2,s.gold>=180 && s.bought<6?amber:dim,"E %d",s.gold);
        text(228,2,"P",dim);
        map(g,3,15,53,28,false);
        box(0,116,240,19,ink);
        span(0,116,240,edge);
        label(3,119,amber,"%02d",s.level);
        meter(19,119,77,5,a.hp,a.maxHp,lime);
        if (s.barrier>0) meter(19,124,77,2,s.barrier,a.maxHp,cyan);
        meter(19,127,77,2,s.xp,s.threshold(),lilac);
        if (a.stun || a.root || a.slow) {
            text(21,119,a.stun?"СТАН":a.root?"ОКОВЫ":"ХОЛОД",ink);
        }
        for (int j=0;j<3;++j) {
            int x=103+46*j;
            bool locked=j==2 && s.level<4;
            Color c=locked?dim:(j==2?amber:j==0?cyan:lime);
            box(x,119,42,13,navy);
            box(x,119,11,13,c);
            label(x+3,122,ink,"%c",'J'+j);
            if (locked) text(x+15,122,"УР4",dim);
            else if (s.cd[j]) {
                label(x+18,121,paper,"%d",(s.cd[j]+hz-1)/hz);
                meter(x+12,130,29,2,s.cooldown(j)-s.cd[j],s.cooldown(j),c);
            } else {
                gem(x+26,125,7,5,blend(c,ink,120));
                gem(x+26,125,4,4,c);
                dot(x+26,125,paper);
            }
        }
        if (!a.alive()) {
            box(67,50,106,26,ink);
            center(120,54,"ВОЗРОЖДЕНИЕ",coral);
            label(-120,65,paper,"%d С",(a.nextSpawn-g.time+hz-1)/hz);
        } else if (s.recall) {
            box(86,97,68,16,ink);
            center(120,99,"НА БАЗУ",cyan);
            meter(90,109,60,2,sec(3)-s.recall,sec(3),cyan);
        } else if (g.textTime) {
            int w=length(g.banner)*6+8;
            box(142-w/2,14,w,11,ink);
            center(142,16,g.banner,g.noticeColor);
        }
    }
    void field(const Match &g) {
        ground(g);
        for (int i=towers;i<army;++i) piece(g,i);
        for (int i=army;i<capacity;++i) piece(g,i);
        for (int i=0;i<6;++i) if (i!=g.me) piece(g,i);
        piece(g,g.me);
        effects(g);
        hud(g);
    }
};
}

