#pragma once
#include "Common.h"

namespace dice {
constexpr int maxDice=24,groups=4,slots=6;
enum Rule:uint8_t {Sum,High,Low,Hits,Burst,Under,Versus,Fudge,Percent,Digits,Answer,Compass,Weather,Hands,RuleCount};
constexpr const char* ruleNames[]={"СУММА","ЛУЧШИЕ","ХУДШИЕ","УСПЕХИ","ВЗРЫВ","НЕ ВЫШЕ","ДУЭЛЬ","FATE","ПРОЦЕНТЫ","РАЗРЯДЫ","ДА / НЕТ","КОМПАС","ПОГОДА","ЖЕСТЫ"};
constexpr const char* actionInfo[]={"СЛОЖИТЬ ВСЕ КОСТИ","СУММА СТАРШИХ","СУММА МЛАДШИХ","ГРАНЬ ОТ ПОРОГА","МАКСИМУМ БРОСЬ ЕЩЕ","СУММА ДО ПОРОГА","ЛЕВАЯ МИНУС ПРАВАЯ","МИНУС / НОЛЬ / ПЛЮС","00 И 0 ДАЮТ 100","D6 В КАЖДОМ РАЗРЯДЕ","ОТВЕТ ИЗ ДВУХ","ВОСЕМЬ НАПРАВЛЕНИЙ","ШЕСТЬ ВАРИАНТОВ","КАМЕНЬ БУМАГА НОЖНИЦЫ"};
constexpr int sizes[]={2,3,4,5,6,7,8,10,12,14,16,20,24,30,50,60,100,120,1000};
constexpr int typeCount=sizeof(sizes)/sizeof(sizes[0]);
inline int nextSize(int side,int dir){
    if(dir>0){for(int n:sizes)if(n>side)return n;return sizes[0];}
    for(int i=typeCount-1;i>=0;--i)if(sizes[i]<side)return sizes[i];
    return sizes[typeCount-1];
}
struct Group {uint16_t side=6;uint8_t count=0;};
struct Spec {
    Group part[groups]={{6,1},{6,0},{6,0},{6,0}};
    Rule rule=Sum;
    int16_t mod=0;
    uint16_t arg=1;
    int count()const{int n=0;for(auto p:part)n+=p.count;return n;}
    int sideAt(int i)const{
        for(auto g:part){if(i<g.count)return g.side;i-=g.count;}
        return 6;
    }
    int top()const{int v=0;for(auto g:part)v+=g.side*g.count;return v;}
    int maxArg()const{
        if(rule==High||rule==Low)return count();
        if(rule==Hits){int v=0;for(auto g:part)if(g.count)v=maxI(v,g.side);return v;}
        if(rule==Under)return maxI(1,top()+mod);
        return 1;
    }
    bool target()const{return rule==High||rule==Low||rule==Under||rule==Hits;}
    void fix(){arg=bound(int(arg),1,maxArg());}
    bool valid()const{
        if(rule>=RuleCount||part[0].count<1||count()>maxDice||mod< -999||mod>999)return false;
        for(auto g:part)if(g.side<2||g.side>1000)return false;
        if(arg<1||arg>maxArg())return false;
        int n=count();
        if(rule==Versus&&n!=2)return false;
        if(rule==Fudge&&n>maxDice)return false;
        if(rule==Percent&&n!=2)return false;
        if(rule==Digits&&(n<2||n>3))return false;
        if(rule>=Answer&&n!=1)return false;
        return true;
    }
    void formula(char* txt,size_t size)const{
        if(rule>=Answer||rule==Percent){snprintf(txt,size,"%s",rule==Percent?"D100  /  2D10":ruleNames[rule]);return;}
        if(rule==Digits){snprintf(txt,size,"%s",count()==2?"D66":"D666");return;}
        int len=0;
        for(auto g:part)if(g.count&&size_t(len)<size)
            len+=snprintf(txt+len,size-len,"%s%dD%d",len?"+":"",g.count,g.side);
        if(rule==Fudge)len=snprintf(txt,size,"%dDF",count());
        if(mod&&size_t(len)<size)snprintf(txt+len,size-len,"%+d",int(mod));
    }
};
constexpr Spec make(int n,int faces,Rule rule=Sum,int arg=1,int mod=0){
    return {{{uint16_t(faces),uint8_t(n)},{6,0},{6,0},{6,0}},rule,int16_t(mod),uint16_t(arg)};
}
struct Ready {const char* name;Spec plan;};
constexpr Ready ready[]={
    {"ПРЕИМУЩЕСТВО",make(2,20,High)},{"ПОМЕХА",make(2,20,Low)},
    {"ХАРАКТЕРИСТИКА",make(4,6,High,3)},{"УРОН +3",make(2,8,Sum,1,3)},
    {"СМЕШАННЫЙ УРОН",{{{8,2},{6,1},{4,1},{6,0}},Sum,2,1}},
    {"ПРОВЕРКА ДО 12",make(3,6,Under,12)},{"ПУЛ 5 И ВЫШЕ",make(8,6,Hits,5)},
    {"ПУЛ 8 И ВЫШЕ",make(10,10,Hits,8)},{"ВЗРЫВНЫЕ КОСТИ",make(5,6,Burst)},
    {"ДУЭЛЬ D20",make(2,20,Versus)},{"FATE / FUDGE",make(4,3,Fudge)},
    {"ПРОЦЕНТНЫЕ",make(2,10,Percent)},{"ТАБЛИЦА D66",make(2,6,Digits)},
    {"ТАБЛИЦА D666",make(3,6,Digits)},{"НАРДЫ",make(2,6)},{"ТРИ КУБИКА",make(3,6)},
    {"ПОКЕР НА КОСТЯХ",make(5,6)},{"МОНЕТА",make(1,2)},{"ДА ИЛИ НЕТ",make(1,2,Answer)},
    {"КОМПАС",make(1,8,Compass)},{"ПОГОДА",make(1,6,Weather)},{"КАМЕНЬ И НОЖНИЦЫ",make(1,3,Hands)}
};
constexpr int readyCount=sizeof(ready)/sizeof(ready[0]);
struct Throw {
    Spec spec;
    int value[maxDice]={};
    uint8_t extra[maxDice]={};
    uint32_t used=0;
    int total=0,raw=0,bonusRolls=0;
    bool capped=false;
    void tally(){
        total=raw=bonusRolls=0;used=0;capped=false;
        int n=spec.count();
        for(int i=0;i<n;++i){
            raw+=value[i];bonusRolls+=extra[i];
            if(extra[i]==32&&value[i]==spec.sideAt(i)*33)capped=true;
        }
        Rule r=spec.rule;
        int arg=spec.arg;
        if(r==High||r==Low){
            for(int j=0;j<arg;++j){
                int pick=-1;
                for(int i=0;i<n;++i)if(!(used&(1u<<i))){
                    if(pick<0||(r==High?value[i]>value[pick]:value[i]<value[pick]))pick=i;
                }
                used|=1u<<pick;total+=value[pick];
            }
        }else if(r==Hits){
            for(int j=0;j<n;++j)if(value[j]>=arg){used|=1u<<j;++total;}
        }else{
            used=(1u<<n)-1;
            if(r==Versus)total=value[0]-value[1];
            else if(r==Percent){total=value[0]*10+value[1];if(!total)total=100;}
            else if(r==Digits){for(int i=0;i<n;++i)total=10*total+value[i];}
            else total=raw;
        }
        total+=spec.mod;
    }
    void roll(const Spec& p,Rng& rng,uint32_t hold=0){
        spec=p;
        for(int i=0;i<p.count();++i)if(!(hold&(1u<<i))){
            extra[i]=0;int d=p.sideAt(i);
            if(p.rule==Fudge){value[i]=rng.pick(3)-1;continue;}
            if(p.rule==Percent){value[i]=rng.pick(10);continue;}
            int next=1+rng.pick(d);value[i]=next;
            while(p.rule==Burst&&next==d&&extra[i]<32){
                ++extra[i];next=1+rng.pick(d);value[i]+=next;
            }
        }
        tally();
    }
    const char* word()const{
        if(spec.rule==Under)return total<=spec.arg?"УСПЕХ":"МИМО";
        if(spec.rule==Versus)return total==0?"НИЧЬЯ":total>0?"СЛЕВА":"СПРАВА";
        if(spec.rule==Sum&&spec.count()==1&&spec.part[0].side==2&&!spec.mod)return value[0]==1?"ОРЕЛ":"РЕШКА";
        int i=value[0]-1;
        if(spec.rule==Answer)return i?"ДА":"НЕТ";
        if(spec.rule==Compass){const char* a[]={"СЕВЕР","СВ","ВОСТОК","ЮВ","ЮГ","ЮЗ","ЗАПАД","СЗ"};return a[i];}
        if(spec.rule==Weather){const char* a[]={"СОЛНЦЕ","ОБЛАЧНО","ДОЖДЬ","ГРОЗА","ТУМАН","СНЕГ"};return a[i];}
        if(spec.rule==Hands){const char* a[]={"КАМЕНЬ","БУМАГА","НОЖНИЦЫ"};return a[i];}
        return nullptr;
    }
};
struct History {
    static constexpr int limit=32;
    Throw rolls[limit];
    int next=0,size=0;
    void add(const Throw& t){rolls[next]=t;next=(next+1)%limit;size=minI(size+1,limit);}
    const Throw& get(int age)const{return rolls[wrap(next-age-1,limit)];}
};
} // namespace dice
