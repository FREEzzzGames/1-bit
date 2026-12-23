#pragma once
#include "Combat.h"

namespace rift {
// All portrait features share the same pixel coordinates as the in-game head.
inline void face(Screen& b,int x,int y,int id,int d,int z=1,Ink alt=0,bool hit=false){
    const auto& c=cast[id];
    Ink a=alt?alt:c.color,g=c.light,h=c.hair,k=hit?ice:c.skin;
    Ink l=mix(k,cream,12),s=dim(k,20),m=dim(k,12),u=dim(a,16);
    auto p=[&](int i,int j,int w,int v,Ink color){
        b.box(x+z*(d>0?i:1-i-w),y+z*j,w*z,v*z,color);
    };
    p(-5,-5,10,9,black);p(-4,-6,8,12,black);p(-2,4,6,3,black);
    p(1,-4,5,9,black);p(5,0,2,2,black);
    p(-4,-4,9,7,s);p(-3,-5,7,9,k);p(-1,-3,6,7,k);p(-2,2,6,3,s);p(0,4,4,2,k);
    p(-4,-3,3,6,s);p(-4,1,1,2,m);p(-5,0,2,2,k);p(-1,1,2,1,l);
    p(0,-3,4,1,l);p(3,0,1,2,s);p(4,0,1,2,l);p(5,1,1,1,k);
    p(0,3,5,1,m);p(2,4,2,1,l);
    p(-2,-2,3,1,m);p(-1,-1,4,2,black);p(0,0,2,1,id==3?g:ice);
    p(4,-1,2,1,black);p(4,0,1,1,m);
    auto crop=[&](){
        p(-4,-6,9,3,h);p(-5,-5,4,4,h);p(-4,-2,2,2,h);
        p(-3,-6,7,1,mix(h,ice,9));p(-2,-5,3,1,mix(h,ice,6));
    };
    switch(id){
      case 0:
        crop();p(-5,-5,2,5,m);p(-4,-7,8,1,black);p(-5,-6,9,1,h);
        p(-4,-6,8,1,dim(a,21));p(-4,1,1,2,gold);
        p(-3,2,1,2,h);p(-2,3,2,2,h);p(-1,5,5,1,h);p(1,2,3,1,h);
        p(0,-4,1,2,a);p(1,1,1,2,a);p(2,3,2,1,cream);break;
      case 1:
        crop();p(-6,-6,4,3,u);p(-7,-5,3,1,g);p(-7,-4,2,7,h);p(-8,2,2,3,u);
        p(-5,-4,2,4,a);p(-5,-2,8,1,a);p(-3,-3,5,1,g);p(3,-4,2,2,h);p(4,-3,1,2,g);
        p(-3,-1,1,5,h);p(-4,2,1,3,gold);p(2,3,3,1,cherry);break;
      case 2:
        p(-6,-5,12,10,black);p(-4,-7,9,3,black);p(-4,-6,8,3,k);
        p(-5,-4,11,3,s);p(-4,-4,9,1,l);p(-6,-2,3,6,k);
        p(-3,-2,9,1,a);p(-1,-1,7,2,g);p(1,0,2,1,ice);
        p(-3,1,8,5,m);p(0,1,5,1,k);p(-2,5,6,1,a);
        for(int i=-1;i<5;i+=2)p(i,2,1,3,i==1?g:a);
        p(-5,-3,1,1,g);p(-5,1,1,1,a);break;
      case 3:
        p(-6,-4,4,11,h);p(-5,-6,7,3,h);p(-3,-7,7,2,h);p(3,-6,2,3,h);
        p(-5,-1,2,7,dim(h,21));p(-3,-3,2,6,h);p(-2,-4,2,3,h);
        p(-1,-5,4,2,ice);p(2,-4,1,2,g);p(1,3,4,1,a);
        p(-4,3,2,2,a);p(-4,5,1,2,g);break;
      case 4:
        p(-7,-4,14,9,black);p(-5,-6,11,12,black);p(-4,-7,8,14,black);
        p(-6,-4,12,9,u);p(-5,-5,10,11,a);p(-4,-6,8,2,k);p(-4,-5,7,1,cream);
        p(-2,-4,7,9,u);p(-3,-3,9,7,black);p(-2,-2,7,5,h);
        p(-1,-2,5,4,dim(g,19));p(-1,-2,3,1,ice);p(1,-1,3,1,g);
        p(1,-3,1,7,black);p(-3,0,9,1,black);p(-6,-2,2,5,s);
        p(-6,-1,2,2,g);p(-4,4,3,1,cream);break;
      case 5:
        crop();p(-5,-4,1,8,h);p(-6,0,2,6,h);p(-5,-2,11,3,black);
        p(-3,-2,8,1,g);p(-2,-1,7,2,a);p(-1,-1,2,1,ice);p(3,0,1,1,ice);
        p(-6,-2,3,5,a);p(-5,-1,1,3,u);p(-1,1,3,1,u);
        p(1,3,3,1,cherry);p(-2,-7,4,1,a);break;
      case 6:
        crop();p(-5,-5,10,2,u);p(-6,-4,11,2,a);p(-4,-4,8,1,g);
        p(-6,-3,2,6,u);p(-4,1,2,4,h);p(-3,3,8,3,h);p(-2,5,5,3,h);
        p(-1,7,3,2,m);p(1,2,4,1,h);p(2,3,2,1,k);p(-2,3,1,3,dim(a,14));break;
      case 7:
        p(-5,-4,4,4,m);p(-6,-3,5,1,a);p(-4,-6,9,2,h);p(-3,-8,7,3,h);
        p(-5,-6,5,2,h);p(-6,-6,3,1,g);p(-4,-7,2,1,g);p(-2,-8,5,1,g);
        p(0,-6,4,2,a);p(-3,0,2,1,a);p(-4,2,2,1,ice);p(-4,3,1,1,ice);
        p(-1,1,4,1,h);p(1,4,1,1,ice);break;
      case 8:
        p(-4,-5,8,3,m);p(-5,-6,3,7,h);p(-1,-6,3,4,k);p(3,-6,2,3,h);
        p(-5,-8,1,4,k);p(-7,-7,3,1,s);p(-3,-6,3,2,h);p(-2,-8,1,3,g);
        p(4,-8,1,4,s);p(4,-7,3,1,k);p(-1,-2,2,2,s);p(-2,-1,4,1,g);p(3,-1,2,1,g);
        p(-3,1,2,5,m);p(-1,1,1,4,l);p(1,1,1,5,h);p(3,2,2,4,s);p(-2,5,2,3,h);break;
      case 9:
        p(-5,-4,10,8,h);p(-3,-6,6,11,a);p(-2,-7,3,2,ice);p(0,-5,4,3,ice);
        p(-3,-3,3,6,k);p(-5,-2,4,3,black);p(-2,-1,8,3,black);
        p(-2,0,7,1,g);p(-6,-5,2,5,a);p(-7,-7,2,4,k);p(-7,-7,1,2,ice);
        p(3,2,2,3,a);p(2,3,1,3,ice);p(0,2,2,2,h);p(-4,2,2,3,a);break;
      case 10:
        crop();p(-6,-3,11,2,a);p(-5,-3,5,1,g);p(-2,-5,2,4,u);p(2,-4,1,3,ice);
        p(-5,-1,2,4,h);p(-4,2,3,3,h);p(-5,5,3,2,h);
        p(-4,4,2,1,u);p(-5,6,2,1,g);p(-1,1,1,2,a);p(2,3,3,1,cherry);break;
      case 11:
        p(-5,-4,10,9,h);p(-4,-5,8,3,a);p(-6,-5,12,1,g);p(-6,-8,1,6,g);
        p(-5,-6,1,6,u);p(-2,-7,1,4,g);p(1,-8,2,6,g);p(2,-7,1,2,ice);
        p(5,-7,1,4,g);p(-3,-2,4,1,a);p(-2,-1,4,1,g);p(4,-1,2,1,g);
        p(-4,0,2,4,a);p(-3,3,2,3,g);p(0,1,1,4,k);p(3,1,1,4,a);p(1,4,3,2,g);break;
    }
}

// Endpoints are animated in facing-relative space. The knees and elbows are
// solved separately, so feet stay planted on windup and arms follow the strike.
struct Pose {
    V hip{0,-29},chest{0,-47},head{2,-57};
    V hands[2]={{18,-45},{7,-39}},feet[2]={{13,-3},{-13,-3}};
    float snap=0;
    bool flat=false;
    void set(const Fighter& f,int t,int action){
        float idle=sinf((t+f.id*9)*.117f),walk=sinf(f.stepTime*.24f);
        int id=f.id;
        float wide=float(f.who().span);
        feet[0].x+=wide;feet[1].x-=wide;
        hands[0].x+=wide;hands[1].y-=id==0?8:4+id%4;hands[1].x-=3;
        if(f.down||f.fall||action==3){
            float tilt=f.down||action==3?0:1;
            hip={0,-7};chest={-17,-8-tilt*7};head={-27,-8-tilt*10};
            hands[0]={-13,-4-tilt*24};hands[1]={-3,-4-tilt*7};
            feet[0]={25,-4-tilt*12};feet[1]={20,-3+tilt*6};flat=true;return;
        }
        if(action==1){
            float sway=5*sinf(.084f*t);chest={sway,-41+idle*2};head={sway+5,-49+idle*2};
            hands[0]={sway+13,-24};hands[1]={sway-10,-22};return;
        }
        if(action==2){
            chest={-3,-48};head={-1,-58};hands[0]={7,-72+idle};hands[1]={-16,-38};
            return;
        }
        if(f.duck){
            hip={-3,-14};chest={2,-27};head={6,-36};
            hands[0]={19,-27};hands[1]={11,-21};
            feet[0]={15,-3};feet[1]={-11,-3};
        }else if(f.air()){
            hip={0,-25};chest={-2,-42};head={0,-52};
            hands[0]={16,-44};hands[1]={-16,-37};feet[0]={7,-14};feet[1]={-14,-6};
        }else{
            float bob=idle*1.35f;
            if(f.walk){
                float stride=f.running?19:13;
                float w=cosf(f.stepTime*.24f)*f.walk*f.dir;
                feet[0]={walk*stride,-3-fmaxf(w,0)*9};feet[1]={-walk*stride,-3+fminf(w,0)*9};
                bob=-fabsf(walk)*3;chest.x=f.running?9:2;
                hands[1].x+=walk*9;hands[0].x-=walk*9;
                if(f.running)hands[1].x-=8;
            }else chest.x=idle+((id==2||id==8)?4:0);
            hip.y+=bob*.6f;chest.y+=bob+wide*.75f;
            head={chest.x+2,chest.y-10};hands[0].y+=bob*1.3f;hands[1].y+=bob;
        }
        if(f.stun){
            float recoil=fminf(1.f,f.stun*.1f);
            chest.x-=9*recoil;head.x-=14*recoil;head.y+=5*recoil;
            hands[0]={14,-30};hands[1]={-15,-22};return;
        }
        if(f.guarding||f.blockTime){
            chest.x-=3;head.x-=4;
            hands[0]={12,head.y-1};hands[1]={8,head.y+4};return;
        }
        Move m=f.move;if(m==Idle)return;
        int dt=f.age-f.lead(m);
        float a=bound((dt+4)*.25f,0.f,1.f)*bound(1.f-(dt-moves[m].active)*.11f,0.f,1.f);
        snap=a;
        auto aim=[&](V& v,V target){v=v+(target-v)*a;};
        if(dt<-3){chest.x-=3;hands[1].x-=9;head.x-=3;chest.y+=3;}
        if(m==Heavy||m==Straight||m==Body||m==Throw||m==Warp||m==AirJab){
            aim(chest,{9,chest.y+1});aim(head,{10,head.y+1});
            aim(hands[m==Straight?0:1],{float(f.reach()-5),-float(moves[m].height)});
            if(m==Throw)aim(hands[0],{21,-46});
        }else if(m==Launcher||m==Arc){
            aim(chest,{6,-47});aim(head,{5,-56});aim(hands[1],{21,-63});
            aim(hands[0],{10,-37});
        }else if(m==QuickKick||m==Wheel||m==Trip||m==AirKick||m==LowKick||m==Spiral){
            aim(chest,{-10,chest.y+3});aim(head,{-11,head.y+4});aim(hands[1],{-21,chest.y+16});
            aim(hands[0],{6,chest.y-1});
            aim(hip,{4,hip.y-1});aim(feet[1],{-3,-3});
            float h=-float(moves[m].height);
            if(m==Spiral)h+=sinf(dt*.7f)*13;
            aim(feet[0],{float(f.reach()-10),h});
        }else if(m==Bolt||m==Blast||m==Reversal){
            aim(chest,{4,-46});aim(head,{3,-56});
            aim(hands[0],{24,-float(moves[m].height)-3});aim(hands[1],{21,-float(moves[m].height)+4});
        }else if(m==Faultline){
            aim(hip,{3,-17});aim(chest,{13,-25});aim(head,{17,-34});
            aim(hands[0],{0,-38});aim(hands[1],{22,-5});
        }else if(m==Drive||m==Storm){
            aim(chest,{13,-36});aim(head,{18,-43});
            aim(hands[0],{23,-33});aim(hands[1],{26,-28});
            aim(feet[1],{-21,-7});aim(feet[0],{12,-7});
            if(m==Storm&&f.active())hands[(dt/3)&1]={34,-37+9*sinf(dt*.7f)};
        }
    }
};
struct Actor {
    Screen& b;int ox,oy,d;
    V pos(V p)const{return {ox+d*p.x,oy+p.y};}
    void bar(V v,int w,int h,Ink c){V p=pos(v);b.box(ir(p.x)-w/2,ir(p.y)-h/2,w,h,c);}
    void ball(V v,int r,Ink c){V p=pos(v);b.disc(ir(p.x),ir(p.y),r,c);}
    void bone(V a,V z,int r,Ink c,bool far=false){
        auto u=pos(a),v=pos(z);
        if(far)c=dim(c,23);
        b.tube(u,v,r+1,black);b.tube(u,v,r,dim(c,17));
        V off={float(d)*.7f,-1};
        b.tube(u+off,v+off,r-1,c);
        b.seg(u+off*2,(u*.29f+v*.71f)+off*2,mix(c,ice,far?4:10));
    }
    V joint(V a,V e,float radius,bool leg){
        V gap=e-a,n=gap.unit();
        float k=sqrtf(fmaxf(0.f,radius*radius-gap.len2()*.25f));
        V side=leg?V{n.y,-n.x}:V{-n.y,n.x};
        if(leg?side.x<0:side.y<0)side=side*(-1);
        return (a+e)*.5f+side*k;
    }
    void draw(const Fighter& f,int t,int action=0,bool palette=false){
        Pose p;p.set(f,t,action);
        int id=f.id;auto& c=f.who();
        Ink a=palette?mix(c.light,ice,10):c.color,g=palette?c.color:c.light;
        Ink skin=c.skin,suit=mix(rgb(41,36,52),a,7);
        bool tank=id==2||id==4||id==8||id==11,light=id==1||id==3||id==5||id==7||id==10;
        bool bare=id==0||id==6||id==7;
        if(f.flash>=4){skin=ice;a=cream;suit=fog;}
        int r=tank?5:light?3:4;
        V h=p.hip,s=p.chest;
        if(id==1||id==3||id==6||id==10||id==11){
            V n=s+V{-5,-3},m=n+V{-9,8},end=m+V{-8-3*sinf(t*.14f),13+5*sinf(t*.21f)};
            if(id==11||id==3){end.y+=13;end.x+=4;}
            Ink cloth=id==3||id==10?c.hair:a;
            if(id==10){bone(n,m,2,cloth,true);bone(m,end,1,cloth,true);}
            else {
                for(int j=0;j<=32;j++){
                    float v=j/32.f;V w=n*(1-v)+end*v;
                    w.x+=2*sinf(6*v+t*.13f);
                    int width=(id==11||id==3)?9+int(10*v):7-int(4*v);
                    bar(w,width,2,dim(cloth,16));bar(w+V{-1,0},width-3,2,dim(cloth,23));bar(w+V{-width*.5f,0},1,2,cloth);
                }
            }
            if(id==10){ball(m,2,gold);ball(end,2,gold);}
        }
        auto leg=[&](int i){
            V v=h+V{i?-3.f:3.f,0},z=p.feet[i],k=joint(v,z,p.flat?10:15,true);
            if(p.flat)k=(v+z)*.5f+V{0,i?-6.f:-2.f};
            bone(v,k,r+1,id==0||id==9?a:suit,!i);
            bone(k,z,r,id==0?skin:id==7?suit:a,!i);
            ball(k,r,dim(suit,20));bar(k+V{1,-1},r+2,3,mix(a,g,11));
            V boot=(k*.33f+z*.67f);bone(boot,z,3,suit,!i);
            V toe=z+V{5,0};bone(z,toe,2,suit,!i);
            bar(z+V{2,2},10,1,dim(g,25));
        };
        auto arm=[&](int i){
            V v=s+V{i?-5.f:5.f,1},z=p.hands[i],k=joint(v,z,p.flat?9.f:11.5f,false);
            if(i&&!f.air()&&!p.flat&&f.move==Idle&&!f.stun&&!action)k={v.x-3,v.y+11};
            Ink upper=bare||light?skin:suit;
            bone(v,k,r,upper,!i);
            if(tank||id==5||id==9||id==10){
                ball(v,r+2,black);ball(v,r+1,dim(a,i?29:19));bar(v+V{0,-3},r+3,2,i?g:a);
            }
            bone(k,z,r-1,(id==0||id==6)?skin:a,!i);
            bar(k*.28f+z*.72f,r*2,3,i?g:dim(g,20));
            int glove=id==0||tank?5:3;
            ball(z,glove+1,black);ball(z,glove,i?a:dim(a,22));
            bar(z+V{1,-2},glove+1,2,mix(a,ice,13));bar(z+V{0,2},glove+1,1,dim(a,15));
        };
        leg(1);leg(0);arm(0);
        bone(s,p.head,3,skin);
        Ink torso=bare&&id!=7?skin:a;
        bone(h,s,r+2,suit);
        if(!p.flat){
            for(int j=0;j<=13;j++){
                float k=j/13.f;V v=s*(1-k)+h*k;
                int width=2*r+5+(j<5?4:j<8?2:0)-(light?2:0)+(tank?3:0);
                bar(v,width,2,dim(torso,j==5||j==9?15:23));
                bar(v+V{2,0},width/2+1,2,j<5?torso:dim(torso,26));
            }
            bar(s+V{1,-1},2*r+3,2,mix(torso,ice,10));
            if(id==0||id==6||id==10)b.tube(pos(s+V{-5,-2}),pos(h+V{4,-4}),1,id==6?a:suit);
            if(!bare){bar(s+V{2,3},7,4,dim(suit,23));bar(s+V{2,3},5,2,g);}
            if(id==2||id==4||id==9){ball(s+V{2,4},4,suit);ball(s+V{2,4},3,g);ball(s+V{2,3},1,ice);}
            if(id==3||id==6||id==11)bone(h+V{-3,0},h+V{-7,14},3,a);
            bar(h,2*r+7,5,black);bar(h,2*r+6,3,id==0?ice:dim(a,23));bar(h+V{2,0},5,4,g);
        }
        V head=pos(p.head);
        face(b,ir(head.x),ir(head.y),id,d,1,a,f.flash>3);
        arm(1);
        if(f.guarding||f.move==Reversal){
            V point=pos(p.hands[0]);int x=ir(point.x)+d*7,y=ir(point.y)+4;
            Ink col=f.blockTime?ice:f.move==Reversal?g:opal;
            b.line(x,y-10,x+d*3,y-6,col);b.line(x+d*3,y-6,x+d*3,y+8,col);b.line(x+d*3,y+8,x,y+12,col);
        }
        if(f.move>=Bolt&&f.move!=Reversal){
            V v=pos(p.hands[1]);int x=ir(v.x),y=ir(v.y);
            int rad=6+(t/3)%4;b.ring(x,y,rad,g);b.disc(x,y,3,a);b.disc(x,y,2,ice);
            if(f.active()&&(f.move==Storm||f.move==Spiral||f.move==Drive)){
                int cy=oy-33;
                for(int j=0;j<7;j++){
                    int l=24+mod(t*7+j*19,28);
                    b.line(ox+d*9,cy+j*4-12,ox+d*(9-l),cy+j*4-12,j%3?g:a);
                }
            }
        }
        if(f.move==Wheel||f.move==Spiral||f.move==AirKick||f.move==Trip){
            if(p.snap>.65f)for(int j=2;j<=14;j++){
                V v=p.feet[0]+V{-j*j*.061f,float(j)*(f.move==Trip?-1:1)};
                bar(v,2,1,j<9?g:a);
            }
        }
    }
};
} // namespace rift
