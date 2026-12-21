#pragma once
#include "Flight.h"
#include "Readability.h"

// Presentation-only. Death history is available even with all figures hidden.
// Keep the four vital lanes independent of the offensive budget and of each
// other. Receiving and healing the same amount must never display a net zero.
namespace flight {
struct VitalEvent {
    float at=-10,loss=0,absorbed=0,heal=0,shield=0;
    int foe=-1,attack=0;
    bool broken=false;
    int chapterCode=-1;
};
struct VitalHistory {
    static constexpr int Limit=12;
    VitalEvent record[Limit]{};
    int count=0;
    void add(VitalEvent event){
        if(count&&event.at-record[0].at<.2f&&
            ((event.heal>0&&record[0].heal>0)||(event.shield>0&&record[0].shield>0))){
            record[0].heal+=event.heal;record[0].shield+=event.shield;
            return;
        }
        if(count<Limit)++count;
        for(int i=count-1;i>0;--i)record[i]=record[i-1];
        record[0]=event;
    }
};
enum class NoticeKind { Strike,Loss,Heal,Absorb,Shield };
struct CombatFigure {
    V p{};
    float at=-10,amount=0,height=2.65f;
    int uid=0,seat=0,source=0,count=0,slot=-1;
    NoticeKind kind=NoticeKind::Strike;
    bool crit=false,resisted=false,ally=false,hidden=false;
    bool periodic()const{return source==FlameHit||source==WoundHit;}
    float life()const{return crit?.85f:periodic()?.8f:.6f;}
    bool active(float now)const{return !hidden&&amount>0&&now>=at&&now-at<life();}
    int priority()const{return (ally?0:4)+(crit?2:source==FusionHit||resisted?1:0);}
};
struct FigureStream {
    static constexpr int Offensive=40;
    CombatFigure entries[Offensive+4]{};
    float incomingAt=-10,dashAt=-10;
    float ready[3]={-10,-10,-10};
    bool cooling[3]={};
    void refresh(const Run& run,float now){
        const bool busy[]={run.dashCD>0,run.power.cooldown>0||run.power.ticks>0,run.skill.cooldown>0};
        for(int i=0;i<3;++i){
            if(!busy[i]&&cooling[i]&&!run.dead)ready[i]=now;
            cooling[i]=busy[i];
        }
    }
    V direction{};
    bool shattered=false;
    void vital(float now,NoticeKind kind,float amount){
        if(amount<=0)return;
        auto& line=entries[Offensive+int(kind)-1];
        if(line.active(now)&&now-line.at<.2f){line.amount+=amount;++line.count;return;}
        line={};line.kind=kind;line.at=now;line.amount=amount;line.count=1;
    }
    bool push(const Fx& fx,float now,int seat,const sail::Readability& options,VitalHistory& history){
        if(fx.kind==Dash&&int(fx.owner)==seat)dashAt=now;
        if(fx.kind==Hurt||fx.kind==Heal||(fx.kind==Supplement&&fx.family==ShieldGain)){
            if(int(fx.recipient)!=seat||fx.value<=0||fx.family==ShieldEcho)return false;
            VitalEvent event;
            event.at=now;
            if(fx.kind==Hurt){
                event.loss=fx.b.x;event.absorbed=fx.b.y;
                event.chapterCode=int(fx.chapterMark)-1;
                event.foe=int(fx.foe)-1;event.attack=fx.attack;event.broken=fx.broken!=0;
                incomingAt=now;direction=fx.c;shattered=event.broken;
            }else if(fx.kind==Heal)event.heal=fx.value;
            else event.shield=fx.value;
            history.add(event);
            if(options.numbers)vital(now,NoticeKind::Loss,event.loss);
            if(options.vitalNumbers){
                vital(now,NoticeKind::Heal,event.heal);
                vital(now,NoticeKind::Shield,event.shield);
                vital(now,NoticeKind::Absorb,event.absorbed);
            }
            return false;
        }
        if(!options.numbers||!impactNumber(fx)||fx.value<=0||!validNumber(fx))return false;
        const bool other=int(fx.owner)!=seat;
        if(other&&!options.allyNumbers)return false;
        const int id=int(fx.b.y);
        CombatFigure fresh;
        fresh.p=fx.p;fresh.at=now;fresh.amount=fx.value;fresh.uid=id;
        fresh.seat=fx.owner;fresh.source=fx.family;fresh.count=1;
        fresh.ally=other;fresh.crit=fx.kind==Critical;fresh.resisted=fx.guarded!=0;
        // Detailed preserves individual hits, never individual 60 Hz DoT ticks.
        const float window=fresh.periodic()?.5f:options.numbers==3?0.f:.2f;
        int vacant=-1,replace=-1;
        for(int i=0;i<Offensive;++i){
            auto& prior=entries[i];
            if(!prior.active(now)){vacant=i;continue;}
            if(id&&prior.uid==id&&prior.seat==fresh.seat&&prior.source==fresh.source&&now-prior.at<window){
                prior.amount+=fresh.amount;
                prior.crit|=fresh.crit;prior.resisted|=fresh.resisted;
                prior.p=fresh.p;++prior.count;
                return true;
            }
            if(prior.priority()>fresh.priority())continue;
            if(replace<0||prior.priority()<entries[replace].priority()||
               (prior.priority()==entries[replace].priority()&&prior.at<entries[replace].at))replace=i;
        }
        const int index=vacant>=0?vacant:replace;
        if(index<0)return false;
        entries[index]=fresh;return true;
    }
};

// Conservative screen-space geometry. Both the glyphs and the entire short
// rise of a figure have to fit. Rejecting a position never changes damage.
struct FigureRect {
    float l,t,r,b;
    bool intersects(FigureRect x)const{return x.l<r&&x.r>l&&x.t<b&&x.b>t;}
    bool intersects(V a,V z,float radius)const{
        float lo=0,hi=1;
        auto clip=[&](float p,float delta,float nearEdge,float farEdge){
            if(std::abs(delta)<.001f)return p>=nearEdge&&p<=farEdge;
            float begin=(nearEdge-p)/delta,end=(farEdge-p)/delta;
            if(begin>end){const float tmp=end;end=begin;begin=tmp;}
            if(begin>lo)lo=begin;
            if(end<hi)hi=end;
            return lo<=hi;
        };
        return clip(a.x,z.x-a.x,l-radius,r+radius)&&clip(a.y,z.y-a.y,t-radius,b+radius);
    }
};
struct FigureLayout {
    // Hero, party, HUD, 18 figures, every enemy, every projectile and zone,
    // and up to 5 aimed rays per foe. No dynamic allocation in combat.
    struct Block { V a,b;float radius; };
    FigureRect rects[MaxEnemies*2+64]{};
    Block paths[MaxShots+MaxZones+MaxEnemies*5]{};
    int count=0,lanes=0;
    void reserve(FigureRect rect){
        if(count<MaxEnemies*2+64)rects[count++]=rect;
    }
    void protect(V a,V b,float radius){
        if(lanes<MaxShots+MaxZones+MaxEnemies*5)paths[lanes++]={a,b,radius};
    }
    bool free(FigureRect rect)const{
        if(rect.l<8||rect.r>1592||rect.t<135||rect.b>772)return false;
        for(int i=0;i<count;++i)if(rect.intersects(rects[i]))return false;
        for(int i=0;i<lanes;++i)if(rect.intersects(paths[i].a,paths[i].b,paths[i].radius))return false;
        return true;
    }
};
} // namespace flight
