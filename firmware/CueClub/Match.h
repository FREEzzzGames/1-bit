#pragma once
#include "World.h"

namespace cue {
enum Format { Robot, Local, Practice };
enum InHand { Fixed,Anywhere,Kitchen,HalfCircle };
struct Match {
    World w;
    int mode=0,format=Robot,side=0,score[2]={},shots[2]={},group[2]={},winner=-1;
    int series=0,best=0,hand=Fixed,called=-1,phase=0,lowest=1,lastPoints=0;
    uint32_t mask=0;
    bool foul=false,allowOwn=true,bonus=false,open=true,sudden=false;
    const char* verdict="";
    bool finished()const{return winner>=0;}
    bool machine()const{return format==Robot&&side==1&&!finished();}
    int opponent()const{return 1-side;}
    int remaining(int type)const{return type==1?w.live(1,7):w.live(9,15);}
    int popGroup(int i)const{return (i<1||i==8)?0:i<8?1:2;}
    int limit()const{
        switch(mode){
            case Rotation:return 61;
            case Classic:return 71;
            case Straight:case Korean:return 10;
            case OneRail:case Banks:case Bumper:return 5;
            case ThreeRail:return 3;
            case Continuous:case English:return 30;
            case Pins:return 31;
            case Circle:return 6;
            default:return 8;
        }
    }
    bool cueChoice(int i)const{
        if(!w.active(i))return false;
        if(mode==FreePyr&&!open)return true;
        if(mode==Bumper)return i/5==side&&(!w.active(side*5)||i==side*5);
        return i==w.cueId;
    }
    bool changeCue(){
        for(int i=1;i<w.n;i++){
            int next=(w.cueId+i)%w.n;
            if(cueChoice(next)){w.cueId=next;return true;}
        }
        return false;
    }
    bool legal(int i)const{
        if(!w.active(i)||i==w.cueId)return false;
        if(mode==Bumper)return false;
        if(w.groups()){
            int own=group[side];
            if(bonus)return true;
            if(!own)return i!=8;
            return remaining(own)?popGroup(i)==own:i==8;
        }
        if(w.ordered())return i==w.low();
        if(w.snooker()){
            if(phase==0)return i>=7;
            if(phase==1)return i<=6;
            return i==w.low();
        }
        if(mode==Korean)return i>=2;
        if(mode==Pins)return i==opponent();
        return true;
    }
    bool goodPocket(int i,int h)const{
        if(h<0||h>=w.pockets)return false;
        if(mode==OnePocket||mode==Bumper)return h==side;
        if(mode==Seven&&i==7)return h%2==side;
        if(called>=0)return h==called;
        return true;
    }
    void selectCue(){
        if(w.splitCue())w.cueId=side;
        else if(mode==Bumper)w.cueId=w.low(side*5);
        else if(mode==FreePyr){
            if(!w.active(w.cueId))w.cueId=w.low(0);
        }else w.cueId=0;
    }
    void begin(int id,int type){
        mode=id;format=type;w.rack(id);
        side=series=best=phase=hand=lastPoints=0;called=winner=-1;
        allowOwn=open=true;foul=bonus=sudden=false;mask=0;verdict="";
        for(int i=0;i<2;++i)score[i]=shots[i]=group[i]=0;
    }
    void fire(float angle,float power,int spin=0,int lift=0){
        mask=0;lowest=w.low();
        for(int i=0;i<w.n;++i)if(legal(i))mask|=1u<<i;
        ++shots[side];hand=Fixed;foul=false;lastPoints=0;verdict="";
        w.shoot(angle,power,spin,lift);
    }
    void returnPots(int except=-1){
        for(int i=0;i<w.n;++i)if(w.log.sunk(i)&&i!=except)w.replace(i);
    }
    int take(int from=1){
        for(int i=w.n-1;i>=from;i--)if(w.active(i)&&i!=w.cueId){
            w.ball[i].live=false;return i;
        }
        return -1;
    }
    void setHand(int where){
        hand=where;
        w.replace(w.cueId,where==HalfCircle?V{-7,61}:V{0,55});
        if(!inZone(w.striker().p)){
            for(int y=54;y<=90;y+=2)for(int x=-43;x<=43;x+=2){
                V p={float(x),float(y)};
                if(inZone(p)&&w.clear(p,w.cueId)){w.put(w.cueId,p);return;}
            }
        }
    }
    bool inZone(V p)const{
        if(hand==HalfCircle)return p.y>=52&&(p-V{0,52}).len2()<=17*17;
        if(hand==Kitchen)return p.y>=47;
        return true;
    }
    void points(int value){score[side]+=value;lastPoints+=value;}
    void byScore(){winner=score[0]==score[1]?2:(score[0]>score[1]?0:1);}
    void compare(int target){
        if(score[0]>=target||score[1]>=target)byScore();
    }
    void poolGroups(bool scratch,bool bad,bool& keep){
        auto& l=w.log;
        int other=opponent();
        bool hadBonus=bonus;bonus=false;
        foul=bad||scratch;
        if(l.sunk(8)){
            if(open)w.replace(8);
            else{
                winner=(!foul&&group[side]!=0&&(mask&(1u<<8))&&
                    goodPocket(8,l.pocket[8]-1)&&remaining(group[side])==0)?side:other;
                verdict=winner==side?"ВОСЬМЕРКА":"РАННЯЯ 8";
            }
        }
        int made=0;
        for(int k=0;k<l.potted;k++){
            int i=l.order[k];if(i==0||i==8)continue;
            if(!group[side]&&!open&&!foul){group[side]=popGroup(i);group[other]=3-group[side];}
            if(popGroup(i)==group[side]||open)++made;
        }
        if(group[side])for(int j=0;j<2;j++)score[j]=7-remaining(group[j]);
        if(winner>=0)score[winner]=8;
        lastPoints=foul?0:made;
        if(foul){
            setHand(Anywhere);bonus=mode==Blackball&&format!=Practice;
        }else keep=made>0||hadBonus;
    }
    void rotation(bool scratch,bool bad,bool& keep){
        auto& l=w.log;int last=w.n-1;
        foul=bad||scratch;
        if(mode==Rotation){
            if(foul)returnPots();
            else for(int i=1;i<w.n;i++)if(l.sunk(i))points(i);
            compare(61);if(!w.live(1))byScore();
        }else{
            if(l.sunk(last)){
                bool win=!foul&&goodPocket(last,l.pocket[last]-1);
                if(mode==Ten)win=win&&!open&&lowest==10;
                if(mode==Seven&&open)win=false;
                if(win)winner=side;else w.replace(last);
            }
            if(!foul)for(int i=1;i<w.n;i++)if(l.sunk(i)&&!w.active(i))points(1);
        }
        if(foul)setHand(Anywhere);
        keep=!foul&&lastPoints>0;
    }
    void rerack(){
        if(w.live(1)>1||finished())return;
        int survivor=w.low();V last=survivor<0?V{}:w.ball[survivor].p;
        V cuePos=w.striker().p;w.rack(Continuous);
        if(survivor>=0){
            if(survivor!=1)w.put(1,w.ball[survivor].p);
            w.ball[survivor].live=false;w.ball[0].live=false;
            w.replace(survivor,last);
        }
        w.replace(0,cuePos);
    }
    void targetPool(bool scratch,bool bad,bool& keep){
        auto& l=w.log;foul=scratch||bad;
        for(int k=0;k<l.potted;++k){
            int i=l.order[k];if(!i)continue;
            int h=l.pocket[i]-1;
            bool counts=!foul&&goodPocket(i,h);
            if(mode==Banks)counts=counts&&i==l.first&&bool(l.railMask&(1u<<i));
            if(counts)points(1);
            else if(mode==OnePocket&&h==opponent())++score[opponent()];
            else w.replace(i);
        }
        if(foul){
            if(mode==Continuous)--score[side];
            else if(score[side]>0){
                for(int i=1;i<w.n;i++)if(!w.active(i)){
                    --score[side];w.replace(i);break;
                }
            }
            setHand(mode==Continuous?Kitchen:Anywhere);
        }
        keep=lastPoints>0;compare(limit());
        if(mode==Continuous)rerack();
        if(mode==Circle&&!w.live(1))byScore();
    }
    void pyramid(bool scratch,bool missed,bool& keep){
        bool colorCue=mode!=FreePyr;bool noOwn=mode==Classic||(mode==Neva&&!allowOwn);
        allowOwn=true;foul=missed||(scratch&&noOwn);
        if(foul){
            returnPots();
            if(mode==Classic){score[side]-=5;score[opponent()]+=5;}
            else if(take(colorCue?1:0)>=0)++score[opponent()];
            if(colorCue&&(scratch||mode==Neva)){
                setHand(mode==Neva?Anywhere:Kitchen);if(mode==Neva)allowOwn=false;
            }
        }else if(mode==Classic){
            bool valid=called<0;
            for(int i=1;i<w.n;i++)if(w.log.sunk(i)&&w.log.pocket[i]==called+1)valid=true;
            if(!valid)returnPots();
            else{
                for(int i=1;i<w.n;i++)if(w.log.sunk(i))points(i==1?11:i);
                if(w.live(1)==0)points(10);
            }
        }else{
            points(w.log.potted);
            if(scratch&&colorCue){
                if(take()<0){--lastPoints;--score[side];}
                setHand(mode==Neva?Anywhere:Kitchen);
                if(mode==Neva)allowOwn=false;
            }
        }
        keep=lastPoints>0;compare(limit());
        if(w.live(colorCue?1:0)==0||(!colorCue&&w.live()<=1))byScore();
    }
    int value(int i)const{return i<1?0:i>6?1:i+1;}
    void reds(bool scratch,bool missed,bool& keep){
        auto& l=w.log;
        int required=phase==0?1:phase==1?value(l.first):value(lowest);
        int penalty=larger(4,larger(required,value(l.first)));
        foul=scratch||missed;
        for(int i=1;i<w.n;i++)if(l.sunk(i)){
            penalty=larger(penalty,value(i));
            if(!(mask&(1u<<i))||(phase==1&&i!=l.first))foul=true;
        }
        bool lastBlack=phase==2&&lowest==6;
        if(foul){
            score[opponent()]+=penalty;
            for(int i=1;i<=6;++i)if(l.sunk(i))w.replace(i);
            if(scratch)setHand(HalfCircle);
            if(!lastBlack)phase=w.live(7)?0:2;
        }else if(l.potted){
            keep=true;
            if(phase==0){points(l.potted);phase=1;}
            else{
                points(value(l.first));
                if(phase==1)w.replace(l.first);
                phase=w.live(7)?0:2;
            }
        }else phase=w.live(7)?0:2;
        if(lastBlack&&(foul||l.sunk(6))){
            if(score[0]==score[1]&&!sudden){
                sudden=true;w.replace(6);setHand(HalfCircle);keep=false;
            }else byScore();
        }
    }
    void billiards(bool scratch,bool& keep){
        auto& l=w.log;
        if(l.first<0){foul=true;score[opponent()]+=2;}
        else{
            if(l.second>=0)points(2);
            if(l.sunk(2))points(3);
            if(l.sunk(opponent()))points(2);
            if(scratch)points(l.first==2?3:2);
        }
        returnPots();keep=lastPoints>0;compare(limit());
        if(scratch&&keep)setHand(HalfCircle);
    }
    void cushions(bool& keep){
        auto& l=w.log;
        if(mode==Pins){
            int outside=__builtin_popcount(unsigned(l.pins)>>1);
            int gain=outside*2+(l.pins&1?(outside?4:10):0)+l.cannon;
            foul=l.ownPin||l.first!=opponent();
            if(foul)score[opponent()]+=gain+(l.first==opponent()?0:2);
            else points(gain);
            keep=false;
        }else if(mode==Korean){
            if(l.touched&(1u<<opponent())){foul=true;if(score[side]>0)--score[side];}
            else if((l.touched&12)==12)points(1);
            keep=lastPoints>0;
        }else{
            int need=mode==ThreeRail?3:mode==OneRail?1:0;
            if(l.second>=0&&l.beforeSecond>=need){points(1);keep=true;}
        }
        compare(limit());
    }
    void bump(bool& keep){
        auto& l=w.log;bool marked[2]={w.active(0)||l.sunk(0),w.active(5)||l.sunk(5)};
        for(int k=0;k<l.potted;++k){
            int i=l.order[k],player=i/5;
            if(l.pocket[i]-1==player&&(!marked[player]||i==player*5)){
                marked[player]=false;
                if(player==side)points(1);else ++score[player];
            }else{
                foul=true;w.replace(i);
                if(score[player]==4&&l.pocket[i]-1!=player)winner=1-player;
            }
        }
        keep=!foul&&lastPoints>0;compare(5);
    }
    void three(bool scratch,bool missed){
        foul=scratch||missed;score[side]+=1+(foul?1:0);
        if(scratch)setHand(Anywhere);
        if(!w.live(1)){
            if(side==0&&format!=Practice){side=1;w.rack(mode);open=true;hand=Fixed;}
            else winner=format==Practice?0:score[0]==score[1]?2:score[0]<score[1]?0:1;
        }
    }
    void judge(){
        auto& l=w.log;
        bool scratch=l.sunk(w.cueId),missed=l.first<0||!(mask&(1u<<l.first));
        bool bad=missed||(!l.after&&!l.potted);
        bool keep=false;open=shots[0]+shots[1]==1;
        if(w.groups())poolGroups(scratch,bad,keep);
        else if(w.ordered())rotation(scratch,bad,keep);
        else if(mode==ThreeBall)three(scratch,missed);
        else if(w.pyramid())pyramid(scratch,missed,keep);
        else if(w.snooker())reds(scratch,missed,keep);
        else if(mode==English)billiards(scratch,keep);
        else if(w.carom())cushions(keep);
        else if(mode==Bumper)bump(keep);
        else targetPool(scratch,bad,keep);
        if(lastPoints>0&&!foul){series+=lastPoints;if(side==0)best=larger(best,series);}
        if(!*verdict)verdict=foul?"ФОЛ":lastPoints>0?"ТОЧНО":"СМЕНА";
        if(mode!=ThreeBall){
            open=false;
            if(!keep&&!finished()&&format!=Practice)side=opponent();
        }else if(w.elapsed)open=false;
        if(!keep)series=0;
        called=-1;
        if(!finished()){
            selectCue();
            if(!w.active(w.cueId)){byScore();return;}
        }
    }
};
} // namespace cue
