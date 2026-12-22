#pragma once
#include "Arcade.h"

namespace dice {
inline void rectRound(Screen& b,int x,int y,int w,int h,Ink c){
    b.box(x+2,y,w-4,h,c);b.box(x,y+2,w,h-4,c);b.box(x+1,y+1,w-2,h-2,c);
}
inline void star(Screen& b,int x,int y,int radius,Ink c){
    b.box(x-radius,y,2*radius+1,1,c);b.box(x,y-radius,1,2*radius+1,c);
    if(radius>2)b.ring(x,y,1,c);
}
inline void space(Screen& b,int start,int stop,int t,Ink tint){
    for(int y=start;y<stop;y+=3){
        int n=(y-start)*28/(stop-start);
        b.box(0,y,W,minI(3,stop-y),mix(abyss,dim(tint,6),n));
    }
    for(int i=1;i<=38;i++){
        int x=(i*53+7)%135,y=start+(i*i*113+13*i)%(stop-start);
        int sparkle=(i*17+t/4)%47;
        if(sparkle<2)star(b,x,y,1,plain);
        else b.dot(x,y,dim(i%2?tint:ice,8+i%16));
    }
}
inline void bar(Screen& b,const char* title,Ink color,int n=0,int limit=0){
    b.box(0,0,W,18,plate);b.box(0,0,3,18,color);b.text(7,6,title,ice);
    if(limit){
        char txt[24];snprintf(txt,sizeof(txt),"%d/%d",n,limit);b.text(131-b.length(txt)*6,6,txt,color);
    }else{
        for(int i=0;i<3;i++)b.box(114+6*i,6,4,6,dim(color,12+i*10));
    }
}
inline void foot(Screen& b,const char* s,Ink c=plain){
    b.box(0,223,W,17,plate);b.center(228,s,c);
}
inline void selectRow(Screen& b,int y,int h,const char* left,const char* right,Ink a,bool sel){
    int cy=y+(h-7)/2;
    if(sel)rectRound(b,3,y,129,h,a);
    else b.box(8,y+h-1,119,1,plate);
    if(left)b.text(sel?9:7,cy,left,sel?abyss:plain);
    if(right)b.text(127-b.length(right)*6,cy,right,sel?abyss:ice);
}
inline void locked(Screen& b,int x,int y,Ink c){
    b.ring(x,y-2,2,c);b.box(x-3,y-1,7,5,c);b.dot(x,y+1,abyss);
}
inline void big(Screen& b,int y,const char* text,Ink color,int z=2){
    b.center(y+2,text,dim(color,8),z);b.center(y,text,color,z);
}
inline void icon(Screen& b,int x,int y,int k,Ink c,Ink bg){
    if(k==0){
        b.box(x-4,y-4,9,9,c);for(int d:{-2,2})for(int e:{-2,2})b.dot(x+d,y+e,bg);b.dot(x,y,bg);
    }else if(k==1){
        b.line(x-4,y,x,y-5,c);b.line(x-4,y,x,y+5,c);b.line(x+4,y,x,y-5,c);b.line(x+4,y,x,y+5,c);
        b.line(x-4,y,x+4,y,c);b.line(x,y-5,x,y+5,c);
    }else if(k==2){
        for(int j:{-4,0,4}){b.box(x-4,y+j,2,2,c);b.box(x,y+j,5,1,c);}
    }else if(k==3||k==5){
        for(int j:{-3,0,3}){b.box(x-5,y+j,11,1,c);b.box(x-1+(j?2:-2),y+j-1,3,3,c);}
    }else{
        b.ring(x,y,5,c);b.box(x,y-3,1,4,c);b.box(x,y,3,1,c);
    }
}
inline void headerArt(Screen& b,const Arcade& g){
    int tick=g.frame;Ink accent=g.s.a;
    space(b,0,113,tick,purple);
    b.text(6,5,"FREEZZZ",accent);
    for(int i=0;i<11;i++)b.box(53+4*i,7,2,3,dim(accent,5+2*i));
    if(g.battery>=0){b.rect(109,5,18,7,plain);b.box(127,7,2,3,plain);
        b.box(111,7,bound(g.battery*14/100,0,14),3,g.battery<=15?coral:accent);}
    float u=tick*.022f;
    ellipse(b,67,101,49,6,dim(purple,7));
    for(int x=11;x<125;x+=2){
        int y=73+ir(14*sinf(x*.053f+u*.36f));
        b.dot(x,y,dim(accent,16));
    }
    solid(b,24,76+int(4*sinf(u)),20,6,5,coral,-.47f,.49f,-.41f+u*.26f,true);
    solid(b,110,66+int(4*cosf(u)),21,8,8,lemon,.23f,sinf(u)*.54f,.38f+u*.27f,true);
    float turn=fmodf(u,5.75f);
    float spin=turn<1.6f?tau*(1-cosf(turn*tau/3.2f))*.5f:0;
    solid(b,67,73+int(2*cosf(u)),35,20,20,accent,.085f+.09f*sinf(u),.05f+spin,-.03f,turn>=1.6f);
    star(b,100,92,3,ice);star(b,35,48,2,accent);star(b,14,55,1,lemon);
    // Wide title lettering.
    const char* logo="DICEBOX";
    for(int j=0;j<7;j++){
        auto glyph=b.glyph(logo[j]);
        Ink c=j<4?ice:accent;
        for(int k=0;k<5;k++)for(int i=0;i<7;i++)if(glyph[k]&(1<<i)){
            b.box(5+j*18+k*3,20+i*3,3,4,dim(c,11));
            b.box(5+j*18+k*3,17+i*3,3,3,c);
        }
    }
}
inline void menu(Screen& b,const Arcade& g){
    headerArt(b,g);Ink a=g.s.a;
    for(int i=0;i<rootRows;i++){
        int y=113+i*18;bool sel=i==g.root;
        if(sel)rectRound(b,3,y,129,17,a);
        Ink txt=sel?abyss:plain;
        icon(b,14,y+8,i,sel?abyss:i==0?lemon:a,sel?a:abyss);
        b.text(27,y+5,mainItems[i],txt);
        if(!i)b.text(79,y+5,g.settings.game.started&&!g.settings.game.over()?"ИГРА >":"1-4 >",sel?abyss:lemon);
        else if(sel)b.text(119,y+5,">",abyss);
    }
    foot(b,"9/0 ВЫБОР   H ПОМОЩЬ");
}
inline void specLine(Screen& b,const Spec& plan,int y,Ink ink){
    char label[72];plan.formula(label,sizeof(label));int len=b.length(label);
    if(len<=22)b.center(y,label,ink);
    else{
        int div=19;while(div>4&&label[div]!='+')--div;
        char tmp=label[div];label[div]=0;b.center(y-4,label,ink);label[div]=tmp;
        b.center(y+5,label+div,ink);
    }
}
inline void badge(Screen& b,int x,int y,int n,bool hold,Ink c){
    if(hold){rectRound(b,x-11,y-2,22,12,c);locked(b,x-5,y+4,abyss);b.number(x+5,y,n,abyss);}
    else b.number(x,y,n,mist);
}
inline void tray(Screen& b,const Arcade& g){
    auto& p=g.plan;auto& res=g.rolled;
    int count=p.count();Ink a=g.s.a;
    char str[72];
    bar(b,ruleNames[p.rule],a,count,maxDice);
    specLine(b,p,28,ice);
    space(b,40,161,g.frame,a);
    bool showing=g.result&&!g.busy();
    int cols=count==1?1:count<=4?2:count<=9?3:count<=16?4:count<=20?5:6;
    int rows=(count+cols-1)/cols;
    int cell=118/rows;
    int radius=count==1?51:count==2?32:count<=4?26:count<=6?21:count<=9?18:count<=16?14:count<=20?13:10;
    for(int i=0;i<count;++i){
        int row=i/cols,lane=i%cols,amount=minI(cols,count-row*cols);
        int x=(2*lane+1)*135/(2*amount),y=40+cell*row+cell/2;
        int side=p.sideAt(i),val=g.result?res.value[i]:side;
        if(!g.result&&(p.rule==Percent||p.rule==Fudge))val=0;
        bool hold=g.locks&(1u<<i),keep=!showing||(res.used&(1u<<i));
        int group=0,index=i;
        while(group<groups-1&&index>=p.part[group].count){index-=p.part[group].count;group++;}
        Ink color=group?colors[(g.settings.theme+group+1)%6]:a;
        if(p.rule==Versus)color=i?coral:aqua;
        if(!keep)color=mist;
        if(hold)color=lemon;
        if(showing&&res.extra[i])color=coral;
        if(side==6&&val>6)side=12;
        g.toss.draw(b,i,x,y,radius,side,val,color,p.rule==Fudge,p.rule==Percent&&i==0);
        if(hold)locked(b,x+radius*2/3,y-radius*2/3,lemon);
        if(!keep)b.line(x-radius/2,y+radius/2,x+radius/2,y-radius/2,coral);
        if(showing&&res.extra[i])b.text(x-radius+1,y-radius+1,"!",lemon);
    }
    if(!g.result){
        if(p.target())snprintf(str,sizeof(str),"%s %u",p.rule==Under?"ПОРОГ":p.rule==Hits?"ОТ":"ОСТАВИТЬ",unsigned(p.arg));
        else snprintf(str,sizeof(str),"%s",actionInfo[p.rule]);
        b.center(170,str,plain);b.center(190,"БРОСОК",a,2);
    }else if(g.busy())b.center(181,"...",a,2);
    else{
        auto word=res.word();
        if(p.rule==Under||p.rule==Versus)snprintf(str,sizeof(str),"%s  %+d",word,res.total);
        else if(word)snprintf(str,sizeof(str),"%s",word);
        else snprintf(str,sizeof(str),"%d",res.total);
        big(b,166,str,ice,b.length(str)<=7?3:2);
        if(p.rule==Burst)snprintf(str,sizeof(str),res.capped?"ЛИМИТ 32":"ДОП. БРОСКИ  %d",res.bonusRolls);
        else if(p.rule==Hits)snprintf(str,sizeof(str),"УСПЕХ ОТ %u  /  %d",unsigned(p.arg),count);
        else if(p.rule==High||p.rule==Low)snprintf(str,sizeof(str),"В ЗАЧЕТЕ %u ИЗ %d",unsigned(p.arg),count);
        else if(p.rule==Under)snprintf(str,sizeof(str),"ПОРОГ %u",unsigned(p.arg));
        else if(g.locks)snprintf(str,sizeof(str),"УДЕРЖАНО %d  X СБРОС",bits(g.locks));
        else if(count>8)snprintf(str,sizeof(str),"G КОСТИ %d-%d",1+8*g.section,minI(count,8*g.section+8));
        else snprintf(str,sizeof(str),"%s",count==1?"T ДЕТАЛИ":"1-8 ДЕРЖАТЬ  T ДЕТАЛИ");
        b.center(194,str,a);
    }
    if(p.count()==p.part[0].count&&p.rule==Sum)b.center(209,",/L ГРАНИ  9/0 КОСТИ",plain);
    else b.center(209,"T ДЕТАЛИ   Q НАЗАД",plain);
    foot(b,"SPACE БРОСОК  E ПРАВКА");
}
inline void presets(Screen& b,const Arcade& g){
    int i=g.preset;Ink a=g.s.a;
    bar(b,"НАБОРЫ",a,i+1,readyCount+slots);
    space(b,19,91,g.frame,purple);
    bool exists=i<readyCount||(g.settings.occupied&(1u<<(i-readyCount)));
    Spec p=i<readyCount?ready[i].plan:g.settings.saved[i-readyCount];
    int n=minI(p.count(),3);
    if(exists){
        for(int j=0;j<n;j++){
            int d=p.sideAt(j),v=p.rule==Fudge?j-1:p.rule==Percent?0:d;
            int x=(2*j+1)*135/(2*n);
            solid(b,x,45+int(2*sinf(.05f*g.frame+j)),n==3?22:26,d,v,j?colors[(g.settings.theme+j)%6]:a,-.25f,.19f,.09f,true,p.rule==Fudge,p.rule==Percent&&!j);
        }
        specLine(b,p,79,ice);
    }else b.center(51,"ПУСТОЙ СЛОТ",plain);
    int base=bound(i-3,0,readyCount+slots-7);
    for(int j=base;j<base+7;j++){
        char title[42];
        if(j<readyCount)snprintf(title,sizeof(title),"%s",ready[j].name);
        else snprintf(title,sizeof(title),"МОЙ НАБОР %d",j-readyCount+1);
        selectRow(b,94+18*(j-base),17,title,j==i?">":nullptr,a,j==i);
    }
    foot(b,"9/0 ВЫБОР  SPACE OK");
}
inline void editor(Screen& b,const Arcade& g){
    Ink a=g.s.a;bar(b,"КОНСТРУКТОР",a,g.draft.count(),maxDice);
    auto& p=g.draft;
    specLine(b,p,30,ice);
    char str[24];int field=g.changeField;
    for(int j=0;j<4;j++){
        int y=43+j*20;
        b.number(10,y+5,j+1,mist);
        for(int k=0;k<2;k++){
            bool active=field==2*j+k;
            int x=20+k*54;
            rectRound(b,x,y,51,17,active?a:plate);
            snprintf(str,sizeof(str),k?"D%d":"%d X",int(k?p.part[j].side:p.part[j].count));
            b.center(y+5,str,active?abyss:p.part[j].count?ice:mist,1,x+25);
        }
    }
    selectRow(b,124,17,"РЕЖИМ",ruleNames[p.rule],a,field==8);
    snprintf(str,sizeof(str),"%d",int(p.arg));
    selectRow(b,142,17,p.rule==High||p.rule==Low?"ОСТАВИТЬ":"ПОРОГ",p.target()?str:"-",a,field==9);
    snprintf(str,sizeof(str),"%+d",int(p.mod));selectRow(b,160,17,"ПОПРАВКА",str,a,field==10);
    snprintf(str,sizeof(str),"%d %s",g.slot+1,g.settings.occupied&(1u<<g.slot)?"ЕСТЬ":"ПУСТО");
    selectRow(b,178,17,"СЛОТ",str,a,field==11);
    b.center(199,"N ЧИСЛО    F ЗАПИСЬ",a);b.center(211,"9/0 СТРОКА  ,/L + -",plain);
    foot(b,"SPACE ИГРАТЬ  X СБРОС");
}
inline void history(Screen& b,const Arcade& g){
    Ink a=g.s.a;int i=g.age,total=g.log.size;
    bar(b,"ИСТОРИЯ",a,i+1,total);
    int base=bound(i-4,0,maxI(0,total-10));
    for(int n=base;n<minI(total,base+10);n++){
        auto& t=g.log.get(n);char str[64],result[24];
        t.spec.formula(str,sizeof(str));
        if(t.spec.rule!=Sum||b.length(str)>12)snprintf(str,sizeof(str),"%s",ruleNames[t.spec.rule]);
        if(t.word()&&t.spec.rule!=Under&&t.spec.rule!=Versus)snprintf(result,sizeof(result),"%s",t.word());
        else snprintf(result,sizeof(result),"%d",t.total);
        selectRow(b,24+18*(n-base),17,str,result,a,n==i);
    }
    b.center(210,"ПОСЛЕДНИЕ 32 БРОСКА",mist);foot(b,"SPACE ОТКРЫТЬ   Q МЕНЮ");
}
inline void detail(Screen& b,const Arcade& g){
    const auto& t=g.backTo==Tray?g.rolled:g.log.get(g.age);auto& p=t.spec;
    Ink a=g.s.a;int n=p.count(),base=g.inspect*8;
    bar(b,ruleNames[p.rule],a,g.inspect+1,(n+7)/8);
    specLine(b,p,31,ice);
    for(int j=base;j<minI(n,base+8);++j){
        int y=45+(j-base)*17;bool used=t.used&(1u<<j);
        b.number(13,y+4,j+1,gray,1,2);
        char q[20];snprintf(q,sizeof(q),"D%d",p.sideAt(j));b.text(29,y+4,q,plain);
        if(t.extra[j])b.text(68,y+4,"!",coral);
        if(p.rule==Percent&&j==0)snprintf(q,sizeof(q),"%d0",t.value[j]);
        else snprintf(q,sizeof(q),"%d",t.value[j]);
        b.text(113-b.length(q)*6,y+4,q,used?ice:mist);
        b.text(121,y+4,used?"+":"-",used?a:coral);
    }
    char info[36];snprintf(info,sizeof(info),"МОД %+d   СУММА %d",int(p.mod),t.raw);b.center(184,info,gray);
    b.number(67,199,t.total,a,2);
    foot(b,g.backTo==Tray?"Q НАЗАД  ,/L СТРАНИЦА":"SPACE ВЗЯТЬ НАБОР");
}
inline void ribbon(Screen& b,int x,int y,int r,Ink a){
    b.disc(x,y,r+2,dim(a,14));b.disc(x,y,r,a);b.ring(x,y,r-2,dim(a,22));
    star(b,x,y,4,abyss);
}
inline void lobbyScreen(Screen& b,const Arcade& g){
    Ink a=g.s.a;bar(b,"ЯЦЫ",a);auto& t=g.settings.lobby;
    space(b,18,70,g.frame,purple);
    for(int i=0;i<5;i++){
        int y=43+rnd(2*sinf(.042f*g.frame+i*.9f));
        solid(b,15+i*26,y,15,6,6,colors[(i+g.settings.theme)%6],-.22f,-.21f,-.15f+.07f*i,true);
    }
    char n[32];snprintf(n,sizeof(n),"%d",t.seats);
    selectRow(b,73,18,"УЧАСТНИКИ",n,a,g.line==0);
    selectRow(b,92,18,"РАУНДЫ",t.shortGame?"БЛИЦ 9":"ЯЦЫ 15",a,g.line==1);
    for(int j=0;j<t.seats;++j){
        int y=112+19*j;
        if(t.role[j])snprintf(n,sizeof(n),"P%d",j+1);
        else t.title(n,sizeof(n),j);
        selectRow(b,y,18,n,roles[t.role[j]],a,g.line==j+2);
        b.box(3,y+1,3,16,colors[j]);
    }
    b.center(194,"9/0 РЯД  ,/L ВЫБОР",plain);b.center(208,"N ИМЯ   H ПРАВИЛА",a);
    foot(b,"SPACE НАЧАТЬ  Q НАЗАД");
}
inline void continueScreen(Screen& b,const Arcade& g){
    const auto& m=g.settings.game;Ink a=g.s.a;
    bar(b,"ЯЦЫ",a,minI(m.round()+1,m.rounds()),m.rounds());
    char n[32];b.center(27,m.over()?"ПАРТИЯ ЗАВЕРШЕНА":"СОХРАНЕННАЯ ИГРА",lemon);
    for(int i=0;i<m.table.seats;i++){
        int y=47+19*i;m.table.title(n,sizeof(n),i);
        b.box(7,y,3,10,colors[i]);b.text(15,y+2,n,ice);
        if(!m.over()&&i==m.seat())b.text(74,y+2,"ХОД",a);
        b.number(116,y+2,m.cards[i].total(),colors[i]);
    }
    for(int i=0;i<3;i++)selectRow(b,132+24*i,21,i==0?(m.over()?"РЕЗУЛЬТАТЫ":"ПРОДОЛЖИТЬ"):i==1?"ТАБЛИЦА":"НОВАЯ ПАРТИЯ",nullptr,a,i==g.option);
    b.center(209,"9/0 ВЫБОР",mist);foot(b,"SPACE OK   Q МЕНЮ");
}
inline void fiveMini(Screen& b,const Match& m,int y){
    for(int i=0;i<5;i++)flatDie(b,21+i*23,y,17,m.values[i],m.locks&(1<<i)?lemon:ice);
}
inline void tableTop(Screen& b,const Match& m){
    for(int j=0;j<m.table.seats;++j){
        int x=(2*j+1)*135/(m.table.seats*2),width=130/m.table.seats;
        bool active=j==m.seat();
        int y=21;
        if(active)rectRound(b,x-width/2,y,width,15,colors[j]);
        else rectRound(b,x-width/2,y,width,15,plate);
        b.number(x,y+4,m.cards[j].total(),active?abyss:colors[j]);
    }
}
inline void boardPlay(Screen& b,const Arcade& g){
    auto& m=g.settings.game;
    int player=m.seat();Ink a=colors[player];char title[48];
    m.table.title(title,sizeof(title),player);
    bar(b,title,a,m.round()+1,m.rounds());tableTop(b,m);
    space(b,39,158,g.frame,a);
    if(!m.throws){
        for(int i=0;i<5;i++){
            int y=65+ir(4*sinf(.05f*g.frame+i*1.1f));
            solid(b,15+i*26,y,15,6,i+1,a,-.26f,-.22f,-.2f+.1f*i,true);
        }
        big(b,96,title,a,2);
        b.center(127,m.bot()?roles[m.table.role[player]]:"ВАШ ХОД",ice);
        if(m.turn&&g.lastCell>=0){
            int p=m.recent();
            m.table.title(title,sizeof(title),p);
            b.center(165,title,colors[p]);
            snprintf(title,sizeof(title),"%s  +%d",cats[g.lastCell],m.cards[p].mark[g.lastCell]);b.center(180,title,plain);
        }else b.center(172,m.table.shortGame?"БЛИЦ  /  9 РАУНДОВ":"ЯЦЫ  /  15 РАУНДОВ",plain);
        b.center(202,m.bot()?"ХОД БОТА":"SPACE БРОСОК",a);
        foot(b,"T ТАБЛИЦА   Q МЕНЮ");
        return;
    }
    for(int i=0;i<5;i++){
        bool hold=m.locks&(1<<i);
        int x=i<3?24+i*43:45+(i-3)*45,y=i<3?62:121;
        g.toss.draw(b,i,x,y,23,6,m.values[i],hold?lemon:a);
        badge(b,x,y+19,i+1,hold,lemon);
    }
    snprintf(title,sizeof(title),"БРОСОК %d/3",m.throws);
    b.text(6,164,title,ice);
    for(int i=0;i<3;i++)rectRound(b,91+i*13,164,9,7,i<m.throws?a:lineInk);
    if(g.busy())b.center(192,"...",a,2);
    else if(m.bot()){
        if(g.decision>=0&&g.decision<Cells){
            snprintf(title,sizeof(title),"%s +%d",cats[g.decision],m.points(g.decision));b.center(186,title,lemon);
        }else b.center(186,"БОТ ВЫБИРАЕТ",a);
        b.center(207,"SPACE УСКОРИТЬ",plain);
    }else{
        bool scoring=m.throws==3||m.locks==31;
        if(m.throws==3)b.center(182,"БРОСКИ ЗАКОНЧИЛИСЬ",mist);
        else b.center(182,"1-5 ДЕРЖАТЬ  X СБРОС",plain);
        rectRound(b,5,197,125,20,a);
        b.center(204,scoring?"SPACE ВЫБРАТЬ ОЧКИ":"SPACE ЕЩЕ ENTER СЧЕТ",abyss);
    }
    foot(b,"T ТАБЛИЦА   Q МЕНЮ");
}
inline void scoringList(Screen& b,const Arcade& g){
    const auto& m=g.settings.game;int seat=m.seat();Ink a=colors[seat];
    bar(b,"ЗАПИСАТЬ",a,m.round()+1,m.rounds());
    fiveMini(b,m,34);
    Hand h;h.read(m.values);
    int base=bound(g.row-4,m.first(),Cells-9);
    for(int i=base;i<base+9;++i){
        int y=49+(i-base)*16;
        char value[22];int p=m.cards[seat].mark[i];
        if(p<0){
            snprintf(value,sizeof(value),"+%d",h.value[i]);
            selectRow(b,y,15,cats[i],value,a,i==g.row);
        }else{
            b.text(7,y+4,cats[i],dim(mist,20));b.number(115,y+4,p,mist);locked(b,96,y+7,mist);
        }
    }
    b.center(198,what[g.row],a);
    int score=m.cards[seat].total()+h.value[g.row];
    int up=m.cards[seat].upper()+(g.row<6?h.value[g.row]:0);
    if(up>=63&&!m.cards[seat].bonus())score+=50;
    char total[48];snprintf(total,sizeof(total),"ИТОГО %d",score);
    b.center(211,total,ice);foot(b,"9/0  ENTER OK  Q НАЗАД");
}
inline void sheet(Screen& b,const Arcade& g){
    auto& m=g.settings.game;int slot=g.inspect;
    char txt[28];m.table.title(txt,sizeof(txt),slot);
    bar(b,txt,colors[slot],minI(m.round()+1,m.rounds()),m.rounds());
    int w=88/m.table.seats;
    auto col=[w](int i){return 46+i*w+w/2;};
    for(int j=0;j<m.table.seats;++j){
        if(slot==j)b.box(col(j)-w/2,20,w,198,plate);
        snprintf(txt,sizeof(txt),"%s%d",m.table.role[j]?"B":"P",j+1);
        b.center(22,txt,colors[j],1,col(j));
    }
    int y=34;
    for(int r=m.first();r<Cells;++r){
        b.text(4,y,brief[r],r<6?plain:ice);
        for(int j=0;j<m.table.seats;j++){
            int n=m.cards[j].mark[r];
            if(n<0)b.center(y,"-",lineInk,1,col(j));
            else b.number(col(j),y,n,n?colors[j]:coral);
        }
        y+=m.table.shortGame?17:10;
        if(r==5){
            b.box(3,y-1,129,1,lineInk);b.text(4,y+1,"ВЕРХ",lemon);
            for(int j=0;j<m.table.seats;++j)b.number(col(j),y+1,m.cards[j].upper(),lemon);
            y+=11;
        }
    }
    if(!m.table.shortGame){
        b.text(4,196,"БОНУС",lemon);for(int j=0;j<m.table.seats;++j)b.number(col(j),196,m.cards[j].bonus(),lemon);
    }
    b.box(2,206,131,1,lineInk);b.text(4,211,"ИТОГ",ice);
    for(int j=0;j<m.table.seats;++j)b.number(col(j),211,m.cards[j].total(),colors[j]);
    foot(b,",/L ИМЯ    Q НАЗАД");
}
inline void endScreen(Screen& b,const Arcade& g){
    auto& m=g.settings.game;int win=m.top();Ink a=colors[win];
    bar(b,"ФИНИШ",a);space(b,18,95,g.frame,a);
    ribbon(b,67,41,15,lemon);
    for(int j:{-1,1}){
        star(b,67+j*31,45,3,lemon);star(b,67+j*44,33,1,ice);
    }
    char txt[48];m.table.title(txt,sizeof(txt),win);
    b.center(65,m.winners()>1?"НИЧЬЯ":m.table.seats==1?"РЕЗУЛЬТАТ":"ПОБЕДА",lemon);
    if(m.winners()>1||m.table.seats==1)snprintf(txt,sizeof(txt),"%d",m.cards[win].total());
    big(b,77,txt,ice,2);
    int order[4]={0,1,2,3};
    for(int i=0;i<m.table.seats;++i)for(int j=i+1;j<m.table.seats;j++)
        if(m.cards[order[j]].total()>m.cards[order[i]].total()){int k=order[j];order[j]=order[i];order[i]=k;}
    for(int i=0;i<m.table.seats;++i){
        int id=order[i],y=104+19*i;m.table.title(txt,sizeof(txt),id);
        b.box(6,y,3,10,colors[id]);b.text(17,y+2,txt,ice);b.number(113,y+2,m.cards[id].total(),colors[id]);
    }
    snprintf(txt,sizeof(txt),"РЕКОРД ЛЮДЕЙ %d",int(g.settings.record[m.table.shortGame]));b.center(188,txt,lemon);
    b.center(208,"N НОВАЯ ПАРТИЯ",plain);foot(b,"T ТАБЛИЦА   Q МЕНЮ");
}
inline void help(Screen& b,const Arcade& g){
    Ink a=g.s.a;
    const char* labels[]={"КЛАВИШИ","ЯЦЫ","КОСТИ","СБОРКА"};
    bar(b,labels[g.guide],a,g.guide+1,4);
    static const char* text[][12]={
        {"9/0  ВВЕРХ И ВНИЗ",",/L  ВЛЕВО И ВПРАВО","SPACE / ENTER  ВЫБОР","Q  НАЗАД ИЛИ МЕНЮ","SPACE  БРОСОК","ИЛИ ВСТРЯХНИ","C  СМЕНА ЦВЕТА","M  ГРОМКОСТЬ","B  ЯРКОСТЬ","V  СКОРОСТЬ","T  СЧЕТ ИЛИ ДЕТАЛИ","H  СПРАВКА"},
        {"ДО 4 ЗА ОДНИМ ADV","N  ИМЯ В НАСТРОЙКЕ","SPACE  ПЕРВЫЙ БРОСОК","1-5  ДЕРЖАТЬ КОСТЬ","SPACE  БРОСИТЬ ЕЩЕ","ДО 3 БРОСКОВ ЗА ХОД","ENTER  ВЫБРАТЬ ОЧКИ","КАЖДАЯ СТРОКА 1 РАЗ","ВЕРХ 63 ДАЕТ +50","БЛИЦ БЕЗ ВЕРХА","T  ОБЩАЯ ТАБЛИЦА","Q  СОХРАНИТЬ И ВЫЙТИ"},
        {",/L  ГРАНИ КОСТЕЙ","9/0  ИХ КОЛИЧЕСТВО","I/K  ПОПРАВКА + И -","1-8  ДЕРЖАТЬ","G  8 СЛЕДУЮЩИХ","X  СБРОС УДЕРЖАНИЯ","T  ВСЕ ЗНАЧЕНИЯ","E  СВОЯ ФОРМУЛА","НАБОРЫ  ОСОБЫЕ КОСТИ","ВО ВЗРЫВЕ ДО 32 ДОП.","БРОСКОВ НА КОСТЬ","ИСТОРИЯ ДО РЕСТАРТА"},
        {"ДО 4 ГРУПП КОСТЕЙ","ВСЕГО ДО 24 КОСТЕЙ","9/0  ПЕРЕЙТИ К ПОЛЮ",",/L  ИЗМЕНИТЬ","I/K  ШАГ В ЕДИНИЦУ","N  ВВОД ЧИСЛА","ПЕРВОЕ ПОЛЕ  СКОЛЬКО","ВТОРОЕ  ЧИСЛО ГРАНЕЙ","ВЫБЕРИ РЕЖИМ И ПОРОГ","F  ЗАПИСАТЬ В СЛОТ","ГОТОВЫЕ НАБОРЫ ВНИЗУ","SPACE  ИГРАТЬ"}
    };
    for(int i=0;i<12;i++)b.center(27+i*16,text[g.guide][i],i%3==0?a:ice);
    foot(b,",/L СТРАНИЦА   H OK");
}
inline void options(Screen& b,const Arcade& g){
    const auto& c=g.settings;Ink a=colors[c.theme];bar(b,"НАСТРОЙКИ",a);
    for(int i=0;i<6;i++)b.disc(17+i*20,42,i==c.theme?8:4,colors[i]);
    char vol[8],light[8];snprintf(vol,sizeof(vol),"%d/4",c.volume);snprintf(light,sizeof(light),"%d/4",c.light+1);
    const char* keys[]={"ЦВЕТ","ГРОМКОСТЬ","ЯРКОСТЬ","БРОСОК","ВЗМАХ","LED"};
    const char* modes[]={"ПЛАВНО","БЫСТРО","МИГОМ"};
    const char* sense[]={"ВЫКЛ","ОБЫЧНЫЙ","ЛЕГКИЙ"};
    const char* v[]={palette[c.theme],vol,light,modes[c.speed],g.sensor?sense[c.shake]:"НЕТ IMU",c.led?"ВКЛ":"ВЫКЛ"};
    for(int i=0;i<6;++i)selectRow(b,67+21*i,20,keys[i],v[i],a,i==g.line);
    b.center(201,"H  ВСЕ КЛАВИШИ",a);foot(b,"9/0 РЯД  ,/L ВЫБОР");
}
inline void Arcade::render(Screen& b,Input)const{
    b.clear(abyss);
    switch(page){
        case Home:menu(b,*this);break;
        case Tray:tray(b,*this);break;
        case Presets:presets(b,*this);break;
        case Builder:editor(b,*this);break;
        case HistoryList:history(b,*this);break;
        case Detail:detail(b,*this);break;
        case Options:options(b,*this);break;
        case Guide:help(b,*this);break;
        case Setup:lobbyScreen(b,*this);break;
        case ContinueMenu:continueScreen(b,*this);break;
        case Turn:boardPlay(b,*this);break;
        case Pick:scoringList(b,*this);break;
        case Sheet:sheet(b,*this);break;
        case Final:endScreen(b,*this);break;
        case Replace:
            bar(b,"НОВАЯ ПАРТИЯ",coral);b.center(68,"ЗАМЕНИТЬ ТЕКУЩУЮ",ice);
            b.center(85,"ПАРТИЮ?",lemon);
            selectRow(b,125,23,"НАЗАД",nullptr,aqua,!option);
            selectRow(b,151,23,"НАЧАТЬ ЗАНОВО",nullptr,coral,option);
            foot(b,"9/0 ВЫБОР   SPACE OK");break;
        case CrossOut:
            bar(b,"НОЛЬ ОЧКОВ",coral);fiveMini(b,settings.game,55);
            b.center(96,"ЗАЧЕРКНУТЬ СТРОКУ?",ice);b.center(120,cats[row],lemon);
            b.center(166,"ENTER ДА",coral);foot(b,"Q  ВЕРНУТЬСЯ");break;
        case DigitsEdit:
            bar(b,"ВВЕСТИ ЧИСЛО",s.a);
            b.center(53,changeField==9?"ПОРОГ":changeField==10?"ПОПРАВКА":changeField%2?"ГРАНЕЙ ОТ 2 ДО 1000":"КОЛИЧЕСТВО",plain);
            if(digitCount)b.number(67,94,typed,s.a,3);else b.center(94,"-",s.a,3);
            b.center(151,"0-9 ЦИФРЫ  X ЗАНОВО",ice);foot(b,"ENTER OK    Q ОТМЕНА");break;
        case NameEdit:
            bar(b,"ИМЯ ИГРОКА",s.a);b.center(58,"ДО 6 СИМВОЛОВ",plain);
            b.center(101,nameBuffer[0]?nameBuffer:"-",colors[seatName],3);
            b.center(153,"A-Z   0-9",ice);b.center(176,"SPACE ОТМЕНА",plain);foot(b,"ENTER OK  DEL СТЕРЕТЬ");break;
    }
    if(notice>0){b.box(0,222,W,18,s.a);b.center(227,note,abyss);}
}
} // namespace dice
