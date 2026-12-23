#pragma once
#include "Art.h"
namespace room {
inline void picker(Screen& b,const Arcade& g){
    int i=g.id,t=g.frame;
    const auto& m=g.table();Ink a=m.accent;
    char v[56];
    b.box(0,0,W,17,panel);b.text(5,5,"FREEzzz",a);label(b,129,5,"CARD ROOM",ice);
    for(int z=0;z<10;z++)b.box(3+13*z,19,11,2,z==i?a:steel);
    for(int y=24;y<148;y++)b.box(0,y,W,1,mix(night,m.night,low(32,high(0,35-abs(85-y)/2))));
    b.ring(67,85,49,dim(a,11));b.ring(67,85,47,dim(a,6));
    for(int z=0;z<48;z++){
        float f=tau*z/48;
        int x=ir(67+53*cosf(f)),y=ir(85+53*sinf(f));
        b.disc(x,y,1,z==t/6%48?ice:dim(a,12));
    }
    snprintf(v,sizeof(v),"СТОЛ  %02d / 10",i+1);
    tile(b,20,26,95,13,m.night);b.center(29,v,ice);
    int dy=ir(3+2*sinf(t*.054f));
    float spread=smooth(g.age/15.f);
    for(int k:{0,2}){
        int z=k-1;
        art.draw(b,m.sample[k],46+int(z*25*spread),57,42,59,a,z*.32f*spread);
    }
    art.draw(b,m.sample[1],46,49-dy,42,59,a);
    for(int j=0;j<3;j++)chip(b,22,121-4*j,8,j==1?gold:scarlet);
    chip(b,36,123,7,a);chip(b,106,120,9,gold);chip(b,116,124,7,scarlet);
    sparkle(b,92,54+dy,2,lemon);sparkle(b,44,106-dy,2,ice);
    b.text(3,83,"<",a);b.text(126,83,">",a);
    int z=b.length(m.name)>11?1:2;
    if(z==2){b.center(140,m.name,m.night,2);b.center(138,m.name,ice,2);}
    else {
        const char* title="ДРАКОН/ТИГР";
        b.center(140,title,m.night,2);b.center(138,title,ice,2);
    }
    b.center(158,m.headline,a);b.center(170,m.blurb,fog);
    tile(b,8,186,119,19,dim(a,13));tile(b,8,184,119,19,a);
    b.center(190,"SPACE  ЗА СТОЛ",night);
    snprintf(v,sizeof(v),"БАЛАНС %llu",ULong(g.settings.bank));b.center(210,v,ice);
    footer(b,g.age/190%2?"T СТАТИСТИКА  P ОПЦИИ":"9/0 ЛИСТАТЬ  G КЛАВИШИ");
}
inline void felt(Screen& b,const Arcade& g){
    Ink a=g.table().accent;
    const Ink bg[]={g.table().night,pool,rgb(17,44,80),rgb(36,41,52)};
    Ink base=bg[g.settings.get(Felt)];
    tile(b,0,31,W,129,dim(a,12),6);
    tile(b,1,32,133,127,dim(base,20),5);
    for(int y=0;y<121;y++){
        Ink c=mix(dim(base,22),base,32-abs(y-60)/2);
        b.box(3,y+35,129,1,c);
        for(int x=4+(y*3)%8;x<131;x+=8)b.dot(x,y+35,dim(c,26));
    }
    for(int z:{0,1})for(int x=9;x<130;x+=4)b.dot(x,z?156:34,dim(a,14));
}
inline void handLabel(Screen& b,int y,const char* name,const char* points,Ink a){
    b.text(7,y,name,paper);label(b,128,y,points,a);
}
inline const char* sideName(int id,int k){
    const char* sides[][3]={{"ИГРОК","БАНК","НИЧЬЯ"},{"ДРАКОН","ТИГР","НИЧЬЯ"}};
    return sides[id==Dragon][k];
}
inline void smallRank(char* out,size_t n,Grade g){
    int c=category(g);
    if(c<2)snprintf(out,n,"%s %s",c?"ПАРА":"СТ.",ranks[topRank(g)]);
    else snprintf(out,n,"%s",fiveNames[c]);
}
struct Layout {
    Screen& b;const Arcade& g;const Round& r;Ink a;
    bool done,opening;
    Layout(Screen& scr,const Arcade& game):b(scr),g(game),r(g.hand()),a(g.table().accent),
        done(r.state==Ended&&!g.busy()),opening(g.prior.state==Idle){}
    void card(Card v,int x,int y,int w,int h,int seq=-1,bool glow=false){
        if(!g.busy()||seq<0){
            if(glow)tile(b,x-1,y-1,w+2,h+2,gold,2);
            art.draw(b,v,x,y,w,h,a);return;
        }
        int start=low(g.duration-15,seq*4),t=g.phase-start;
        if(t<0){if(!opening)art.draw(b,backCard,x,y,w,h,a);return;}
        float k=smooth(t/14.f);
        int px=x+ir((106-x)*(1-k)),py=y+ir((35-y)*(1-k));
        int size=high(2,ir(w*fabsf(2*k-1)));
        art.draw(b,k<.5f?backCard:v,px,py,w,h,a,0,size);
    }
    void row(const Cards& c,int y,int visible,int prev,int stepIndex=0,int center=67,int area=124,int w=28,int h=40){
        if(!c.n)return;
        if(c.n>=7&&area>80)w=21;
        if(c.n>=5&&area<=65)w=16;
        int pitch=c.n>1?low(w+3,(area-w)/(c.n-1)):0;
        int x=center-(w+(c.n-1)*pitch)/2;
        for(int i=0;i<c.n;i++){
            int index=opening?i*2+stepIndex:i<prev?-1:(i-prev)+stepIndex;
            card(i<visible?c.c[i]:backCard,x+pitch*i,y,w,h,index);
        }
    }
    void classic(){
        bool bj=g.id==BlackJack,baccarat=g.id==Banco,three=g.id==Trio;
        int shown=baccarat?r.rival.n:(bj||g.id==Stud?1:0);
        bool reveal=r.state==Ended&&r.reason!=Folded&&r.reason!=Half;
        int shownOld=shown;
        if(reveal)shown=r.rival.n;
        char line[52]="";
        const char* dealer=baccarat?"БАНК":"ДИЛЕР";
        if(!g.busy()){
            if(bj)snprintf(line,sizeof(line),"%d",shown==1?(points21(r.rival.c[0])==1?11:points21(r.rival.c[0])):r.rival.black());
            else if(baccarat)snprintf(line,sizeof(line),"%d",r.rival.banco());
            else if(done&&reveal)snprintf(line,sizeof(line),"%s",three?threeNames[category(threeScore(r.rival.c))]:fiveNames[category(fiveScore(r.rival.c))]);
            else strcpy(line,three?"ВХОД ОТ Q":"ВХОД ОТ AK");
        }
        handLabel(b,38,dealer,line,lemon);
        row(r.rival,48,shown,shownOld,1,67,124,g.id==Stud?22:29,39);
        if(bj&&r.split){
            for(int j=0;j<2;j++){
                const auto& hand=j?r.other:r.me;
                bool selected=!done&&j==r.index;
                int x=j?100:35;
                if(selected)tile(b,x-30,93,60,12,a,2);
                if(done)snprintf(line,sizeof(line),"%d / %+d",hand.black(),j?r.pay2-r.stake2:r.pay1-r.stake1);
                else snprintf(line,sizeof(line),"%s%d  %d",selected?">":"",j+1,hand.black());
                b.center(96,line,selected?night:ice,1,x);
                row(hand,109,hand.n,j?g.prior.other.n:g.prior.me.n,0,x,61,23,37);
            }
            return;
        }
        strcpy(line,"");
        if(!g.busy()){
            if(bj){
                bool soft=false;int v=r.me.black(&soft);snprintf(line,sizeof(line),"%s%d",soft?"МЯГКИЕ ":"",v);
            }else if(baccarat)snprintf(line,sizeof(line),"%d",r.me.banco());
            else snprintf(line,sizeof(line),"%s",three?threeNames[category(threeScore(r.me.c))]:fiveNames[category(fiveScore(r.me.c))]);
        }
        handLabel(b,96,baccarat?"ИГРОК":"ВЫ",line,lemon);
        row(r.me,107,r.me.n,g.prior.me.n,0,67,124,g.id==Stud?22:29,40);
    }
    void texas(){
        bool show=r.flags&Round::Showdown;
        uint8_t marks=0;Grade p=sevenScore(r.me.c,r.board.c,r.board.n,&marks);
        char v[42];
        for(int j=0;j<2;j++){
            card(show?r.rival.c[j]:backCard,7+j*25,39,22,31,opening||show?1+2*j:-1);
            card(r.me.c[j],7+j*25,118,22,31,opening?2*j:-1,done&&show&&(marks&(1<<j)));
        }
        snprintf(v,sizeof(v),"БОТ  %d",r.theirs);b.text(59,40,v,ice);
        if(done&&show)smallRank(v,sizeof(v),sevenScore(r.rival.c,r.board.c));
        else strcpy(v,bots[r.skill]);
        b.text(59,51,v,a);
        snprintf(v,sizeof(v),"БАНК %d",r.theirs+r.fee);b.text(59,62,v,lemon);
        for(int j=0;j<5;j++){
            int x=6+25*j;
            if(j<r.board.n)card(r.board.c[j],x,78,22,31,j<g.prior.board.n?-1:j-g.prior.board.n,done&&show&&(marks&(4<<j)));
            else b.rect(x,78,22,31,dim(a,12));
        }
        snprintf(v,sizeof(v),"ВЫ   %d",r.fee);b.text(59,119,v,ice);
        if(!g.busy()){smallRank(v,sizeof(v),p);b.text(59,130,v,a);}
        const char* stages[]={"ПРЕФЛОП","ФЛОП","ТЁРН","РИВЕР"};
        b.text(59,141,stages[r.stageNo],lemon);
    }
    void video(){
        Grade p=fiveScore(r.me.c);char v[40];
        if(!g.busy()){
            smallRank(v,sizeof(v),p);b.center(43,v,paper,1);
            snprintf(v,sizeof(v),"X%d",drawPay(p));b.center(55,v,lemon);
        }
        for(int j=0;j<5;j++){
            bool keep=(r.pick>>j)&1;
            int x=6+j*25,y=keep?70:77;
            card(r.me.c[j],x,y,22,35,opening||!keep?j:-1,keep);
            if(keep)b.box(x+3,108,16,2,gold);
            bool cursor=r.live()&&g.focus==j;
            if(cursor)tile(b,x+2,118,18,13,a,2);
            b.number(x+11,121,j+1,cursor?night:ice);
        }
        snprintf(v,sizeof(v),"%s %d",done?"ЗАМЕНЕНО":"НА ОБМЕН",5-countBits(r.pick));b.center(141,v,lemon);
    }
    void pai(){
        if(done){
            Partition p,d;p.build(r.me,r.pick);d.build(r.rival,r.enemyPick);
            for(int i=0;i<2;++i){
                auto& v=i?p:d;int y=i?99:38;
                char l[32];smallRank(l,sizeof(l),v.big);
                b.text(7,y,i?"ВЫ":"БОТ",paper);
                label(b,84,y,l,(p.big>d.big)==bool(i)?lemon:fog);
                label(b,126,y,category(v.small)?"ПАРА":ranks[topRank(v.small)],(p.small>d.small)==bool(i)?lemon:fog);
                for(int j=0;j<5;j++)card(v.five[j],5+17*j,y+11,16,33);
                for(int j=0;j<2;j++)card(v.two[j],95+18*j,y+11,16,33);
            }
            return;
        }
        for(int j=0;j<7;j++){
            int x=(j<4?12:26)+28*(j%4),y=j<4?40:98;
            bool chosen=r.pick&(1<<j),cur=j==g.focus;
            card(r.me.c[j],x,y,25,36,opening?j:-1,chosen);
            if(chosen||cur)tile(b,x+2,y+39,21,12,chosen?gold:a,2);
            b.number(x+12,y+42,j+1,chosen||cur?night:ice);
            if(chosen)b.box(x+3,y+43,2,4,ink);
        }
    }
    void comparison(){
        bool dragon=g.id==Dragon;int last=r.me.n-1;
        int x=13,y=60;
        const char* l=dragon?"ДРАКОН":"ВЫ";const char* right=dragon?"ТИГР":"ДИЛЕР";
        b.center(43,l,ice,1,34);b.center(43,right,ice,1,100);
        int v=dragon?aceLow(r.me.c[last]):rankOf(r.me.c[last]),d=dragon?aceLow(r.rival.c[last]):rankOf(r.rival.c[last]);
        card(r.me.c[last],x,y,42,58,0,done&&v>d);
        card(r.rival.c[last],79,y,42,58,3,done&&d>v);
        b.center(84,g.busy()?"?":v==d?"=":v>d?">":"<",lemon,2);
        if(!g.busy()){
            char txt[45];
            if(last)snprintf(txt,sizeof(txt),"РЕВАНШ  %s %s %s",ranks[rankOf(r.me.c[1])],v==d?"=":v>d?">":"<",ranks[rankOf(r.rival.c[1])]);
            else if(v==d)strcpy(txt,"РАВНЫЕ КАРТЫ");
            else snprintf(txt,sizeof(txt),"СТАРШЕ   %s",v>d?l:right);
            b.center(135,txt,paper);
        }
    }
    void dog(){
        int gap=r.spread();
        Card x=r.me.c[0],y=r.me.c[1];if(rankOf(x)>rankOf(y)){Card z=x;x=y;y=z;}
        b.center(43,"ГРАНИЦЫ",paper);
        card(x,8,64,32,47,opening?0:-1);card(y,95,64,32,47,opening?2:-1);
        card(r.board.n?r.board.c[0]:backCard,50,62,35,51,r.board.n?4:-1,done&&r.net()>0);
        if(!g.busy()){
            char v[40];
            if(gap>0)snprintf(v,sizeof(v),"ЗАЗОР %d   ЗА 1 +%d",gap,gapOdds(gap));
            else strcpy(v,gap<0?"ПАРА":"ДРУГ ЗА ДРУГОМ");
            b.center(132,v,lemon);
        }
    }
    void render(){
        if(r.state==Idle){
            int z=ir(2+2*sinf(g.frame*.07f));
            art.draw(b,backCard,28,58,38,53,a,-.25f);
            art.draw(b,backCard,66,58,38,53,a,.25f);
            art.draw(b,g.table().sample[1],47,53-z,40,56,a);
            b.center(122,g.table().headline,paper);
            b.center(138,"H  ПРАВИЛА СТОЛА",a);
            return;
        }
        switch(r.id){
          case Texas:texas();break;
          case Draw:video();break;
          case Pai:pai();break;
          case Dragon:case War:comparison();break;
          case Dog:dog();break;
          default:classic();break;
        }
    }
};
} // namespace room
