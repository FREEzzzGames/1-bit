#pragma once
#include "Common.h"

namespace sonar {
// Each leg between two centres is 10 metres. Connections are explicit:
// two nearby galleries can be separated by a rock wall. Parentheses are
// side galleries, * marks an intermediate transponder. The end is the dock.
struct Chart {
    const char* name;
    const char* feature;
    int x,y,heading,depth;
    const char* route;
};
constexpr Chart atlas[]={
    {"ПЕРВЫЙ ЗОВ",  "ОДИН ПОВОРОТ",       3,10,0,  65,"N3E2"},
    {"КОЛЕНО",      "ДВА ПОВОРОТА",       4,10,1, 120,"E3N3W2"},
    {"РАЗВИЛКА",    "ПЕРВЫЙ ТУПИК",       7,12,0, 175,"N3(W3)E3N2"},
    {"СТЕКЛО",      "МАЯК В СТОРОНЕ",     3,12,0, 235,"N2(N2)E3(S2)N3W1"},
    {"ШАХТА",       "ПЕРВЫЙ РЕТРАНСЛЯТОР",2, 9,1, 330,"E3(N2)E2*S2(E3)W3S1"},
    {"ИЗЛОМ",       "ОБХОД ПРЕГРАДЫ",     6,12,0, 420,"N2(N2E1)W3(N1)W1N4(E2)N2E5"},
    {"КОЛЬЦО",   "КОЛЬЦО В ПОРОДЕ",    4,12,0, 560,"N3(W2N4E4)E2(N4)E2N4W2*N2(E2)W4"},
    {"ПРИЗРАК",     "ПРОХОД НАЗАД",       4, 9,3, 710,"W2N3(E2S1)N2E4*W2N2(E3)W3"},
    {"ХРЕБЕТ",      "ДВОЙНОЙ СИГНАЛ",     2,12,0, 880,"N3(E3)N3E2(N2)E2*S4(W2)S2E4*(N2)E2N5"},
    {"ЧЕРНЫЙ ЛЕД",  "СМЕЖНЫЕ ТОННЕЛИ",    3,11,1,1120,"E2(S2)E3(N2E4)N4W3*W3(N2)S2E6(E4N2)N4E4"},
    {"РАЗЛОМ",      "ОБРАТНЫЙ КУРС",      7,13,0,1540,"N4(W3N2)E3(S2)N3*W3(S3)W4N3(E1)N1E5*(E4)S2W3"},
    {"МАРИАНА",     "ТРИ РЕТРАНСЛЯТОРА",  2,13,0,2120,"N2(E4N4)N4E3(N3)E3*S4(E3S1)S2E4*N4(W2)N4W3(S2)W3*N3(W3)E6"}
};
constexpr int levels=sizeof(atlas)/sizeof(atlas[0]);
constexpr int span=16,area=span*span;
constexpr int stepX[4]={0,1,0,-1},stepY[4]={-1,0,1,0};
inline int cell(int x,int y){return x+y*span;}
inline int cx(int p){return p%span;}
inline int cy(int p){return p/span;}
inline int neighbor(int p,int heading){return p+stepX[heading]+span*stepY[heading];}
struct Waters {
    uint8_t open[area]={};
    int target[4]={},targets=0,start=0,bearing=0,par=0,variant=0,id=0;
    int orient(int d)const{return ((variant&4?4-d:d)+(variant&3))&3;}
    int transform(int x,int y)const{
        if(variant&4)x=span-1-x;
        for(int i=0;i<(variant&3);++i){int save=x;x=span-1-y;y=save;}
        return cell(x,y);
    }
    int allowed(int p,int h)const{return open[p]&(1<<h);}
    int distance(int p,int h)const{
        int d=0;
        while(allowed(p,h)&&d<span){++d;p=neighbor(p,h);}
        return d;
    }
    int shortest(int from,int to)const{
        uint8_t queue[area],dist[area];memset(dist,255,sizeof(dist));
        int head=0,end=0;queue[end++]=from;dist[from]=0;
        while(head<end){
            int p=queue[head++];
            if(p==to)return dist[p];
            for(int j=0;j<4;++j)if(allowed(p,j)){
                int q=neighbor(p,j);
                if(dist[q]==255){dist[q]=dist[p]+1;queue[end++]=q;}
            }
        }
        return -1;
    }
    bool build(int level,int remix=0){
        if(level<0||level>=levels||remix<0||remix>=8)return false;
        id=level;variant=remix;par=0;targets=0;memset(open,0,sizeof(open));
        const auto& a=atlas[level];
        start=transform(a.x,a.y);bearing=orient(a.heading);
        int p=start,branch=-1;
        const char* r=a.route;
        while(*r){
            char c=*r++;
            if(c=='('){if(branch!=-1)return false;branch=p;continue;}
            if(c==')'){if(branch<0)return false;p=branch;branch=-1;continue;}
            if(c=='*'){if(targets>=3||branch!=-1)return false;target[targets++]=p;continue;}
            const char* dirs="NESW";const char* q=strchr(dirs,c);
            if(!q||*r<'1'||*r>'9')return false;
            int h=orient(int(q-dirs)),n=*r++-'0';
            for(int j=0;j<n;++j){
                int nx=cx(p)+stepX[h],ny=cy(p)+stepY[h];
                if(nx<0||nx>=span||ny<0||ny>=span)return false;
                int next=cell(nx,ny);
                open[p]|=1u<<h;open[next]|=1u<<((h+2)&3);p=next;
            }
        }
        if(branch!=-1)return false;
        target[targets++]=p;p=start;
        for(int i=0;i<targets;i++){
            int length=shortest(p,target[i]);if(length<=0)return false;
            par+=length;p=target[i];
        }
        return true;
    }
    // A real compass bearing quantized to the dominant axis. It deliberately
    // ignores walls. Players have to use echoes to discover the actual path.
    int beacon(int pos,int seq)const{
        int dx=cx(target[seq])-cx(pos),dy=cy(target[seq])-cy(pos);
        if(abs(dx)>=abs(dy))return dx>=0?1:3;
        return dy>0?2:0;
    }
};
} // namespace sonar
