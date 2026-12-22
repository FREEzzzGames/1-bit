#pragma once
#include "Grid.h"

namespace stock {
enum Land {Prairie,Coast,Desert,City,Forest,Snow,Port,Sunset,Valley,Night};
struct Venue {
    const char* name;
    const char* style;
    uint8_t laps, width, bank, grip, count;
    Ink lawn, verge, road, rail, sign;
    V nodes[20];
};
// Periodic cubic control polygons, in metres. The grid crosses the first
// spline node. Banking in degrees ramps up with turn curvature.
constexpr Venue tracks[rounds]={
    {"PINE RING","ОВАЛ",4,28,21,100,10,
     rgb(35,104,75),rgb(59,134,85),rgb(67,72,83),ice,sun,
     {{0,180},{245,180},{445,150},{445,-150},{245,-180},{0,-180},{-245,-180},{-445,-150},{-445,150},{-245,180}}},
    {"AZURE BAY","ТРИОВАЛ",4,29,25,101,11,
     rgb(21,143,161),rgb(229,192,132),rgb(75,84,100),ice,cyan,
     {{0,235},{250,160},{468,92},{469,-137},{317,-210},{0,-210},{-317,-210},{-469,-137},{-468,92},{-250,160},{-125,197}}},
    {"RED MESA","КОРОТКИЙ ОВАЛ",6,23,12,94,10,
     rgb(178,88,49),rgb(212,128,63),rgb(73,68,76),rgb(255,230,167),hot,
     {{0,106},{167,106},{285,89},{285,-89},{167,-106},{0,-106},{-167,-106},{-285,-89},{-285,89},{-167,106}}},
    {"IRON PARK","ПРЯМОУГОЛЬНИК",4,26,10,102,12,
     rgb(49,58,77),rgb(113,131,141),rgb(62,66,79),ice,acid,
     {{0,221},{275,221},{420,221},{420,42},{420,-72},{420,-221},{216,-221},{-240,-221},{-420,-221},{-420,5},{-420,221},{-258,221}}},
    {"CEDAR RUN","ЛЕСНЫЕ ЭСКИ",3,24,7,103,16,
     rgb(21,68,47),rgb(68,132,73),rgb(77,81,91),ice,mint,
     {{0,224},{234,224},{443,219},{449,17},{232,7},{203,-126},{328,-260},{42,-263},{-93,-138},{-232,-290},{-458,-226},{-444,-54},{-255,-48},{-233,78},{-340,218},{-154,224}}},
    {"FROSTWAY","АСИММЕТРИЯ",4,25,17,84,10,
     rgb(155,186,202),rgb(213,230,235),rgb(69,89,109),rgb(122,217,255),ice,
     {{0,176},{246,139},{433,122},{433,-122},{246,-129},{0,-176},{-275,-245},{-480,-166},{-480,166},{-275,245}}},
    {"DOCKS 77","ПОРТ И ШИКАНА",3,23,5,99,17,
     rgb(28,92,125),rgb(137,142,146),rgb(71,75,84),sun,amber,
     {{0,231},{278,231},{449,231},{449,54},{263,30},{248,-65},{449,-104},{434,-237},{168,-237},{-117,-237},{-325,-237},{-455,-117},{-455,69},{-292,91},{-220,-38},{-138,99},{-175,231}}},
    {"SUN STRIP","СУПЕРОВАЛ",3,32,31,104,12,
     rgb(102,61,83),rgb(158,109,91),rgb(66,62,81),rgb(255,201,158),rgb(255,126,56),
     {{0,267},{349,252},{626,167},{674,-25},{588,-266},{265,-269},{-22,-269},{-401,-269},{-653,-244},{-689,-37},{-606,163},{-349,252}}},
    {"HIGHLANDS","ГОРНОЕ КОЛЬЦО",3,25,9,97,17,
     rgb(85,109,68),rgb(149,157,86),rgb(69,76,80),ice,acid,
     {{0,210},{212,203},{343,308},{522,126},{457,-46},{260,-12},{322,-235},{107,-295},{-55,-74},{-196,-83},{-170,-301},{-475,-237},{-489,-64},{-327,8},{-466,157},{-312,269},{-167,216}}},
    {"NOVA 500","НОЧНОЙ ФИНАЛ",5,28,24,100,14,
     rgb(20,29,59),rgb(61,56,95),rgb(48,50,73),rgb(163,222,255),rgb(255,65,123),
     {{0,222},{223,222},{430,151},{540,50},{540,-115},{404,-220},{75,-220},{-195,-220},{-343,-102},{-533,-170},{-570,-6},{-480,135},{-314,207},{-191,222}}}
};
constexpr int samples=256;
struct Point {V c,f;float k;};
struct Track {
    int id=0;
    float length=0, spacing=0, inv=0, half=0, banking=0, surface=1;
    Point pts[samples];
    V middle,span;
    const Venue& venue()const{return tracks[id];}
    V spline(int i,int q)const{
        auto& m=venue();
        float t=q/48.f,u=1-t;
        auto& v=m.nodes;
        int n=m.count;
        return (v[(i+n-1)%n]*(u*u*u)+v[i%n]*(4-6*t*t+3*t*t*t)
              + v[(i+1)%n]*(4-6*u*u+3*u*u*u)+v[(i+2)%n]*(t*t*t))*(1.f/6);
    }
    void build(int which){
        id=which;
        auto &v=venue();half=.5f*v.width;banking=9.81f*tanf(v.bank*tau/360);surface=v.grip*.01f;
        V a=spline(0,0),lo=a,hi=a;
        // Two streaming passes keep temporary arrays off the ESP32 task stack.
        for(int pass=0;pass<2;++pass){
            float dist=0;int j=0;
            a=spline(0,0);
            for(int i=1;i<=v.count*48;++i){
                V b=spline(i/48,i%48);
                float d=(b-a).len();
                if(pass)while(j<samples&&j*spacing<=dist+d){
                    V p=a+(b-a)*((j*spacing-dist)/d);
                    lo={fminf(lo.x,p.x),fminf(lo.y,p.y)};
                    hi={fmaxf(hi.x,p.x),fmaxf(hi.y,p.y)};
                    pts[j++].c=p;
                }
                a=b;dist+=d;
            }
            if(!pass){length=dist;spacing=length/samples;inv=1/spacing;}
        }
        middle=(lo+hi)*.5f;span=hi-lo;
        for(int i=0;i<samples;++i)pts[i].f=(at(i+1).c-at(i-1).c).unit();
        for(int i=0;i<samples;++i)pts[i].k=cross(at(i-1).f,at(i+1).f)*(.5f*inv);
    }
    const Point& at(int ix)const{return pts[ix&(samples-1)];}
    float local(float s)const{
        if(s<0)s+=length;
        if(s>=length)s-=length*int(s/length);
        return s;
    }
    float delta(float d)const{
        if(d>length*.5f)d-=length;
        if(d< -length*.5f)d+=length;
        return d;
    }
    Point get(float s)const{
        float x=local(s)*inv;
        int ix=int(x);
        auto& a=at(ix);auto& b=at(ix+1);
        float t=x-ix;
        return {a.c+(b.c-a.c)*t,a.f+(b.f-a.f)*t,a.k+t*(b.k-a.k)};
    }
    float gain(float k)const{return banking*fminf(1,185*fabsf(k));}
};
} // namespace stock
