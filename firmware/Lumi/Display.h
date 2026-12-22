#pragma once
#include "PalArt.h"

namespace lumi {
struct Panel:Studio{
    void header(const Game& g){
        const auto& p=g.pet();Ink c=g.color();
        box(0,0,W,49,navy);
        int z=length(p.name)>7?1:2;
        text(7,z==1?10:6,p.name,snow,z);
        coinCount(98,9,p.coins);
        const int values[]={p.food,p.joy,p.energy,p.clean};
        const Ink cs[]={honey,rose,pear,sky};
        const int ids[]={0,1,8,3};
        for(int i=0;i<4;i++){
            int x=9+(i%2)*65,y=28+(i/2)*13;
            icon(ids[i],x,y,1,cs[i]);
            bar(x+9,y-2,46,6,values[i],values[i]<=20?red:cs[i]);
        }
        box(0,48,135,1,dim(c,12));
    }
    void base(int y,Ink c){
        box(0,y,W,H-y,navy);
        box(0,y,W,1,dim(c,13));
    }
    void foot(const char* note,Ink c=fog){
        box(0,225,W,15,navy);center(229,note,c);
    }
    void tab(const char* title,Ink color){
        clear(navy);center(8,title,color,2);box(5,29,125,1,border);
    }
    void selection(int v,int n,Ink c,int y=219){
        int w=n*9;
        for(int i=0;i<n;++i)box(67-w/2+i*9,y,6,2,v==i?c:border);
    }
    void arrows(int y,Ink c){
        center(y,"<",c,1,9);center(y,">",c,1,125);
    }
    void toolbar(const Game& g){
        const auto& p=g.pet();
        base(174,g.color());
        int sel=g.cursor;
        center(180,p.sleeping&&sel<6?"РАЗБУДИТЬ":actions[sel],snow);
        arrows(180,g.color());
        for(int j=-2;j<=2;j++){
            int i=cycle(sel+j,8),x=67+j*25;
            const Ink c[]={honey,rose,lilac,sky,rgb(192,148,250),pear,gold,sky};
            if(j==0){
                round(x-14,191,29,29,g.color());round(x-12,193,25,25,rgb(35,34,67));
                icon(i,x-1,204,2,c[i]);
            }else{
                round(x-9,196,19,19,rgb(32,32,63));
                icon(i,x,205,1,c[i]);
            }
        }
        foot("A D  ПРОБЕЛ  H ПОМОЩЬ");
    }
    void living(const Game& g,const Input& in){
        const auto& p=g.pet();
        int place=g.view==Shop&&g.shopTab?g.choice:p.room;
        int gear=g.view==Shop&&!g.shopTab?g.choice:p.gear;
        garden(place,g.tickCount,p.seconds,p.sleeping,g.look*2);
        header(g);
        pal(g,gear);
        if(g.view==Living){
            toolbar(g);
            if(g.listen){
                label(54,"ПОЗОВИ МЕНЯ!",rose);bar(31,74,73,4,ir(in.wind*100),rose);
            }else if(!g.tipTime&&(g.tickCount%510<260||p.health<45||p.food<26||p.clean<23||p.energy<19))
                label(54,p.need(),p.sleeping?lilac:snow);
            if(!g.tipTime&&!g.listen&&p.health<50)icon(5,13,83,1,rose);
        }else if(g.view==Food){
            base(174,honey);
            const char* buffs[]={"+24 СЫТОСТЬ","+45 СЫТ. +8 ЗДОР.","+27 РАДОСТЬ"};
            Ink c=cost[g.choice]>p.coins?rose:honey;
            foodArt(22,120,g.choice,g.tickCount);
            label(54,buffs[g.choice],c);
            center(181,foodNames[g.choice],snow,2);arrows(185,c);
            if(cost[g.choice]){center(202,"ЦЕНА",fog,1,50);coinCount(76,202,cost[g.choice],c);}
            else center(202,"БЕСПЛАТНО",pear);
            selection(g.choice,3,c);
            foot("ПРОБЕЛ ДАТЬ   Q НАЗАД");
        }else if(g.view==Shop){
            base(174,g.color());
            label(54,g.shopTab?"E  ВЫБОР МЕСТА":"E  АКСЕССУАРЫ",g.color());
            center(180,g.shopTab?locations[g.choice]:costume[g.choice],snow);arrows(180,g.color());
            if(g.hasStyle())center(199,"В КОЛЛЕКЦИИ",pear);
            else {center(199,"КУПИТЬ",fog,1,47);coinCount(82,199,g.styleCost(),p.coins<g.styleCost()?rose:honey);}
            selection(g.choice,g.shopTab?3:6,g.color());
            foot("E РАЗДЕЛ  ПРОБЕЛ ОК");
        }
    }
    void incubator(const Game& g){
        auto c=g.color();auto& p=g.pet();int slot=g.save.active;
        garden(slot,g.tickCount,0,false,g.look);
        egg(slot,g.eggTaps,g.hatch,g.tickCount);
        box(0,0,W,49,navy);
        center(7,"FREEZZZ",c);center(23,p.name,snow,2);
        box(0,48,W,1,dim(c,17));
        char msg[40];snprintf(msg,sizeof(msg),"ГНЕЗДО %d / 3",slot+1);label(55,msg,c);
        base(174,c);center(181,g.hatch?"УЖЕ БЛИЗКО!":"ПРОБЕЛ  3 РАЗА",snow);
        for(int i=0;i<3;i++){int x=51+i*16;diamond(x,199,5,i<g.eggTaps?c:border);if(i<g.eggTaps)dot(x,198,ice);}
        center(212,"A D  ВЫБРАТЬ ЯЙЦО",c);
        foot("N ИМЯ   X ГНЁЗДА   H ?");
    }
    void list(const Game& g,bool nests){
        tab(nests?"ГНЁЗДА":"ИГРЫ",g.color());
        for(int i=0;i<3;i++){
            int y=38+i*52;
            bool sel=g.choice==i;
            Ink c=accent[i];
            round(5,y,125,45,sel?c:rgb(37,36,68));
            round(6,y+1,123,43,sel?rgb(39,44,77):rgb(24,25,53));
            int x=26;
            if(nests){
                auto& p=g.save.pet[i];
                if(p.stage)miniPal(x,y+24,i);else{oval(x,y+22,9,13,c);diamond(x,y+22,4,snow);}
                text(48,y+11,p.name,sel?ice:fog);
                const char* stages[]={"ЯЙЦО","МАЛЫШ","ПОДРОСТОК","ВЗРОСЛЫЙ"};
                text(48,y+26,stages[p.stage],c);
            }else{
                if(!i){star(x,y+20,honey,10);sparkle(x+9,y+29,snow);}
                else if(i==1){miniPal(x,y+21,g.save.active);box(x-11,y+35,22,2,pear);}
                else{neon(x,y+22,12,c);jewel(x+9,y+14,3,ice);}
                text(47,y+11,miniNames[i],sel?ice:fog);
                char s[32];snprintf(s,sizeof(s),"РЕКОРД %d",g.pet().best[i]);text(47,y+26,s,c);
            }
            if(sel)text(119,y+20,">",snow);
        }
        const char* desc[]={"ЛОВИ ЗВЁЗДЫ","ПРЫГАЙ ЧЕРЕЗ ШИПЫ","ПОПАДИ В СЕКТОР"};
        center(200,nests?"СПЯТ ВНЕ ИГРЫ":desc[g.choice],honey);
        foot("A D  ПРОБЕЛ   Q НАЗАД");
    }
    void profile(const Game& g){
        const auto& p=g.pet();
        tab("ДНЕВНИК",g.color());
        if(!g.book){
            const char* stageNames[]={"ЯЙЦО","МАЛЫШ","ПОДРОСТОК","ВЗРОСЛЫЙ"};
            miniPal(21,51,g.save.active);text(43,38,p.name,snow);text(43,53,stageNames[p.stage],g.color());
            char s[44];snprintf(s,sizeof(s),"ВОЗРАСТ %u Ч %02u М",unsigned(p.seconds/3600),unsigned(p.seconds/60%60));
            center(73,s,fog);
            const char* titles[]={"СЫТОСТЬ","РАДОСТЬ","ЭНЕРГИЯ","ЧИСТОТА","ЗДОРОВЬЕ","ДРУЖБА"};
            const int v[]={p.food,p.joy,p.energy,p.clean,p.health,p.bond};
            const Ink cols[]={honey,rose,pear,sky,red,lilac};
            for(int i=0;i<6;i++){
                int y=92+i*16;text(6,y,titles[i],snow);bar(60,y,45,6,v[i],cols[i]);number(119,y,v[i],cols[i]);
            }
            if(p.stage==3)center(194,forms[p.kind],honey);
            else{
                snprintf(s,sizeof(s),"%d/%d XP   %u/%d МИН",bound(int(p.xp),0,p.stage==1?24:90),p.stage==1?24:90,
                         unsigned(bound(p.seconds/60,0u,p.stage==1?5u:25u)),p.stage==1?5:25);
                center(194,s,honey);
            }
        }else{
            center(39,"ЖЕЛАНИЕ +4",honey);center(53,goals[p.wish],snow);
            char s[40];snprintf(s,sizeof(s),"ИСПОЛНЕНО %d",p.wishes);center(70,s,fog);
            for(int i=0;i<3;i++){
                const char* talents[]={"ЛАСКА","ИГРЫ","УХОД"};
                text(7,91+15*i,talents[i],accent[i]);
                bar(47,91+15*i,78,6,p.care[i]*100/(1+p.care[0]+p.care[1]+p.care[2]),accent[i]);
            }
            center(144,"РЕКОРДЫ",honey);
            for(int i=0;i<3;i++){
                text(7,159+i*14,miniNames[i],snow);number(113,159+i*14,p.best[i],g.color());
            }
        }
        selection(g.book,2,g.color(),211);foot("A D  ЛИСТАТЬ  Q НАЗАД");
    }
    void guide(const Game& g,const Input& in){
        tab("КЛАВИШИ",g.color());
        const char* rows[]={"A D  ВЫБОР","ПРОБЕЛ ИЛИ ENTER","Q  НАЗАД   S  ЗАПИСЬ","E  ЛАСКА   Z  СОН",
            "X  ГНЁЗДА  N  ИМЯ","V  ПОЗВАТЬ ГОЛОСОМ","P  ДНЕВНИК  1-8 МЕНЮ","M  ЗВУК    B  ЭКРАН","L  LED     T  НАКЛОН"};
        for(int i=0;i<9;i++)text(7,36+i*14,rows[i],i%2?snow:fog);
        box(6,164,123,1,border);
        text(7,174,"K  ЦЕНТР",snow);text(7,188,"I  ОСИ",fog);number(53,188,g.save.axis+1,g.color());
        ring(104,190,20,border);box(85,190,39,1,border);box(104,171,1,39,border);
        if(g.sense&&g.save.imu)jewel(ir(104+in.x*16),ir(190+in.y*16),3,g.color());
        else center(187,"ВЫКЛ",rose,1,104);
        char s[28];snprintf(s,sizeof(s),"АКБ %d%%",g.battery);text(7,206,g.battery<0?"LUMI":s,pear);
        foot("H  ВЕРНУТЬСЯ");
    }
    void typing(const Game& g){
        tab("ИМЯ",g.color());center(48,"ДО 8 СИМВОЛОВ",snow);
        center(62,"A-Z   0-9",fog);miniPal(67,94,g.save.active);
        round(10,118,115,31,rgb(43,42,77));center(126,g.editLength?g.editor:"...",g.color(),2);
        center(168,"DEL  СТЕРЕТЬ",fog);center(185,"ENTER  СОХРАНИТЬ",snow);
        foot("ПУСТОЕ ИМЯ - ОТМЕНА");
    }
    void play(const Game& g){
        auto& r=g.round;
        garden(g.pet().room,g.tickCount,g.pet().seconds,false,0,29);
        box(0,0,W,29,navy);
        number(25,6,r.score,snow,2,3);
        for(int i=0;i<3;i++)heart(90+i*16,13,r.hearts>i?rose:border);
        bar(5,23,125,4,(r.limit-r.frame)*100/r.limit,g.color());
        if(r.id==0){
            box(0,170,W,54,navy);
            for(auto& q:r.items)if(q.type){
                int x=ir(q.x),y=ir(q.y);
                if(q.type==1){
                    diamond(x,y,7,ink);star(x,y,honey,5);dot(x,y-8,ice);
                }else{disc(x,y,7,ink);disc(x,y,5,rose);line(x-2,y-2,x+2,y+2,navy);line(x+2,y-2,x-2,y+2,navy);}
            }
            int u=ir(r.x);
            if(!r.cool||r.cool%8>3)miniPal(u,201,g.save.active);
            round(u-12,182,25,6,r.flash?ice:honey);box(u-12,180,3,7,honey);box(u+10,180,3,7,honey);
            foot("A D ИЛИ НАКЛОН",sky);
        }else if(r.id==1){
            box(0,173,W,24,rgb(29,31,66));
            box(0,196,W,3,pear);box(0,199,W,26,navy);
            for(int i=0;i<9;i++)box(i*19-r.frame%19,200,12,2,dim(pear,12));
            if(!r.cool||r.cool%8>3)miniPal(29,184-ir(r.jump),g.save.active);
            for(auto& q:r.items)if(q.type){
                int x=ir(q.x);Ink c=q.type==2?fog:rose;
                for(int j=0;j<16;++j)box(x-j/2,179+j,1+j,1,c);
                box(x,186,1,6,ice);dot(x,193,ice);
            }
            foot("E  ПРОБЕЛ  ВСТРЯХНИ",pear);
        }else{
            box(0,174,W,50,navy);
            disc(67,121,58,ink);ring(67,121,58,border);
            for(int i=0;i<80;i++){
                V a=polar(i*tau/80,46);dot(ir(67+a.x),ir(121+a.y),fog);
            }
            for(int i=-38;i<=38;i++){
                V v=polar(r.target+.43f*i/38.f);
                seg(V{67,121}+v*40,V{67,121}+v*53,r.aligned()?pear:gold);
            }
            miniPal(67,120,g.save.active,r.cool);
            V q=polar(r.theta,46);jewel(ir(67+q.x),ir(121+q.y),5,ice);
            center(194,r.flash?"ТОЧНО!":r.cool?"МИМО":r.aligned()?"ЖМИ!":"ЛОВИ",r.cool?rose:r.aligned()?pear:honey,2);
            foot("ПРОБЕЛ В СЕКТОРЕ",sky);
        }
        if(r.frame<76)label(36,miniNames[r.id]);
    }
    void result(const Game& g){
        tab("ИТОГ",g.color());center(42,miniNames[g.round.id],snow);
        miniPal(67,78,g.save.active);
        number(67,105,g.round.score,honey,3);
        center(138,g.high?"НОВЫЙ РЕКОРД":"ЗАРАБОТАНО",g.high?pear:fog);
        coinCount(58,158,g.earned);center(185,"ПРОБЕЛ  ЕЩЁ РАЗ",snow);
        center(202,"A D  ДРУГАЯ ИГРА",g.color());foot("Q  ДОМОЙ");
    }
    void render(const Game& g,const Input& in={}){
        clear(navy);
        switch(g.view){
            case Egg:incubator(g);break;
            case Living:case Food:case Shop:living(g,in);break;
            case Help:guide(g,in);break;
            case Diary:profile(g);break;
            case Choose:case Nest:list(g,g.view==Nest);break;
            case Typing:typing(g);break;
            case Playing:play(g);break;
            case Results:result(g);break;
        }
        if(g.tipTime&&g.view!=Playing&&g.view!=Results&&g.view!=Typing)
            label(g.view==Help?206:g.view==Diary||g.view==Choose||g.view==Nest?201:54,g.tip,g.color());
    }
};
} // namespace lumi
