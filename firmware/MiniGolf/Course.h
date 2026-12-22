#pragma once
#include "Common.h"

namespace golf {
constexpr int worlds=9,holes=9,total=worlds*holes;
constexpr float golfR=3.15f;
enum Biome { Meadow,Coast,Dunes,Alpine,Windmills,Pinball,Portals,Breeze,Volcano };
enum Kind { Rock,Water,Sand,Frost,Mill,Bumper,Gate,Flow,Lava };
constexpr const char* names[worlds]={
    "ЛУЖАЙКИ","ЛАГУНА","БАРХАНЫ","ЛЕДНИК","МЕЛЬНИЦЫ","ПИНБОЛ","ПОРТАЛЫ","ВЕТЕР","ВУЛКАН"};
constexpr const char* tips[worlds]={
    "ОТРАЖАЙ ОТ БОРТОВ","ВОДА ДАЕТ ШТРАФ","ПЕСОК ТОРМОЗИТ","ЛЕД ДОЛГО СКОЛЬЗИТ",
    "ЛОВИ МОМЕНТ","БАМПЕР ДАЕТ ТОЛЧОК","КОЛЬЦА ПЕРЕНОСЯТ МЯЧ","СТРЕЛКИ УСКОРЯЮТ","ОБХОДИ ЛАВУ"};
// Survey grid. Units 1..5 are left to right, tens 0..6 run bottom to top.
// Each list describes its own centreline from tee to cup, with rounded greens.
struct Layout {uint8_t par,width,node[8];};
constexpr Layout survey[]={
  {2,22,{3,33,63}}, {2,21,{1,21,54,64}}, {3,20,{5,25,32,62}},
  {3,18,{2,25,44,61}}, {3,18,{5,31,51,64}}, {3,17,{1,23,25,55,62}},
  {3,18,{4,14,21,41,55,65}}, {4,16,{3,11,32,35,55,63}}, {4,17,{1,5,23,41,44,65}},
  {2,21,{2,22,44,64}}, {3,20,{5,23,31,41,63}}, {3,18,{1,25,45,62}},
  {3,19,{4,11,31,55,65}}, {3,18,{3,15,34,32,51,63}}, {3,17,{5,12,22,45,61}},
  {4,17,{1,21,24,44,41,61}}, {4,19,{4,25,32,51,65}}, {4,16,{2,11,15,35,31,61,64}},
  {2,22,{1,22,43,65}}, {3,19,{3,15,31,53,64}}, {3,18,{5,21,43,63}},
  {3,21,{1,24,42,64}}, {3,19,{4,12,22,25,45,61}}, {3,16,{2,31,35,53,63}},
  {4,17,{1,23,21,41,45,62}}, {4,18,{5,11,33,55,61}}, {4,17,{3,1,21,35,55,51,62}},
  {2,21,{5,24,42,61}}, {3,18,{3,23,45,64}}, {3,20,{4,21,41,64}},
  {3,18,{1,15,34,61}}, {3,18,{5,32,51,63}}, {3,16,{2,24,42,61}},
  {4,17,{1,31,35,64}}, {4,18,{5,15,11,41,54,65}}, {4,16,{3,11,33,15,45,52,61}},
  {2,22,{3,23,43,63}}, {3,20,{1,21,34,64}}, {3,20,{5,33,61}},
  {3,19,{2,15,34,52,61}}, {3,21,{5,21,41,65}}, {3,18,{1,11,25,45,62}},
  {4,18,{4,23,31,51,64}}, {4,19,{1,23,45,63,61}}, {4,18,{2,21,33,25,55,63}},
  {2,22,{4,23,43,62}}, {3,22,{1,25,43,61}}, {3,21,{5,11,33,65}},
  {3,22,{2,23,45,63}}, {3,19,{3,15,31,51,65}}, {4,20,{1,21,35,55,62}},
  {4,18,{5,22,41,45,63}}, {4,20,{3,21,24,44,52,65}}, {4,19,{1,4,25,32,51,64}},
  {2,19,{1,21,45,65}}, {3,18,{5,22,54,61}}, {3,21,{3,15,41,63}},
  {3,18,{1,14,45,42,61}}, {3,17,{5,13,31,35,64}}, {3,19,{2,21,55,62}},
  {4,17,{1,23,15,51,64}}, {4,18,{5,12,31,54,65}}, {4,17,{3,1,21,55,52,61}},
  {2,21,{5,23,42,62}}, {3,19,{1,13,35,55,63}}, {3,18,{3,21,43,65}},
  {3,18,{5,24,22,51,64}}, {3,20,{4,11,33,45,61}}, {4,18,{2,23,35,55,51}},
  {4,16,{1,24,31,51,65}}, {4,19,{5,15,32,53,61}}, {4,17,{3,15,31,41,54,65}},
  {3,21,{1,24,44,61}}, {3,20,{5,13,31,51,65}}, {3,19,{2,23,45,62}},
  {4,20,{4,15,32,41,64}}, {4,19,{1,21,35,53,61}}, {4,18,{5,22,42,55,65}},
  {4,18,{3,11,25,41,61}}, {4,17,{1,15,21,53,65}}, {5,18,{5,1,21,34,55,63,61}}
};
static_assert(sizeof(survey)/sizeof(Layout)==total,"81 hole layouts");
struct Lane {V a,d;float inv=0,width=0;};
struct Item {
    V p,dir;
    float r=0,rate=0;
    Kind kind=Rock;
    V arm(uint32_t t)const{return polar(rate*t*step+p.x*.03f,r);}
};
struct Course {
    int index=0,world=0,hole=0,par=0,n=0,num=0,features=0,split=-1;
    float width=0;
    V nodes[8],tee,cup;
    Lane lanes[14];
    Item item[12];
    static V point(int id){return {float(10+19*(id%10)),float(192-24*(id/10))};}
    void path(V a,V b,float size){
        V d=b-a;
        lanes[num++]={a,d,1.f/fmaxf(.001f,d.len2()),size};
    }
    void add(Kind kind,V p,float r,V dir={},float rate=0){
        if(features<12)item[features++]={p,dir,r,rate,kind};
    }
    V along(float at,float side=0,V* heading=nullptr)const{
        float length=0;
        for(int i=1;i<n;i++)length+=(nodes[i]-nodes[i-1]).len();
        float left=length*at;
        for(int i=1;i<n;i++){
            V d=nodes[i]-nodes[i-1];float size=d.len();
            if(left<=size||i==n-1){
                V v=d.unit();if(heading)*heading=v;
                return nodes[i-1]+v*left+toward(v)*side;
            }
            left-=size;
        }
        return tee;
    }
    void hazard(Kind kind,float at,float side,float r){
        V v;V p=along(at,width*side,&v);
        add(kind,p,r,v);
    }
    void wheel(float at,int direction){
        V v;V p=along(at,direction*width*.24f,&v);
        add(Mill,p,width*.68f,{},direction*(1.22f+.085f*hole));
    }
    void load(int id){
        index=id;world=id/holes;hole=id%holes;
        n=num=features=0;split=-1;
        const Layout& shape=survey[id];par=shape.par;width=shape.width;
        for(auto position:shape.node)if(position)nodes[n++]=point(position);
        tee=nodes[0];cup=nodes[n-1];
        if(world==Portals)split=hole==8||hole==4||hole==7?2:1;
        for(int i=0;i<n-1;i++)if(i!=split){
            float r=width-((i+hole)%3==1?3.f:0.f);
            path(nodes[i],nodes[i+1],r);
        }
        path(tee,tee,22);path(cup,cup,22);
        if(split<0&&n>3&&hole%2==0)path(nodes[2],nodes[2],width+2);
        // Detours around open islands.
        if(id==3||id==25||id==48||id==67||id==75){
            V mid=point(id==3||id==48?31:35);
            path(nodes[1],mid,13);path(mid,nodes[n-2],13);
        }
        int side=hole%2?1:-1;
        switch(world){
            case Meadow:
                if(hole>=1)hazard(Sand,.32f,.74f*side,9);
                if(hole>=2)hazard(Rock,.59f,-.5f*side,5);
                if(hole>=4)hazard(Sand,.78f,.73f,10);
                if(hole==0){hazard(Sand,.38f,-.96f,12);hazard(Sand,.72f,.89f,10);}
                if(hole==8)hazard(Bumper,.4f,.12f,4);
                break;
            case Coast:
                hazard(Water,.33f,side*.57f,10);hazard(Water,.66f,-side*.62f,11);
                if(hole>=3)hazard(Water,.49f,-side*.63f,7);
                if(hole>=5)hazard(Sand,.79f,.54f,10);
                break;
            case Dunes:
                hazard(Sand,.23f,-.41f*side,12);hazard(Sand,.51f,.21f*side,14);
                hazard(Sand,.74f,-.37f*side,11);
                if(hole>=2)hazard(Rock,.36f,.51f*side,5);
                if(hole>=6)hazard(Rock,.64f,-.22f*side,5);
                break;
            case Alpine:
                for(int i=0;i<5;i++)hazard(Frost,.17f+i*.155f,(i%2?.15f:-.15f),17);
                if(hole>=2)hazard(Rock,.48f,.55f*side,5);
                if(hole>=5)hazard(Water,.7f,-.74f*side,9);
                break;
            case Windmills:
                if(hole<=2)wheel(.5f,side);
                else{wheel(.32f,side);wheel(.69f,-side);}
                if(hole>=6)hazard(Sand,.49f,.65f,10);
                break;
            case Pinball:
                for(int i=0;i<3+(hole>=4);i++)hazard(Bumper,.21f+i*(hole>=4?.186f:.27f),(i%2?.43f:-.43f)*side,5+i%2);
                if(hole==8)wheel(.51f,-1);
                break;
            case Portals:
                add(Gate,nodes[split],7,(nodes[split-1]-nodes[split]).unit());
                add(Gate,nodes[split+1],7,(nodes[split+2]-nodes[split+1]).unit());
                if(hole>=2)hazard(Sand,.15f,.7f,9);
                if(hole>=4)hazard(Rock,.86f,-.66f,5);
                break;
            case Breeze:
                hazard(Flow,.25f,.05f,12);hazard(Flow,.64f,.09f,14);
                if(hole>=2)item[1].dir=rotated(item[1].dir,polar(side*.83f));
                if(hole>=4)hazard(Water,.47f,side*.69f,9);
                if(hole>=7)hazard(Bumper,.78f,-.45f,5);
                break;
            case Volcano:
                hazard(Lava,.26f,.64f*side,10);hazard(Lava,.74f,-.57f*side,10);
                if(hole%3==0)hazard(Bumper,.53f,.24f,6);
                if(hole%3==1)hazard(Flow,.53f,-.15f,14);
                if(hole%3==2||hole==7)wheel(.51f,side);
                if(hole>=4)hazard(Sand,.37f,.7f,10);
                if(hole==8)hazard(Bumper,.83f,.32f,4);
                break;
        }
    }
    // Maximum signed clearance of overlapping strips. Positive means inside.
    float field(V p,V* normal=nullptr)const{
        float best=-1000;V away{};
        for(int i=0;i<num;i++){
            const Lane& l=lanes[i];V rel=p-l.a;
            V d=rel-l.d*bound(rel.dot(l.d)*l.inv,0.f,1.f);
            float diff=l.width-d.len();
            if(diff>best){best=diff;away=d;}
        }
        if(normal)*normal=away.unit()*(-1);
        return best;
    }
    int nearSegment(V p)const{
        float closest=1.e7f;int nearest=0;
        for(int i=0;i<n-1;i++)if(i!=split){
            V d=nodes[i+1]-nodes[i],q=p-nodes[i];
            float dist=(q-d*bound(q.dot(d)/d.len2(),0.f,1.f)).len2();
            if(dist<closest+.0001f){closest=dist;nearest=i;}
        }
        return nearest;
    }
    V goal(V p)const{
        int i=nearSegment(p)+1;
        if((nodes[i]-p).len()<7&&i<n-1&&i!=split)++i;
        return nodes[i];
    }
};
} // namespace golf
