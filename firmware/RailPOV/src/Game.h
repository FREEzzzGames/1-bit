#pragma once
#include "Input.h"
#include "Track.h"
#include "Audio.h"
namespace rail {
struct Game{
    Data data;
    Line live,demo;
    History tape;
    Audio audio;
    bool patrol=true,locked=false,dirty=false,urgent=false,requestSave=false;
    bool swallow=false,calibrating=false,sensorError=false,highlightDue=false;
    int still=0,timer=0,feedbackTicks=0,noticeTicks=0,resetHold=0,cal=0,lateLand=0;
    int idleTicks=0,boostCue=0,glitch=0;
    float fraction=0;
    Feedback message=None;
    Tilt desk{},lastIn{};
    const char* notice="";
    State state()const{return patrol?IDLE_PATROL:live.phase;}
    void note(const char* txt,int n=76){notice=txt;noticeTicks=n;}
    void change(bool now=false){dirty=true;urgent|=now;}
    void cue(Cue c,float bend=1){if(!data.mute&&!patrol)audio.emit(c,live.zone(),bend);}
    void clearMotion(){
        Line start;start.index=data.index;start.pos=data.metre;
        Segment e=segment(data.seed,start.index);
        // Resume past a hazard if NVS captured the middle of it. Never replay a reward.
        start.handled=start.pos>=e.start-6.f;
        live=start;lateLand=boostCue=0;message=None;feedbackTicks=0;tape.clear();highlightDue=false;
    }
    void boot(const Data& saved){
        static constexpr Data fresh{};data=saved.good()?saved:fresh;
        clearMotion();demo=live;patrol=true;
    }
    void idle(bool forced){
        if(!patrol){change(true);demo=live;demo.phase=RUN_LINE;demo.rise=demo.duck=demo.side=demo.velocity=0;}
        patrol=true;locked=forced;idleTicks=0;still=0;resetHold=0;glitch=0;
        tape.clear();highlightDue=false;audio.stop();swallow=true;
    }
    void wake(){
        if(sensorError||calibrating)return;
        patrol=locked=false;still=idleTicks=glitch=0;noticeTicks=0;
        clearMotion();swallow=true;cue(Click);
    }
    void prestige(){
        data.allTime+=data.score;data.score=0;data.index=0;data.metre=0;data.open=1;
        if(data.prestige<999)++data.prestige;
        data.seed=hash32(data.seed+113u)|1u;fraction=0;clearMotion();idle(false);
        demo=live;note("PRESTIGE +1",105);change(true);
    }
    void points(float amount){
        amount*=1.f+.1f*bound(int(data.prestige),0,20);
        fraction+=amount;
        uint32_t whole=uint32_t(fraction);fraction-=whole;
        data.score+=whole;change();
    }
    void event(Feedback id,int value,int add=1){
        int before=live.combo;
        live.combo=bound(live.combo+add,0,999);
        data.best=uint16_t(bound(live.combo,int(data.best),999));
        if(before/8<live.combo/8)highlightDue=true;
        points(float(value*live.multi()));
        message=id;feedbackTicks=40;
        cue(id==Touch?Click:Ping,id==Perfect?1.38f:1.f);
    }
    void landPerfect(){
        ++data.perfects;live.perfect=true;lateLand=0;event(Perfect,170,2);
    }
    void wipe(Feedback why){
        auto& f=live;
        if(f.phase==WIPEOUT)return;
        f.phase=WIPEOUT;f.wipe=WIPE_TICKS;f.combo=0;f.velocity=0;
        f.airClick=f.perfect=false;f.danger=0;f.heat=0;f.rise=f.grind=0;
        ++data.falls;lateLand=0;highlightDue=false;change();cue(ErrorFX);
        message=why;feedbackTicks=WIPE_TICKS;swallow=true;
    }
    void handle(uint16_t keys,bool reset){
        if(keys&Sound){data.mute^=1;audio.stop();note(data.mute?"AUDIO OFF":"AUDIO ON");}
        if(keys&Vol){data.volume=data.volume%7+1;data.mute=0;note("VOLUME");}
        if(keys&Colors){data.palette=(data.palette+1)%3;note(data.palette==Mono?"MONO":data.palette==Neon?"NEON":"ACID");}
        if(keys&Invert){data.invert^=1;note(data.invert?"NEGATIVE":"POSITIVE");}
        if(keys&FlipR){data.flips^=1;note(data.flips&1?"ROLL -":"ROLL +");}
        if(keys&FlipP){data.flips^=2;note(data.flips&2?"PITCH -":"PITCH +");}
        if(keys&Axis){data.axis^=1;note(data.axis?"DESK / 90":"HAND / 0",112);}
        if(keys&Save){requestSave=true;change(true);}
        if(keys&Patrol){if(!patrol)idle(true);else{locked=!locked;note(locked?"PATROL LOCK":"SPACE / RIDE");}}
        if(keys&(Sound|Vol|Colors|Invert|Axis|FlipR|FlipP))change();
        if(reset){
            if(data.open!=15){if(keys&Reset)note("NEED 4 ZONES");}
            else if(++resetHold==RESET_TICKS){prestige();resetHold=0;}
        }else resetHold=0;
    }
    void runDemo(Tilt tilt){
        if(++idleTicks>=86400)idleTicks=0;
        desk.roll+=(tilt.roll-desk.roll)*.09f;desk.pitch+=(tilt.pitch-desk.pitch)*.09f;
        Line& f=demo;Segment e=segment(data.seed,f.index);auto& z=zones[e.zone];
        float v=z.speed*.85f;
        f.pos+=v*DT;
        if(f.pos>=SPAN){++f.index;f.pos-=SPAN;f.clearEvent();e=segment(data.seed,f.index);}
        float a=e.start-f.pos;
        f.side+=(e.target*.85f+sinf(idleTicks*.041f)*.1f+.34f*desk.roll-f.side)*.065f;
        f.tilt=.7f*desk.roll+.25f*sinf(idleTicks*.027f);
        f.duck+=((e.kind==Bar&&a<6&&a>-1.6f?1.f:0.f)-f.duck)*.2f;
        f.duck=bound(f.duck,0.f,1.f);
        f.rise=0;f.phase=RUN_LINE;
        if(e.kind==Gap){
            float q=(f.pos-(e.start-3.1f))/(e.end-e.start+6.2f);
            if(q>0&&q<1){f.rise=q*(1-q)*4.f;f.phase=AIRBORNE;}
        }else if(e.kind==Node&&e.on(f.pos))f.phase=GRIND_BOOST;
        if(!f.handled&&a<0){f.handled=true;f.combo=(f.combo+1)%100;}
        if(glitch>0)--glitch;
        else if(idleTicks%317==276)glitch=3+int(f.index%4);
    }
    void advance(Line& f,float distance){
        f.pos+=distance;
        if(f.pos>=SPAN){
            f.grind=0;f.pos-=SPAN;++f.index;f.clearEvent();
            if(f.index%4==0){
                ++data.checkpoints;points(130*live.multi());
                if(feedbackTicks<=0){message=Check;feedbackTicks=31;cue(Ping);}
            }
            if(f.index%8==0){
                data.open=unlockedFor(f.index);message=Unlocked;feedbackTicks=53;change(true);cue(Ping,1.3f);
            }
        }
        data.index=f.index;data.metre=f.pos;
    }
    void play(Tilt in,Action a){
        auto& f=live;Segment e=segment(data.seed,f.index);const Zone& z=zones[e.zone];
        if(feedbackTicks>0&&!--feedbackTicks)message=None;
        if(f.phase==WIPEOUT){
            f.side*=.82f;f.tilt*=.8f;f.duck*=.79f;
            if(!--f.wipe){f.phase=RUN_LINE;f.handled|=f.pos>e.start-6;f.side=0;}
            return;
        }
        bool landingRelease=lateLand&&a.release;
        if(lateLand){
            --lateLand;
            if(a.release){if(a.click)landPerfect();lateLand=0;}
        }
        f.tilt+=(in.roll-f.tilt)*.24f;
        float force=in.roll*1.52f+e.bend*.10f*sinf(f.pos*.19f);
        // A damped balance response. Releasing roll attracts the rider to the centre.
        f.velocity+=(force-f.side)*z.grip*DT*(f.phase==AIRBORNE?17.f:34.f);
        f.velocity*=f.phase==AIRBORNE?.89f:.865f;f.side+=f.velocity*DT;
        if(fabsf(in.roll)<.065f)f.side*=1-MAGNET*DT;
        f.side=bound(f.side,-1.23f,1.23f);
        f.danger=fabsf(f.side)>1?f.danger+1:0;
        if(f.danger>=13){wipe(Edge);return;}
        bool takingOff=a.click&&!landingRelease;
        if(f.phase==AIRBORNE){
            if(a.press&&!f.airClick){
                f.airClick=true;f.perfect=f.landWindow();
            }
            if(a.release&&f.perfect&&!a.click)f.perfect=false;
            f.airtime+=DT;
            float u=bound(f.airtime/f.flight,0.f,1.f);f.rise=4*u*(1-u);
            if(f.airtime>=f.flight){
                if(e.kind==Gap&&e.on(f.pos)&&!f.handled){f.handled=true;wipe(Crash);return;}
                f.phase=RUN_LINE;f.rise=0;
                if(f.perfect&&!a.down)landPerfect();
                else{
                    if(f.perfect&&a.down)lateLand=13;
                    if(f.hadGap)event(Jumped,90);else {cue(Click,.82f);points(4);}
                }
                f.perfect=false;f.airClick=false;f.hadGap=false;
            }
        }else if(takingOff&&!lateLand){
            f.phase=AIRBORNE;f.flight=z.flight;f.airtime=0;f.perfect=f.airClick=f.hadGap=false;cue(Click,1.25f);
        }else if(a.hold&&e.kind==Node&&e.on(f.pos)&&!f.handled){
            if(f.phase!=GRIND_BOOST){f.phase=GRIND_BOOST;boostCue=0;}
            f.grind+=DT;f.heat+=DT*.94f*z.heat;
            if(--boostCue<=0){
                cue(Glide,.78f+.92f*f.heat);
                boostCue=bound(int(8/(.78f+f.heat)),4,12);
            }
            if(f.heat>=1.f){f.handled=true;wipe(Hot);return;}
            if(!f.boosted&&f.grind>.33f){f.boosted=true;event(Grind,100);}
        }else if(f.phase==GRIND_BOOST)f.phase=RUN_LINE;
        if(f.phase!=GRIND_BOOST)f.heat=fmaxf(0.f,f.heat-DT*.48f);
        f.duck+=((f.phase!=AIRBORNE?bound(in.pitch/CROUCH,0.f,1.f):0.f)-f.duck)*.36f;
        f.rate=1;
        if(f.phase==GRIND_BOOST)f.rate+=.26f;
        if(f.phase==AIRBORNE)f.rate+=.31f*fmaxf(0.f,-in.pitch);
        float speed=z.speed*f.rate;
        float travelled=speed*DT,at=f.pos+travelled;
        if(!f.handled&&at>=e.start){
            if(e.kind==Gap){
                if(f.phase!=AIRBORNE){
                    // Credit a release that is still in the key debouncer near the lip.
                    if(!a.down||a.hold||at>e.start+.86f){f.handled=true;wipe(Crash);return;}
                }else{f.hadGap=true;if(at>=e.end)f.handled=true;}
            }else if(e.kind==Bar){
                if(f.duck<.83f||f.phase==AIRBORNE){f.handled=true;wipe(Crash);return;}
                if(at>=e.end){event(Slid,110);f.handled=true;}
            }else if(e.kind==Gate||e.kind==Relic){
                bool match=fabsf(f.side-e.target)<(e.kind==Gate?.39f:.34f);
                if(match){
                    if(e.kind==Relic){
                        data.relics|=uint16_t(1u<<e.shard);event(Artifact,260,2);change(true);
                    }else event(Passed,105);
                }else if(e.kind==Gate){f.handled=true;wipe(Missed);return;}
                else {message=Missed;feedbackTicks=26;}
                f.handled=true;
            }else if(at>=e.end){
                f.handled=true;
                if(f.phase==GRIND_BOOST)f.phase=RUN_LINE;
                f.grind=0;
            }
        }
        float add=f.phase==GRIND_BOOST?1+f.grind*3.f:1.f;
        points(travelled*2.7f*f.multi()*add);advance(f,travelled);
        if(timer%2==0)tape.push(snapshot(f,message));
        if(highlightDue&&f.phase==RUN_LINE&&f.handled&&f.pos>=24&&f.pos<30&&tape.used>25){
            tape.play();highlightDue=false;audio.stop();swallow=true;
        }
    }
    void tick(Tilt in,Action a,uint16_t keys=0,bool reset=false){
        timer=(timer+1)%50400;swallow=false;
        if(noticeTicks>0)--noticeTicks;
        bool before=patrol;handle(keys,reset);
        if(before!=patrol)return;
        if(calibrating||sensorError){if(patrol)runDemo({});return;}
        if(patrol){
            if(a.press||a.click){wake();return;}
            runDemo(in);return;
        }
        if(tape.playing){
            if(a.press||!--tape.playing){tape.clear();swallow=true;}
            return;
        }
        float delta=fabsf(in.roll-lastIn.roll)+fabsf(in.pitch-lastIn.pitch);
        if(a.down||a.press||a.release||keys||reset||delta>.10f){
            still=0;lastIn=in;
        }else if(++still>=IDLE_SECONDS*HZ){idle(false);return;}
        play(in,a);
    }
};
} // namespace rail
