#pragma once
namespace rift {
inline void footer(Screen& b,const char* line){
    b.box(0,122,W,13,black);b.box(0,122,W,1,steel);b.center(125,line,cream);
}
inline void header(Screen& b,const char* line,const char* right="RIFT"){
    b.box(0,0,W,15,black);b.box(0,14,W,1,cherry);b.box(4,4,3,7,scarlet);
    b.text(12,4,line,ice);b.text(235-b.length(right)*6,4,right,gold);
}
inline void logo(Screen& b,int x,int y,int t){
    // Slashed, bevelled wordmark.
    constexpr int letters[]={0xE9EA9,0xF666F,0xF8E88,0xF6666};
    for(int pass=0;pass<2;pass++)for(int j=0;j<25;j++){
        Ink c=pass?(j<11?mix(ice,fog,j*2):j==11?ice:mix(scarlet,gold,j-5)):black;
        if(pass&&abs((t%145)-j)<2)c=cream;
        for(int i=0;i<4;i++)for(int k=0;k<4;k++){
            bool on=(letters[i]>>(19-j/5*4-k))&1;
            if(on)b.box(x+24*i+5*k+(24-j)/4-1+pass,y+j-pass,8-pass*3,3-pass*2,c);
        }
    }
    b.line(x+41,y+30,x+66,y-5,ink);b.line(x+42,y+30,x+67,y-5,red);
    b.line(x+43,y+30,x+67,y-4,cream);
}
inline void card(Screen& b,int x,int y,int id,int d,int z){
    Ink a=cast[id].color;
    for(int i=0;i<13;i++)b.box(x-z*(i+4),y+z*(i+5),z*(2*i+9),z,mix(a,black,i*2));
    b.box(x-5*z,y+6*z,11*z,z,cast[id].light);
    face(b,x,y,id,d,z);
}
inline void attr(Screen& b,int x,int y,const char* name,int value,Ink c){
    b.text(x,y,name,fog);
    for(int i=0;i<10;i++)b.box(x+32+i*5,y+1,4,5,i<value?c:steel);
}
inline void booklet(Screen& b,int focus,int book){
    const auto& c=cast[focus];
    const char* title[]={"ПРИЁМЫ","УПРАВЛЕНИЕ","СЕРИИ","НА ДВОИХ","ШКАЛЫ"};
    char tmp[64];snprintf(tmp,sizeof(tmp),"%d / 5",book+1);
    header(b,title[book],tmp);
    if(book==0){
        face(b,26,38,focus,1,2);
        b.text(49,23,c.name,c.light,2);b.text(49,42,c.style,gray);
        b.text(151,30,"W S  БОЕЦ",fog);
        const char* lbl[]={"Y   ВНИЗ ВПЕРЁД J","T   ВНИЗ НАЗАД K","N   ПОЛНАЯ ШКАЛА","N   ПОСЛЕ НОКАУТА"};
        const char* val[]={c.spec1,c.spec2,"ПРЕДЕЛ",c.finalName};
        for(int i=0;i<4;i++){
            int y=59+i*15;b.box(6,y-3,228,13,i%2?panel:coal);
            b.text(11,y,lbl[i],ice);b.text(125,y,val[i],i==3?gold:c.light);
        }
    }else{
        static constexpr const char* guide[][8]={
          {"A D    ШАГ ВЛЕВО И ВПРАВО","W S    ПРЫЖОК И ПРИСЕД","E      БЕГ ВПЕРЁД","J K    БЫСТРЫЙ И СИЛЬНЫЙ УДАР РУКОЙ","U I    БЫСТРЫЙ И СИЛЬНЫЙ УДАР НОГОЙ","L      БЛОК  /  O  БРОСОК","P      ПАУЗА  /  M  ЗВУК","C      МАНЕКЕН  /  R  СБРОС В ЗАЛЕ"},
          {"J J K I   СЕРИЯ ВБЛИЗИ","J K Y     СВЯЗКА С ПРИЁМОМ","S + K     АППЕРКОТ","S + I     ПОДСЕЧКА","W D I     УДАР В ПРЫЖКЕ ВПРАВО","S + L     НИЖНИЙ БЛОК","ЛОВИ УДАР В МОМЕНТ НАЖАТИЯ L","БРОСОК ЛОМАЕТ ЗАЩИТУ ВБЛИЗИ"},
          {"ИГРОК 1         ИГРОК 2","W A S D         ; , . /    ДВИЖЕНИЕ","E               M          БЕГ","F G             J K        РУКИ","R T             U I        НОГИ","V C             L O        БЛОК БРОСОК","X               N          ПРЕДЕЛ","ПРИЁМЫ ЧЕРЕЗ ВНИЗ ВПЕРЁД ИЛИ НАЗАД"},
          {"КРАСНАЯ СВЕРХУ    ЗДОРОВЬЕ","ЗЕЛЁНАЯ ВНИЗУ     ЗАПАС БЕГА","ГОЛУБАЯ           ПРОЧНОСТЬ БЛОКА","ЦВЕТ БОЙЦА        ЭНЕРГИЯ ПРЕДЕЛА","ЗА УДАРЫ ЭНЕРГИЯ РАСТЁТ У ОБОИХ","НА MAX НАЖМИ N ДЛЯ СЕРИИ","ПОСЛЕ НОКАУТА ЕСТЬ 3 СЕКУНДЫ","НАЖМИ N ДЛЯ ФИРМЕННОГО ФИНАЛА"}
        };
        for(int i=0;i<8;i++){
            if(i%2==0)b.box(3,18+i*13,234,12,coal);
            b.text(8,20+i*13,guide[book-1][i],i==0?gold:i%2?fog:ice);
        }
    }
    footer(b,"A D  СТРАНИЦЫ       H Q  НАЗАД");
}
inline void Game::render(Screen& b)const{
    b.clear(ink);int t=time;
    auto& tr=settings.save;char line[96]={};
    if(page==Play||page==Paused||page==Leave){
        battle(b,fight,t,settings.get(Shake));
        if(page!=Play){
            b.box(17,37,206,62,black);b.rect(18,38,204,60,cherry);
            b.center(45,page==Paused?"ПАУЗА":"ВЫЙТИ ИЗ БОЯ?",gold,2);
            b.center(69,page==Paused?"J  ПРОДОЛЖИТЬ    H  ПРИЁМЫ":"J  В МЕНЮ     Q  НАЗАД",ice);
            b.center(83,page==Paused?"Q  ВЫХОД":"БОЙ ПРИДЁТСЯ НАЧАТЬ ЗАНОВО",fog);
        }
    }else if(page==Home){
        sky(b,0,124,rgb(20,7,23),rgb(170,21,30));
        for(int i=0;i<13;i++)b.line(57,85,i*17-53,0,i%3?rgb(84,17,35):cherry);
        b.disc(60,79,43,dim(scarlet,26));b.disc(60,79,41,amber);b.disc(60,79,39,black);
        for(int i=0;i<30;i++)b.box((i*37+t/7)%118,120-(t/2+73*i)%121,1,1+i%3,i%2?scarlet:gold);
        b.box(0,110,120,14,black);
        int showcase=(t/360)%6;
        Fighter a,r;a.id=2*showcase;r.id=2*showcase+1;
        Actor{b,33,113,1}.draw(a,t);Actor{b,85,113,-1}.draw(r,t);
        logo(b,12,12,t);label(b,60,2,"FREEzzz",cream);
        strip(b,60,41,"РАЗЛОМ",ice);
        for(int j=0;j<122;j++){
            int x=125-j/10;b.box(x,j,240-x,1,ink);b.dot(x,j,scarlet);
        }
        b.text(135,5,"RIFT",red);
        if(battery>=0){
            b.rect(214,5,20,7,fog);b.box(234,7,2,3,fog);
            b.box(216,7,16*low(battery,100)/100,3,battery>20?jade:red);
        }
        if(!settings.get(Volume))b.text(175,5,"MUTE",fog);
        for(int i=0;i<7;i++){
            int x=131-i,y=21+i*14;
            if(i==menu){
                b.box(x-3,y-3,240-x+3,13,cherry);b.box(x-3,y-3,3,13,red);
                b.text(x+3,y,">",gold);
            }
            b.text(x+14,y,modes[i],i==menu?ice:fog);
            if(i==0&&tr.live)b.text(228,y,"+",gold);
        }
        footer(b,"W S  МЕНЮ    J  ВЫБОР    H  ПРИЁМЫ");
    }else if(page==Pick){
        auto& c=cast[cursor];
        header(b,slot?(mode==Versus?"ИГРОК 2":"СОПЕРНИК"):"ВЫБЕРИ БОЙЦА",modes[mode]);
        for(int i=0;i<heroes;i++){
            int x=3+(i%4)*34,y=17+(i/4)*35;Ink v=cast[i].color;
            b.box(x,y,32,33,dim(v,cursor==i?20:7));
            for(int j=0;j<31;j+=4)b.box(x+1,y+1+j,30,1,dim(v,13));
            face(b,x+15,y+16,i,1,2);
            if(i==cursor){b.rect(x,y,32,33,gold);b.rect(x-1,y-1,34,35,(t/11)%2?red:cream);}
            if(slot&&i==hero){b.box(x,y,9,9,red);b.text(x+2,y+1,"1",ice);}
        }
        int x=188;
        b.center(19,c.name,c.light,1,x);
        Fighter f;f.id=cursor;Actor{b,x-2,92,-1}.draw(f,t);
        attr(b,146,94,"СИЛА",c.strength,scarlet);attr(b,146,104,"СКОР",c.speed,opal);attr(b,146,114,"БРОН",c.armor,gold);
        footer(b,"WASD  БОЕЦ    J  ВЫБОР    H  ПРИЁМЫ");
    }else if(page==Stage){
        arena(b,stage,t);header(b,"АРЕНА",modes[mode]);
        strip(b,120,23,arenaName[stage],gold);
        Fighter a,r;a.id=hero;r.id=foe;
        Actor{b,55,117,1}.draw(a,t);Actor{b,185,117,-1}.draw(r,t,0,hero==foe);
        label(b,120,64,"VS",ice,2);
        for(int i=0;i<6;i++)b.box(92+i*10,112,7,4,i==stage?gold:steel);
        footer(b,"A D  АРЕНА    J  В БОЙ    Q  НАЗАД");
    }else if(page==Book)booklet(b,focus,book);
    else if(page==Options){
        header(b,"НАСТРОЙКИ");
        for(int i=0;i<parameters;i++){
            int y=19+i*11,n=settings.get(i);
            if(param==i){b.box(7,y-2,226,11,cherry);b.text(12,y,">",cream);}
            b.text(25,y,options[i],i==param?ice:fog);
            const char* v=line;
            if(i==Level)v=difficulties[n];
            else if(i==Music)v=tracks[n];
            else if(i==VoiceOn||i==Shake||i==Sparks)v=n?"ВКЛ":"ВЫКЛ";
            else snprintf(line,sizeof(line),"%d",i==Clock?durations[n]:i==Volume?n:n+1);
            b.center(y,v,i==param?gold:cream,1,175);
        }
        footer(b,"W S  ПУНКТ   A D  ЗНАЧЕНИЕ   Q  НАЗАД");
    }else if(page==Stats){
        header(b,"СТАТИСТИКА");
        auto& st=settings.stats[recordIndex];
        card(b,44,51,recordIndex,1,3);
        b.box(0,80,93,42,ink);b.center(86,cast[recordIndex].name,cast[recordIndex].light,1,45);
        const char* labels[]={"ПОБЕДЫ","ПОРАЖЕНИЯ","ДОБИВАНИЯ","ЛУЧШАЯ СЕРИЯ","ТИТУЛЫ","ВЫЖИВАНИЕ","ЛЕСТНИЦА"};
        unsigned vals[]={st.wins,st.losses,st.finishes,st.best,settings.clears,settings.survived,settings.topScore};
        for(int i=0;i<7;i++){
            int y=23+13*i+(i>=4?6:0);
            b.box(91,y-3,145,12,i%2?coal:panel);
            b.text(95,y,labels[i],i>=4?gold:fog);snprintf(line,sizeof(line),"%u",vals[i]);b.text(233-6*b.length(line),y,line,ice);
        }
        footer(b,"A D  БОЕЦ        Q  НАЗАД");
    }else if(page==Map){
        header(b,"ЛЕСТНИЦА",difficulties[tr.level]);
        for(int i=0;i<7;i++){
            int y=20+14*(6-i),id=tr.order[i];
            b.box(4,y-2,95,12,i==tr.tier?cherry:coal);
            b.number(13,y,i+1,i==6?gold:fog);b.text(23,y,cast[id].name,i==tr.tier?ice:i==6?gold:fog);
            if(i<tr.tier)b.text(88,y,"+",jade);
            else if(i==tr.tier)b.text(88,y,"<",cream);
        }
        b.center(23,"СЛЕДУЮЩИЙ БОЙ",fog,1,167);
        face(b,133,57,hero,1,2);face(b,201,57,foe,-1,2);
        label(b,167,51,"VS",gold,2);b.center(83,arenaName[stage],ice,1,167);
        snprintf(line,sizeof(line),"%u ОЧКОВ",unsigned(tr.points));b.center(102,line,gold,1,167);
        footer(b,"J  В БОЙ      H  ПРИЁМЫ     Q  МЕНЮ");
    }else if(page==Resume||page==Confirm){
        header(b,"ЛЕСТНИЦА");
        b.center(25,cast[tr.hero].name,gold,2);
        snprintf(line,sizeof(line),"СТУПЕНЬ %d / 7    %u ОЧКОВ",tr.tier+1,unsigned(tr.points));b.center(51,line,ice);
        if(page==Resume){
            b.center(78,choice?"ПРОДОЛЖИТЬ":"> ПРОДОЛЖИТЬ <",choice?gray:gold);
            b.center(95,choice?"> НОВАЯ ИГРА <":"НОВАЯ ИГРА",choice?gold:gray);
            footer(b,"W S  ВЫБОР    J  ДАЛЕЕ    Q  НАЗАД");
        }else{
            b.center(81,"ЗАМЕНИТЬ СОХРАНЕНИЕ?",cream);
            footer(b,"J  НОВАЯ ИГРА     Q  ОТМЕНА");
        }
    }else if(page==Over){
        bool win=fight.victor==0;
        bool title=mode==Ladder&&!tr.live;
        int star=fight.f[fight.victor].id;
        header(b,modes[mode],arenaName[stage]);
        b.center(20,title?"ЧЕМПИОН":mode==Versus?cast[star].name:win?"ПОБЕДА":"ПОРАЖЕНИЕ",title||win?gold:red,2);
        Fighter f;f.id=star;Actor{b,44,116,1}.draw(f,t,2);
        snprintf(line,sizeof(line),"%d  -  %d",fight.wins[0],fight.wins[1]);b.center(46,line,ice,2,155);
        snprintf(line,sizeof(line),"СЕРИЯ %d   УРОН %d",fight.best[0],fight.inflicted[0]);b.center(72,line,fog,1,155);
        if(mode==Ladder)snprintf(line,sizeof(line),"ОЧКИ %u",unsigned(tr.points));
        else if(mode==Survival)snprintf(line,sizeof(line),"ПОБЕД %d    HP %d",streak,win?carry:0);
        else snprintf(line,sizeof(line),"%s",fight.sealed?cast[star].finalName:cast[star].style);
        b.center(89,line,cream,1,155);
        if(mode==Versus)b.center(106,win?"ИГРОК 1":"ИГРОК 2",gold,1,155);
        footer(b,title?"J  В ГЛАВНОЕ МЕНЮ":mode==Ladder||mode==Survival?"J  ДАЛЕЕ     Q  В МЕНЮ":"J  РЕВАНШ     Q  В МЕНЮ");
    }
    if(noticeLeft)strip(b,120,104,notice,ice);
}
} // namespace rift
