#pragma once
#include "Life.h"

namespace lumi {
struct Game{
    Family save{};
    Random rng{};
    Round round{};
    View view=Egg,from=Egg;
    Mood mood=Idle;
    uint32_t tickCount=0,idleTicks=0;
    int secondPart=0,battery=-1,eggTaps=0,hatch=0,cursor=0,choice=0,shopTab=0;
    int moodTime=0,tipTime=0,shakeLock=0,listen=0,voiceCount=0,foodType=0;
    int hz=0,duration=0,phrase=0,pitch=0,ledTime=0,earned=0,book=0;
    Ink lamp=sky;
    bool sense=true,needsSave=false,recenter=false,saveNow=false,high=false;
    char tip[64]{},editor[9]{};
    int editLength=0;
    float look=0,lookY=0;
    Pal& pet(){return save.pet[save.active];}
    const Pal& pet()const{return save.pet[save.active];}
    Ink color()const{return accent[save.active];}
    bool atHome()const{return view==Egg||view==Living;}
    void boot(uint32_t seed){
        if(!save.valid())save.fresh();
        rng.v=seed?seed:13;
        goHome();
    }
    void goHome(){
        view=pet().stage?Living:Egg;tipTime=listen=0;
        choice=0;
    }
    void tell(const char* msg,int frames=90){
        snprintf(tip,sizeof(tip),"%s",msg);tipTime=frames;
    }
    void tone(int note,int ms,Ink c){
        hz=note;duration=ms;lamp=c;ledTime=12;
    }
    void melody(int base,int length=3){
        pitch=base;phrase=length*7;tone(base,90,color());
    }
    void act(Mood m,int time,const char* msg){
        mood=m;moodTime=time;
        if(msg)tell(msg,time>135?135:time);
    }
    void music(){
        if(ledTime)--ledTime;
        if(phrase>0){
            --phrase;
            if(phrase==14)tone(pitch*5/4,79,pear);
            if(phrase==7)tone(pitch*3/2,80,honey);
            if(phrase==1)tone(pitch*2,110,rose);
        }
    }
    void persist(){needsSave=true;}
    void grow(){
        if(pet().grow()){
            act(Levelup,146,pet().stage==2?"Я ПОДРОС!":forms[pet().kind]);
            melody(498,4);pet().pay(10);persist();
        }
    }
    void wish(int what){
        auto& p=pet();
        if(p.wish!=what)return;
        p.wishes=bound(int(p.wishes)+1,0,9999);p.pay(4);p.learn(6,-1);adjust(p.bond,5);
        p.lastWish=p.seconds;p.wish=(p.wish+1+rng.pick(5))%6;
        if(p.wish==5&&p.coins<3)p.wish=0;
        tell("ЖЕЛАНИЕ +4",95);melody(500,3);
    }
    void born(){
        auto& p=pet();p.stage=1;p.wish=1;eggTaps=hatch=0;cursor=1;
        goHome();act(Awake,140,"ПРИВЕТ! Я ЗДЕСЬ");melody(440,4);
        persist();saveNow=true;
    }
    void food(int i){
        auto& p=pet();
        if(p.food>94&&(i==2||p.wish!=(i==1?5:0))){tell("Я УЖЕ СЫТ");return;}
        if(p.coins<cost[i]){tell("МАЛО ЗВЁЗД");return;}
        p.pay(-cost[i]);adjust(p.food,i==1?45:i==0?24:16);
        adjust(p.joy,i==2?27:4);adjust(p.clean,i==2?-9:-3);
        if(i==1){adjust(p.health,8);adjust(p.energy,7);}
        p.learn(i==0?4:6,2);foodType=i;
        goHome();act(Chew,90,advice[0]);melody(380,2);
        if(i!=2)wish(i==0?0:5);
        persist();
    }
    void cuddle(bool sound=false){
        auto& p=pet();
        bool ready=p.lastCuddle==0||(p.seconds+1-p.lastCuddle>=12)||p.wish==1;
        if(ready){
            p.lastCuddle=p.seconds+1;
            adjust(p.joy,10);adjust(p.bond,3);p.learn(4,0);persist();
        }
        act(sound?Song:Squish,85,sound?"Я ТЕБЯ СЛЫШУ!":"МУР-МУР!");
        melody(sound?580:432,2);wish(1);
    }
    void wash(){
        auto& p=pet();
        if(p.clean>=97&&p.wish!=3){tell("Я УЖЕ ЧИСТЫЙ");return;}
        if(!p.lastWash||p.seconds+1-p.lastWash>=24||p.wish==3){
            p.learn(4,2);p.lastWash=p.seconds+1;
        }
        p.clean=100;adjust(p.health,3);adjust(p.joy,4);
        act(Bath,135,advice[3]);melody(560);wish(3);persist();
    }
    void nap(){
        auto& p=pet();
        if(p.sleeping){
            p.sleeping=0;act(Awake,65,"ДОБРОЕ УТРО!");melody(390);
        }else{
            p.sleeping=1;p.napStart=p.seconds;
            act(Dream,90,advice[4]);tone(240,130,lilac);cursor=4;listen=0;
        }
        persist();
    }
    void treat(){
        auto& p=pet();
        if(p.health>=97){tell("Я ЗДОРОВ!");return;}
        adjust(p.health,38);p.learn(3,2);act(Heal,100,advice[5]);melody(520);persist();
    }
    void beginRound(int id){
        auto& p=pet();
        if(p.energy<8||p.health<18){
            goHome();tell(p.energy<8?"СНАЧАЛА ПОСПЛЮ":"МНЕ НУЖНО ЛЕЧЕНИЕ");return;
        }
        round.start(id);view=Playing;listen=tipTime=0;
        phrase=0;tone(660,65,color());
    }
    void finishRound(){
        auto& p=pet();
        high=round.score>p.best[round.id];if(high)p.best[round.id]=round.score;
        p.played=bound(int(p.played)+1,0,9999);
        earned=bound(round.score/2+1,1,18);p.pay(earned);
        p.learn(bound(2+round.score/2,2,16),1);
        adjust(p.joy,10+earned);adjust(p.food,-5);adjust(p.energy,-7);adjust(p.clean,-3);
        if(p.wish==2){wish(2);earned+=4;}
        melody(high?565:415,3);view=Results;persist();saveNow=true;
    }
    void enter(int key){
        auto& p=pet();
        cursor=key;choice=0;tipTime=listen=0;
        if(p.sleeping&&key<6){nap();return;}
        switch(key){
            case 0:view=Food;break;
            case 1:cuddle();break;
            case 2:view=Choose;break;
            case 3:wash();break;
            case 4:nap();break;
            case 5:treat();break;
            case 6:view=Shop;shopTab=0;choice=p.gear;break;
            case 7:view=Diary;book=0;break;
        }
    }
    bool hasStyle()const{return ((shopTab?pet().paths:pet().owned)&(1<<choice))!=0;}
    int styleCost()const{return shopTab?choice*9:price[choice];}
    void equip(){
        auto& p=pet();
        if(!hasStyle()){
            if(p.coins<styleCost()){tell("МАЛО ЗВЁЗД");tone(190,72,red);return;}
            p.pay(-styleCost());
            if(shopTab)p.paths|=1<<choice;else p.owned|=1<<choice;
        }
        if(shopTab)p.room=choice;else p.gear=choice;
        goHome();melody(544);act(Squish,72,"МНЕ НРАВИТСЯ!");persist();
    }
    void visit(int i,bool confirm=true){
        cursor=0;secondPart=0;moodTime=0;mood=Idle;hatch=eggTaps=0;
        save.active=i;goHome();if(confirm){persist();saveNow=true;}
    }
    void options(const Input& in){
        if(in.hit(Volume)){
            save.volume=cycle(save.volume+1,5);
            char label[32];snprintf(label,sizeof(label),"ЗВУК %d/4",save.volume);
            tell(save.volume?label:"ЗВУК ВЫКЛ");
        }
        if(in.hit(Light)){
            save.light=cycle(save.light+1,4);
            char label[32];snprintf(label,sizeof(label),"ЯРКОСТЬ %d/4",save.light+1);tell(label);
        }
        if(in.hit(LedKey)){save.led^=1;tell(save.led?"LED ВКЛ":"LED ВЫКЛ");}
        if(in.hit(ImuKey)){save.imu^=1;tell(save.imu&&sense?"НАКЛОН ВКЛ":"НАКЛОН ВЫКЛ");}
        if(in.hit(Axes)){save.axis=cycle(save.axis+1,8);tell("ОСИ ИЗМЕНЕНЫ");}
        if(in.hit(Cal)){recenter=true;tell(sense?"ЦЕНТР ЗАДАН":"НЕТ ДАТЧИКА");}
        if(in.hit(SaveKey)){persist();saveNow=true;}
        if(in.hit(Light|Volume|LedKey|ImuKey|Axes)){tone(423,34,color());persist();}
    }
    void type(Input in){
        if(in.hit(Back)){goHome();return;}
        if(in.hit(Erase)&&editLength>0)editor[--editLength]=0;
        if(in.letter&&editLength<8){
            char c=in.letter;
            if(c>='a'&&c<='z')c+='A'-'a';
            if((c>='A'&&c<='Z')||(c>='0'&&c<='9')){
                editor[editLength++]=c;editor[editLength]=0;tone(600,24,color());
            }
        }
        if(in.hit(Confirm|Action)){
            if(editLength){strcpy(pet().name,editor);persist();saveNow=true;melody(400);}
            goHome();
        }
    }
    void second(){
        auto& p=pet();p.second();
        if(!p.stage)return;
        if(p.seconds%60==0)persist();
        if(p.sleeping&&p.seconds-p.napStart==15){
            wish(4);adjust(p.bond,2);p.learn(3,2);persist();
        }
        if(p.sleeping&&p.energy>=100&&p.seconds-p.napStart>=30){p.sleeping=0;persist();}
        if(!p.sleeping&&p.energy==0&&view==Living)nap();
        if(p.seconds-p.lastWish>=300){
            p.wish=uint8_t((p.wish+1+rng.pick(5))%6);p.lastWish=p.seconds;
            if(p.wish==5&&p.coins<3)p.wish=0;
        }
        if(view==Living&&!p.sleeping)grow();
    }
    void tick(Input in){
        ++tickCount;++idleTicks;
        if(in.tap||in.shake)idleTicks=0;
        music();if(tipTime)--tipTime;
        if(shakeLock)--shakeLock;
        if(moodTime&&!--moodTime)mood=Idle;
        if(!save.imu||!sense){in.x=in.y=in.twist=0;in.shake=false;}
        look+=.13f*(in.x-look);lookY+=.13f*(in.y-lookY);
        if(++secondPart==60){secondPart=0;second();}
        if(view==Typing){type(in);return;}
        options(in);
        if(hatch){if(!--hatch)born();return;}
        if(in.hit(GuideKey)){
            if(view==Help)view=from;else {from=view;view=Help;listen=0;}
            tipTime=0;return;
        }
        if(view==Help){if(in.hit(Go|Back|Erase))view=from;return;}
        if(in.hit(Back|Erase)){
            if(view==Playing){view=Choose;choice=round.id;}
            else if(view==Shop&&shopTab){shopTab=0;choice=pet().gear;}
            else goHome();
            listen=0;return;
        }
        if(atHome()&&in.hit(Nests)){
            view=Nest;choice=save.active;tipTime=listen=0;return;
        }
        if(atHome()&&in.hit(NameKey)){
            view=Typing;editor[0]=0;editLength=tipTime=listen=0;return;
        }
        int dir=in.dir();
        if(dir&&view!=Playing)tone(355,24,color());
        if(view==Egg){
            if(dir)visit(cycle(save.active+dir,3),false);
            else if(in.hit(Go)||((in.shake||fabsf(in.twist)>150)&&shakeLock==0)){
                shakeLock=33;eggTaps++;tone(320+eggTaps*120,91,honey);
                if(eggTaps==3)hatch=51;
            }
            return;
        }
        if(view==Living){
            if(in.hit(BookKey)){enter(7);return;}
            for(int i=0;i<8;i++)if(in.hit(Digit<<i)){enter(i);return;}
            if(in.hit(Jump)){enter(1);return;}
            if(in.hit(Duck)){enter(4);return;}
            if(dir){cursor=cycle(cursor+dir,8);tipTime=0;}
            if(in.hit(Go)){enter(cursor);return;}
            if(in.hit(Voice)){
                if(pet().sleeping)nap();
                listen=listen?0:300;voiceCount=0;tipTime=0;
            }
            if(listen){
                --listen;
                if(listen<280){
                    if(in.wind>.13f)++voiceCount;else voiceCount=bound(voiceCount-1,0,9);
                    if(voiceCount>5){listen=0;cuddle(true);}
                    else if(!listen)tell("ТИХО... ЕЩЁ РАЗ?");
                }
                return;
            }
            if((in.shake||fabsf(in.twist)>170)&&!shakeLock&&!pet().sleeping){
                shakeLock=155;cuddle();
            }
        }else if(view==Nest){
            choice=cycle(choice+dir,3);if(in.hit(Go))visit(choice);
        }else if(view==Diary){
            book=cycle(book+dir,2);
            if(in.hit(Go|BookKey))goHome();
        }else if(view==Shop){
            if(in.hit(Jump|Duck)){
                shopTab^=1;choice=shopTab?pet().room:pet().gear;tipTime=0;
            }
            choice=cycle(choice+dir,shopTab?3:6);
            if(dir)tipTime=0;
            if(in.hit(Go))equip();
        }else if(view==Food||view==Choose){
            choice=cycle(choice+dir,3);
            if(dir)tipTime=0;
            if(in.hit(Go)){if(view==Food)food(choice);else beginRound(choice);}
        }else if(view==Playing){
            int event=round.tick(in,rng);
            if(event==1)tone(698+round.chain%6*62,60,honey);
            if(event==2)tone(135,104,rose);
            if(event==3)tone(493,51,sky);
            if(round.done())finishRound();
        }else if(view==Results){
            if(in.hit(Go))beginRound(round.id);
            else if(dir){view=Choose;choice=cycle(round.id+dir,3);}
        }
    }
};
} // namespace lumi
