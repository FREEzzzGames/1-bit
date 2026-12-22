#pragma once
#include "Screen.h"
#include <stddef.h>

namespace lumi {
enum Button : uint32_t {
    West=1,East=2,Jump=4,Duck=8,Action=16,Confirm=32,Back=64,GuideKey=128,
    Volume=256,Light=512,Cal=1024,ImuKey=2048,Axes=4096,Voice=8192,
    LedKey=16384,Nests=32768,NameKey=65536,SaveKey=131072,BookKey=262144,
    Erase=524288,Digit=1u<<20
};
constexpr uint32_t Go=Action|Confirm;
struct Input{
    uint32_t held=0,tap=0;
    float x=0,y=0,twist=0,wind=0;
    bool shake=false;
    char letter=0;
    bool hit(uint32_t key)const{return (tap&key)!=0;}
    bool on(uint32_t key)const{return ((held|tap)&key)!=0;}
    float dx()const{return on(West|East)?float(on(East))-on(West):x;}
    int dir()const{return hit(West)?-1:hit(East)?1:0;}
};
struct Random {
    uint32_t v=9273891;
    uint32_t next(){v^=v<<13;v^=v>>17;v^=v<<5;return v;}
    int pick(int n){return int(next()%n);}
};
constexpr const char* defaults[]={"LUMI","NORI","PIKO"};
constexpr const char* actions[]={"ЕДА","ЛАСКА","ИГРЫ","ВАННА","СОН","ЛЕЧЕНИЕ","СТИЛЬ","ДНЕВНИК"};
constexpr const char* locations[]={"ЛУННАЯ БУХТА","ЛЕС ОГНЕЙ","ЯНТАРНЫЙ ГОРОД"};
constexpr const char* costume[]={"БЕЗ УКРАШЕНИЙ","БАНТ","РОСТОК","НАУШНИКИ","КОРОНА","ШАРФ"};
constexpr int price[]={0,5,8,14,24,10};
constexpr const char* foodNames[]={"ЯГОДЫ","СУП","ПИРОЖНОЕ"};
constexpr int cost[]={0,3,5};
constexpr const char* miniNames[]={"ЗВЕЗДОПАД","ЛУННЫЙ БЕГ","ОРБИТА"};
constexpr const char* forms[]={"СИЯНИЕ","ВЕТЕРОК","ЦВЕТЕНИЕ"};
constexpr const char* goals[]={"ДАЙ ЯГОДЫ","ПОГЛАДЬ МЕНЯ","СЫГРАЕМ?","ХОЧУ В ВАННУ","ХОЧУ ПОСПАТЬ","УГОСТИ СУПОМ"};
constexpr const char* advice[]={"НЯМ!","ЕЩЁ ЧУТОЧКУ","ПОИГРАЕМ?","ПУЗЫРИ!","СЛАДКИХ СНОВ","МНЕ ЛУЧШЕ!"};
constexpr Ink sky=rgb(90,222,255),rose=rgb(255,111,155),pear=rgb(126,242,173),
    honey=rgb(255,211,113),snow=rgb(252,244,227),navy=rgb(13,14,35),
    ink=rgb(22,18,49),border=rgb(65,65,108),fog=rgb(171,176,213);
constexpr Ink accent[]={sky,pear,rose};
inline int cycle(int v,int n){return (v+n)%n;}
inline void adjust(uint8_t& a,int add){a=uint8_t(bound(int(a)+add,0,100));}

struct Pal {
    char name[9]{};
    uint8_t stage=0,kind=0,food=66,joy=76,energy=88,clean=84,health=100,bond=12;
    uint8_t sleeping=0,wish=1,gear=0,room=0,owned=1,paths=1;
    uint16_t coins=8,xp=0,wishes=0,played=0,care[3]{},best[3]{};
    uint32_t seconds=0,lastWish=0,lastCuddle=0,lastWash=0,napStart=0;
    bool valid()const{
        if(stage>3||kind>2||food>100||joy>100||energy>100||clean>100||health>100||
           bond>100||sleeping>1||wish>5||gear>5||room>2||coins>9999||xp>9999)return false;
        if(!name[0]||name[8]||!(owned&1)||!(paths&1)||!(owned&(1<<gear))||!(paths&(1<<room)))return false;
        for(int i=0;i<8&&name[i];++i)if(!(name[i]>='A'&&name[i]<='Z')&&!(name[i]>='0'&&name[i]<='9'))return false;
        return true;
    }
    void pay(int change){coins=bound(int(coins)+change,0,9999);}
    void learn(int amount,int skill){
        xp=bound(int(xp)+amount,0,9999);
        if(skill>=0)care[skill]=bound(int(care[skill])+amount,0,9999);
    }
    bool grow(){
        if(stage==1&&seconds>=300&&xp>=24){stage=2;return true;}
        if(stage==2&&seconds>=1500&&xp>=90){
            stage=3;kind=0;
            for(int i=1;i<3;i++)if(care[i]>care[kind])kind=i;
            return true;
        }
        return false;
    }
    void second(){
        if(!stage)return;
        ++seconds;
        if(sleeping){
            if(seconds%3==0)adjust(energy,1);
            if(seconds%60==0)adjust(food,-1);
            if(seconds%45==0&&food>15&&clean>15)adjust(health,1);
        }else{
            if(seconds%21==0)adjust(food,-1);
            if(seconds%27==0)adjust(joy,-1);
            if(seconds%38==0)adjust(energy,-1);
            if(seconds%33==0)adjust(clean,-1);
            if(seconds%60==0){
                if(food<12||clean<12||energy<5)adjust(health,-5);
                else if(joy>38&&food>35&&energy>25&&clean>35){
                    adjust(health,2);learn(2,-1);
                }
            }
        }
        if(health<1)health=1;
    }
    const char* need()const{
        if(sleeping)return "ТИШЕ... Я СПЛЮ";
        if(health<45)return "НУЖНО ЛЕКАРСТВО";
        if(food<26)return "ХОЧУ ЕСТЬ!";
        if(energy<19)return "ПОРА СПАТЬ";
        if(clean<23)return "МНЕ НУЖНА ВАННА";
        if(joy<30)return "МНЕ СКУЧНО";
        return goals[wish];
    }
};
struct Family{
    Pal pet[3];
    uint8_t active=0,volume=2,light=2,imu=1,axis=0,led=1;
    void fresh(){
        *this=Family{};
        for(int i=0;i<3;++i)strcpy(pet[i].name,defaults[i]);
    }
    bool valid()const{
        if(active>=3||volume>4||light>3||imu>1||axis>7||led>1)return false;
        for(auto& p:pet)if(!p.valid())return false;
        return true;
    }
};
// Alternate NVS records. A check covers format, generation and all three pets.
struct Record{
    uint32_t signature=0x4c554d31,serial=0;
    Family family;
    uint32_t check=0;
    uint32_t digest()const{
        auto b=reinterpret_cast<const uint8_t*>(this);
        uint32_t n=2166136261u;
        for(size_t i=0;i<offsetof(Record,check);i++)n=(n^b[i])*16777619u;
        return n;
    }
    bool valid()const{return signature==0x4c554d31&&check==digest()&&family.valid();}
};
inline int latest(const Record& a,const Record& b){
    if(!a.valid())return b.valid()?1:-1;
    if(!b.valid())return 0;
    return int32_t(b.serial-a.serial)>0?1:0;
}
enum View {Egg,Living,Food,Choose,Playing,Results,Shop,Diary,Nest,Typing,Help};
enum Mood {Idle,Squish,Chew,Bath,Dream,Heal,Levelup,Awake,Song,Want};
struct Drop {float x=0,y=0,speed=0;uint8_t type=0;};
struct Round {
    int id=0,frame=0,score=0,hearts=3,chain=0,cool=0,flash=0,limit=0;
    float x=67,jump=0,force=0,theta=0,target=0;
    int delayNext=0;
    Drop items[9]{};
    void start(int n){
        *this=Round{};id=n;limit=(n==1?28:22)*60;
        target=-1.42f;
    }
    float distanceAngle()const{return fabsf(atan2f(sinf(theta-target),cosf(theta-target)));}
    bool aligned()const{return distanceAngle()<.43f;}
    // 0 quiet, 1 caught, 2 missed, 3 jump.
    int tick(const Input& in,Random& rng){
        ++frame;if(cool>0)--cool;if(flash>0)--flash;
        int event=0;
        if(id==0){
            x=bound(x+in.dx()*3.05f,13.f,121.f);
            if(--delayNext<=0){
                for(auto& q:items)if(!q.type){
                    q={float(13+rng.pick(109)),34.f,1.52f+frame*.00066f+float(rng.pick(24))*.02f,
                       uint8_t(frame>130&&rng.pick(5)==0?2:1)};
                    break;
                }
                delayNext=bound(39-frame/110,26,39);
            }
            for(auto& q:items)if(q.type){
                q.y+=q.speed;
                if(q.y>=175&&q.y<197&&fabsf(q.x-x)<15){
                    if(q.type==1)event=1;else if(!cool)event=2;
                    q.type=0;
                }else if(q.y>=208)q.type=0;
            }
        }else if(id==1){
            if((in.hit(Go|Jump)||in.shake)&&jump<=0){force=5.1f;event=3;}
            jump+=force;force-=.225f;
            if(jump<=0){jump=0;force=0;}
            if(--delayNext<=0){
                for(auto& q:items)if(!q.type){
                    q={143,188,1.75f+frame*.00086f,1};break;
                }
                delayNext=73+rng.pick(32);
            }
            for(auto& q:items)if(q.type){
                q.x-=q.speed;
                if(q.type==1&&q.x>17&&q.x<42&&jump<13){
                    q.type=2;if(!cool)event=2;
                }
                if(q.x<=15&&q.type==1){q.type=3;event=1;}
                if(q.x<-9)q.type=0;
            }
        }else{
            theta+=.052f+float(frame)*.000026f;
            if(theta>=tau)theta-=tau;
            if(in.hit(Go|Jump)&&!cool){
                if(aligned()){
                    event=1;target=fmodf(theta+1.6f+rng.pick(27)*.1f,tau);
                }else event=2;
            }
        }
        if(event==1){score+=1+(chain>=5);++chain;flash=9;}
        if(event==2){hearts=bound(hearts-1,0,3);chain=0;cool=id==2?18:33;}
        return event;
    }
    bool done()const{return frame>=limit||hearts==0;}
};
} // namespace lumi
