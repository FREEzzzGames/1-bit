#pragma once
#include "Canvas.h"
#include "Battle.h"
#include <initializer_list>
namespace tide {
struct SpriteSheet : Screen {
    void shadow(int x,int y,int r) {
        span(x-r,y,r*2+1,0x0b1621);
        span(x-r+2,y+1,r*2-3,0x10232b);
        span(x-r+2,y-1,r*2-3,0x16292f);
    }
    // One local grid for the full selection portrait and the small field animation.
    void hero(int x,int y,int id,int face,int step,int swing,bool flashing,int scale=1) {
        Color c=roster[id].hue;
        Color shine=blend(c,paper,138), mid=blend(c,0x241e47,122);
        Color dark=blend(c,0x17142f,202), steel=0x9dacc2, skin=0xffbf89;
        constexpr Color black=0x080d20;
        auto rect=[&](int a,int b,int w,int h,Color col) {
            box(x+(face==1?a:-a-w+1)*scale,y+b*scale,w*scale,h*scale,
                flashing && col!=black ? paper : col);
        };
        auto pixel=[&](int a,int b,Color col) { rect(a,b,1,1,col); };
        auto blade=[&](int a,int b,int w,int h,Color col) {
            int steps=larger(abs(w),abs(h));
            for (int j=0;j<=steps;++j) pixel(a+w*j/steps,b+h*j/steps,col);
        };
        int lift=step==1?-1:0;
        // Split boots, coat and a two-tone trailing cloak.
        rect(-4,-3+lift,4,3,black);
        rect(1,-3-lift,4,3,black);
        rect(-3,-3+lift,2,2,steel);
        rect(2,-3-lift,2,2,0x6a728c);
        y+=lift*scale;
        int tail=step?1:0;
        for (int j=0;j<7;++j) {
            rect(-4-j/2,-10+j,7,1,black);
            rect(-4-j/2,-10+j,4,1,mid);
            pixel(-4-j/2,-10+j,c);
        }
        rect(-3,-9,8,7,black);
        rect(-2,-9,6,6,dark);
        rect(-2,-8,3,3,mid);
        rect(1,-9,2,4,steel);
        rect(-2,-5,6,1,black);
        rect(1,-5,2,1,amber);
        rect(-5,-10,5,4,black);
        rect(-4,-10,4,3,mid);
        rect(-4,-10,4,1,shine);
        rect(-4,-9,2,2,c);
        // Head, rim light and variable headgear.
        rect(-4,-16,9,7,black);
        rect(-3,-17,7,7,black);
        rect(-3,-15,7,5,mid);
        rect(-2,-16,5,2,c);
        rect(-2,-16,3,1,shine);
        rect(-1,-14,5,4,skin);
        rect(-2,-14,2,4,c);
        rect(0,-13,4,2,black);
        pixel(1,-13,paper);
        pixel(3,-13,paper);
        rect(0,-10,4,1,dark);
        switch(id) {
        case Thorn:
            rect(-4,-15,9,3,0x8392a9);
            rect(-4,-13,8,1,black);
            rect(-2,-14,7,1,c);
            rect(1,-16,1,7,shine);
            rect(0,-12,4,3,0x485477);
            for (int k:{-1,1}) {
                blade(4*k,-14,k*3,-4,amber);
                rect(k*5,-17,1,3,shine);
            }
            break;
        case Rune:
            rect(-6,-17,5,3,c);
            rect(-8,-16,3,5,mid);
            rect(-9,-12+tail,2,3,c);
            blade(-6,-17,-3,3,shine);
            rect(-4,-15,3,1,amber);
            blade(0,-15,3,2,mid);
            rect(0,-11,5,2,dark);
            break;
        case Bran:
            rect(-4,-15,9,2,steel);
            rect(-3,-16,7,1,paper);
            rect(-2,-11,7,3,0xcacdd6);
            rect(-1,-10,5,3,paper);
            rect(0,-7,2,1,0x91abb3);
            pixel(1,-10,0x453747);
            rect(-5,-14,2,3,c);
            break;
        case Sai:
            blade(-3,-15,-3,-4,c);
            blade(3,-15,2,-4,c);
            rect(-2,-14,7,5,black);
            rect(0,-13,2,1,c);
            pixel(4,-13,coral);
            blade(-3,-12,4,3,mid);
            rect(-4,-16,5,1,shine);
            break;
        case Iris:
            for (int k=-3;k<=3;++k) rect(k,-18+abs(k)+((k+tail)&1),1,3,c);
            rect(-5,-15,11,1,amber);
            rect(-4,-14,3,6,0xb42b27);
            rect(-5,-11,2,4+tail,c);
            pixel(2,-15,paper);
            break;
        case Neva:
            rect(-4,-14,3,8,0xdaeaff);
            rect(-5,-10,2,5,steel);
            for (int k:{-3,0,3}) {
                rect(k,-18,1,4,shine);
                pixel(k,-18,paper);
            }
            rect(-2,-15,7,1,cyan);
            pixel(1,-14,paper);
            break;
        case Volt:
            for (int k=0;k<6;++k) rect(-4+k,-15-k/2,1,3,c);
            blade(1,-17,-5,-2,shine);
            blade(2,-16,2,-3,c);
            rect(-2,-13,7,1,0x273c60);
            rect(1,-13,4,1,amber);
            rect(-4,-13,2,3,0xe57927);
            break;
        case Aira:
            rect(-4,-14,2,7,c);
            rect(-5,-11,1,5,shine);
            rect(-1,-11,6,2,mid);
            blade(-5,-17,3,2,amber);
            blade(4,-17,-3,2,amber);
            rect(0,-19,2,3,shine);
            pixel(1,-18,paper);
            break;
        case Sola:
            rect(-4,-16,8,2,0xffd961);
            rect(-4,-14,2,5,c);
            blade(-2,-15,-6,-3,paper);
            blade(-3,-14,-4,-1,amber);
            rect(-5,-13,2,5,mid);
            pixel(1,-14,coral);
            break;
        case Moss:
            rect(-3,-15,8,6,black);
            for (int j=0;j<4;++j) rect(-4+j,-15-j,9-j*2,1,j==0?c:mid);
            rect(-4,-14,2,4,c);
            rect(0,-13,2,1,lime);
            pixel(4,-13,lime);
            rect(-1,-11,5,2,0x275443);
            break;
        case Veya:
            rect(-4,-15,9,1,coral);
            blade(-4,-15,-5,tail-1,coral);
            blade(-4,-14,-4,2,coral);
            rect(-3,-16,7,1,shine);
            rect(-3,-12,2,4,c);
            rect(-4,-9,1,4,mid);
            break;
        case Kest:
            rect(-6,-15,13,2,0x38283a);
            rect(-3,-18,7,3,0x623b36);
            rect(-3,-16,7,1,amber);
            rect(-1,-11,6,3,0x902f33);
            rect(2,-13,3,2,0x382638);
            pixel(3,-13,coral);
            break;
        }
        int reach=swing?2:0;
        rect(3,-9,3+reach,3,black);
        rect(4,-9,2+reach,2,skin);
        if (id==Thorn) {
            rect(4+reach,-12,6,9,black);
            rect(5+reach,-11,4,7,c);
            rect(6+reach,-10,3,6,dark);
            rect(7+reach,-9,1,5,shine);
            rect(6+reach,-8,3,1,shine);
        } else if (id==Bran) {
            rect(6+reach,-12,2,10,black);
            rect(6+reach,-10,1,7,amber);
            rect(5+reach,-15,7,5,black);
            rect(6+reach,-14,5,3,steel);
            rect(7+reach,-14,3,3,mid);
            pixel(8+reach,-13,cyan);
        } else if (id==Rune || id==Sai) {
            blade(5,-7,5+reach,-7+reach,paper);
            blade(6,-7,5+reach,-7+reach,c);
            rect(4,-8,4,1,amber);
            if (id==Rune) blade(-4,-6,-6,-4,shine);
            else blade(11+reach,-14+reach,-1,4,lilac);
        } else if (id<8) {
            rect(7+reach,-15,1,13,black);
            rect(7+reach,-14,1,11,amber);
            rect(6+reach,-16,3,4,mid);
            rect(7+reach,-17,1,5,c);
            rect(6+reach,-15,3,1,shine);
            pixel(7+reach,-15,paper);
            pixel(9+reach,-17+tail,c);
        } else {
            int bow=7+reach;
            blade(bow-2,-14,4,6,black);
            blade(bow+2,-8,-4,6,black);
            blade(bow-2,-14,3,6,shine);
            blade(bow+1,-8,-3,6,c);
            blade(bow-2,-14,-1-reach,6,steel);
            blade(bow-3-reach,-8,1+reach,6,steel);
            rect(4,-8,7+reach,1,paper);
            pixel(9+reach,-9,c);
            pixel(9+reach,-7,c);
        }
    }

    void turret(int x,int y,int side,bool core,bool active,int tick) {
        Color c=teamColor(side);
        Color low=blend(c,ink,156);
        shadow(x,y+5,14);
        gem(x,y+1,15,7,ink);
        gem(x,y,13,6,0x536076);
        gem(x,y-2,12,5,0xa0a8b3);
        gem(x,y-2,10,4,low);
        if (core) {
            for (int k:{-1,1}) {
                int px=x+k*11;
                box(px-2,y-15,5,17,ink);
                box(px-1,y-14,3,14,0x637687);
                gem(px,y-15,3,5,c);
                dot(px,y-17,paper);
            }
            int bob=(tick/12)%2;
            gem(x,y-13+bob,10,16,ink);
            gem(x,y-13+bob,8,14,c);
            gem(x+1,y-11+bob,6,10,low);
            gem(x-1,y-15+bob,3,8,paper);
            ring(x,y-13,17,blend(c,ink,80),true);
        } else {
            box(x-6,y-19,13,18,ink);
            box(x-5,y-18,11,16,0x51637a);
            box(x-5,y-17,4,14,0x99acb3);
            box(x-2,y-14,5,11,0x273755);
            box(x-1,y-13,3,8,c);
            box(x-7,y-20,15,5,ink);
            box(x-6,y-19,13,3,0x7394a9);
            span(x-6,y-19,13,paper);
            gem(x,y-22,5,7,ink);
            gem(x,y-22,4,6,c);
            gem(x+1,y-21,2,4,low);
            span(x-2,y-23,3,paper);
            for (int k:{-1,1}) box(x+6*k-1,y-22,3,5,c);
        }
        if (!active) {
            ring(x,y-9,15,0x97b1ca,true);
            frame(x+7,y-22,5,5,amber);
            box(x+6,y-19,7,5,amber);
            dot(x+9,y-17,ink);
        }
    }
    void beast(int x,int y,bool lord,Color c,int phase) {
        shadow(x,y+3,17);
        y+=phase;
        Color low=blend(c,ink,155);
        if (!lord) {
            for (int k:{-1,1}) for (int j:{-1,1}) {
                gem(x+10*k,y+j*6-4,6,4,ink);
                gem(x+11*k,y+6*j-5,4,3,0x64beb3);
            }
            disc(x,y-7,12,ink);
            disc(x,y-7,11,0xebb859);
            disc(x,y-7,10,0x1b7959);
            for (int k:{-1,1}) for (int j:{-1,1})
                gem(x+4*k,y+4*j-7,4,4,0x4ab976);
            gem(x,y-7,5,6,ink);
            gem(x,y-7,4,5,0xbdec78);
            gem(x,y-8,2,3,paper);
            disc(x,y+1,6,ink);
            disc(x,y+1,5,0x66ceac);
            box(x-4,y,3,2,ink); box(x+2,y,3,2,ink);
            dot(x-3,y,paper); dot(x+3,y,paper);
        } else {
            for (int k:{-1,1}) {
                for (int j=0;j<8;++j) {
                    int r=12+j;
                    int py=y-17-j;
                    line(x+k*(r-5),py,x+k*9,y+2,low);
                    line(x+k*r,py,x+k*7,y-3,j%3?c:ink);
                }
                line(x+6*k,y-14,x+12*k,y-26,paper);
                gem(x+10*k,y-5,6,7,ink);
                gem(x+10*k,y-6,5,6,c);
                gem(x+10*k,y-6,3,4,low);
            }
            gem(x,y-6,11,12,ink);
            gem(x,y-7,9,10,low);
            gem(x,y-6,4,7,c);
            gem(x,y-6,2,4,paper);
            disc(x,y-16,8,ink);
            gem(x,y-22,7,7,amber);
            gem(x,y-23,4,6,c);
            box(x-6,y-18,13,4,ink);
            for (int k:{-1,1}) {
                line(x+2*k,y-15,x+5*k,y-17,coral);
                span(x+3*k-1,y-16,2,paper);
            }
        }
    }
    void soldier(int x,int y,Kind kind,Color color,int face,int step) {
        shadow(x,y,5);
        box(x-3,y-3,2,3,ink);
        box(x+1,y-3,2,3-step,ink);
        y-=step;
        if (kind==Siege) {
            box(x-5,y-6,11,5,ink);
            box(x-4,y-5,9,3,color);
            disc(x,y-3,3,0x233349);
            dot(x,y-3,amber);
            line(x,y-7,x+7*face,y-9,paper);
            line(x,y-6,x+7*face,y-8,color);
            return;
        }
        box(x-3,y-8,7,6,ink);
        box(x-2,y-9,5,7,ink);
        box(x-2,y-8,5,2,color);
        box(x-2,y-4,5,2,blend(color,ink,60));
        dot(x+face,y-6,paper);
        if (kind==Archer) {
            line(x+3*face,y-8,x+5*face,y-5,amber);
            line(x+5*face,y-5,x+3*face,y-2,amber);
        } else line(x+3*face,y-3,x+5*face,y-9,paper);
    }
};
}

