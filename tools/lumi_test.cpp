#include "../firmware/Lumi/Display.h"
#include <cassert>
#include <cstdio>
using namespace lumi;
static Game g;
static Panel scene,wide;
static bool saveFrames=false;
static void waitSteps(int n){while(n-->0)g.tick({});}
static void tap(uint32_t key){g.tick({key,key});g.tick({});}
static void frame(const char* label=nullptr){
    scene.render(g);wide.wide=true;wide.render(g);
    int visible=0;
    for(int y=0;y<H;++y)for(int x=0;x<W;++x){
        Ink v=scene.pix[y*W+x];
        assert(v==wide.pix[(W-1-x)*H+y]);
        visible+=v!=navy;
    }
    assert(visible>300);
    if(!saveFrames||!label)return;
    char path[128];snprintf(path,sizeof(path),"lumipreview/%s.ppm",label);
    FILE* fp=fopen(path,"wb");assert(fp);
    fprintf(fp,"P6\n%d %d\n255\n",W,H);
    for(Ink col:scene.pix){
        fputc((col>>11)*255/31,fp);
        fputc(((col>>5)&63)*255/63,fp);
        fputc((col&31)*255/31,fp);
    }
    fclose(fp);
}
static void hatch(){
    assert(g.view==Egg);
    for(int i=1;i<=3;i++){tap(Action);assert(g.eggTaps==i);}
    waitSteps(55);
    assert(g.pet().stage==1&&g.view==Living&&g.needsSave);
}
static void records(){
    Family a;a.fresh();assert(a.valid());
    Record v[2]{};assert(latest(v[0],v[1])==-1);
    v[0].family=a;v[0].serial=78;v[0].check=v[0].digest();
    assert(latest(v[0],v[1])==0);
    v[1]=v[0];v[1].family.pet[2].seconds=8123;v[1].serial++;v[1].check=v[1].digest();
    assert(latest(v[0],v[1])==1);
    for(size_t i=0;i<sizeof(Record);++i){
        Record bad=v[1];reinterpret_cast<unsigned char*>(&bad)[i]^=4u;
        assert(latest(v[0],bad)==0);
    }
    v[0].serial=0xffffffffu;v[1].serial=0;
    v[0].check=v[0].digest();v[1].check=v[1].digest();assert(latest(v[0],v[1])==1);
    v[1].family.active=5;v[1].check=v[1].digest();assert(latest(v[0],v[1])==0);
    puts("PASS - corrupt record fallback, field bounds, counter wrap");
}
static void care(){
    g=Game{};g.boot(622);waitSteps(41);frame("01-egg");
    tap(NameKey);assert(g.view==Typing);
    for(char c:"ZOE7")if(c){Input in;in.letter=c;g.tick(in);}
    frame("02-name");tap(Erase);tap(Confirm);assert(!strcmp(g.pet().name,"ZOE"));
    tap(East);assert(g.save.active==1);tap(East);assert(g.save.active==2);
    tap(East);assert(g.save.active==0);
    strcpy(g.pet().name,"LUMI");hatch();waitSteps(149);frame("03-baby");
    tap(Jump);assert(g.pet().bond>12&&g.pet().wishes==1);
    frame("04-pet");
    tap(Digit);assert(g.view==Food);frame("05-food");
    tap(Action);assert(g.pet().food==90);frame("06-eat");
    tap(Digit<<3);assert(g.pet().clean==100);frame("07-bath");
    g.pet().energy=42;
    tap(Duck);waitSteps(60*22);assert(g.pet().sleeping&&g.pet().energy>42);
    frame("08-sleep");tap(Duck);assert(!g.pet().sleeping);
    g.pet().health=51;tap(Digit<<5);assert(g.pet().health==89);
    tap(Voice);assert(g.listen>0);
    Input wave;wave.wind=.8f;for(int i=0;i<60;i++)g.tick(wave);
    assert(!g.listen&&g.mood==Song);
    tap(Voice);tap(Nests);assert(!g.listen&&g.view==Nest);frame("09-nests");
    auto seconds=g.pet().seconds;tap(East);tap(Action);hatch();waitSteps(180);
    assert(g.save.pet[0].seconds==seconds);
    tap(Nests);tap(West);tap(Confirm);assert(g.pet().seconds==seconds);
    g.pet().coins=60;tap(Digit<<6);assert(g.view==Shop);
    tap(East);tap(Action);assert(g.pet().gear==1&&g.pet().coins==55);
    tap(Digit<<6);tap(Jump);tap(East);frame("10-style");tap(Action);
    assert(g.pet().room==1&&g.pet().coins==46);
    tap(Digit<<6);tap(Jump);tap(Action);assert(g.pet().coins==46);
    g.pet().coins=0;tap(Digit<<6);tap(East);tap(Action);assert(g.view==Shop&&g.pet().gear==1);tap(Back);
    tap(BookKey);frame("11-book");tap(East);frame("12-notes");tap(Back);
    tap(GuideKey);frame("13-help");tap(Back);
    assert(g.save.valid());
    puts("PASS - hatch, names, 3 nests, feeding, wishes, bath, sleep, treatment, mic events, shop");
}
static void stages(){
    for(int k=0;k<3;++k){
        g=Game{};g.boot(891+k);g.visit(k);hatch();
        auto& p=g.pet();p.learn(96,k);
        while(p.seconds<299)g.tick({});
        assert(p.stage==1);waitSteps(61);assert(p.stage==2);
        while(p.seconds<1499)g.tick({});
        assert(p.stage==2);waitSteps(61);assert(p.stage==3&&p.kind==k&&p.food<66);
        p.food=79;p.joy=88;p.energy=91;p.clean=84;p.room=k;p.gear=3+k;p.owned=63;p.paths=7;
        p.health=100;p.coins=38;waitSteps(173);
        g.cursor=2+k;char out[40];snprintf(out,sizeof(out),"14-adult%d",k);frame(out);
        for(int stage=1;stage<=3;stage++)for(int gear=0;gear<6;gear++)
            for(int emotion=Idle;emotion<=Song;++emotion){
                p.stage=stage;p.gear=gear;p.sleeping=emotion==Dream;g.mood=Mood(emotion);
                for(int t=0;t<3;t++){g.tickCount+=37;frame();}
            }
        p.sleeping=0;for(int i=0;i<86400;i++)p.second();
        assert(p.food==0&&p.health==1&&p.valid());
    }
    puts("PASS - 3 adult forms, 1458 rendered poses, needs stay in range for 24 hours");
}
static void games(){
    g=Game{};g.boot(314);hatch();waitSteps(180);tap(Digit<<2);assert(g.view==Choose);frame("15-games");
    for(int k=0;k<3;k++){
        if(k){tap(Back);tap(Digit<<2);for(int j=0;j<k;j++)tap(East);}
        tap(Action);assert(g.view==Playing&&g.round.id==k);
        auto& r=g.round;
        for(int i=0;i<1900&&g.view==Playing;i++){
            Input in;
            if(k==0){
                float best=-1;
                for(auto& q:r.items)if(q.type==1&&q.y>best){
                    best=q.y;in.x=bound((q.x-r.x)*.2f,-1.f,1.f);
                }
            }else if(k==1){
                for(auto& q:r.items)if(q.type==1&&q.x>42&&q.x<42+13*q.speed&&r.jump<1)in.tap=Jump;
            }else if(r.aligned())in.tap=Action;
            if(i==188){char s[40];snprintf(s,sizeof(s),"16-round%d",k);frame(s);}
            g.tick(in);
        }
        printf("Round %d: %d points, %d stars\n",k,r.score,g.earned);
        assert(g.view==Results&&r.score>0&&g.pet().best[k]==r.score&&g.earned>0);
    }
    frame("17-won");tap(Action);assert(g.view==Playing);tap(Back);tap(Back);
    assert(g.view==Living&&g.pet().played==3);
    puts("PASS - all mini-games won rewards, replay and return");
}
static void stress(){
    Random rnd;
    for(int i=0;i<45000;i++){
        Input in;
        if(rnd.pick(6)==0)in.tap=1u<<rnd.pick(28);
        in.x=rnd.pick(3)-1;in.y=rnd.pick(3)-1;in.shake=rnd.pick(1000)==0;
        if(g.view==Typing&&rnd.pick(8)==0)in.letter='a'+rnd.pick(26);
        g.tick(in);assert(g.save.valid());
        if(i%35==0)frame();
    }
    puts("PASS - 45000 randomized steps and portrait mapping");
}
int main(int argc,char**){
    saveFrames=argc>1;
    records();care();stages();games();stress();
}
