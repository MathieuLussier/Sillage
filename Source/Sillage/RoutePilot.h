#pragma once
#include "Flight.h"
// Shared between the detached route bench and isolated, opt-in -SkyTest sessions.
// Only ordinary controls and the visible cards. No writes to the simulation.
namespace journeytest {
inline constexpr int players[4]={3,8,6,8};
inline int pick(const flight::Run& h){
    if(h.gift!=flight::Normal||flight::overdrive(h))return 0;
    int best=-1,slot=0;
    for(int i=0;i<3;++i){
        const int id=h.choice[i];
        int score=flight::classArt(id)?7:2;
        if(id==0||id==3||id==7||id==28||id==34||id==45||id==47)score=9;
        if(id==9||id==24||id==46||id==5||id==6||id==11||id==13||id==19||id==22)score=8;
        score+=h.stack(id)*4;
        if(score>best){best=score;slot=i;}
    }
    return slot;
}
inline float distance2(flight::V p,flight::V q){
    return (p.x-q.x)*(p.x-q.x)+(p.y-q.y)*(p.y-q.y);
}
inline float boundary(const flight::Zone& z,flight::V point){
    flight::V anchor=z.a;
    if(z.kind==flight::Beam){
        const float x=z.b.x-z.a.x,y=z.b.y-z.a.y;
        float f=((point.x-z.a.x)*x+(point.y-z.a.y)*y)/(x*x+y*y+.00001f);
        f=f<0?0:f>1?1:f;
        anchor.x+=x*f;anchor.y+=y*f;
    }
    return std::sqrt(distance2(anchor,point))-flight::dangerRadius(z);
}
struct Rescues {flight::V positions[4]{};flight::Rescue marker[4]{};};
// Solo cartography trials. Scope 1 includes a hunt and a dungeon. Scope 2
// visits each named site, invitation, side room and supply before the gate.
// The course is a function of the map and personal receipts, so loading the
// game during a detour never needs an extra checkpoint or a hidden flag.
struct BranchGoal {
    int site=0,kind=0,number=0;
    flight::V mark{};
    float orbit=0;
    bool hold=false;
};
inline BranchGoal detour(const flight::Run& h,int scope){
    using namespace flight;
    const auto& a=h.act;
    if(!scope||!a.active||!crossing(a)||(a.started&16))return {};
    const auto& terrain=land(a);
    for(int site:{1,5,2,6,7,3,8}){
        if(scope==1&&(site==6||site==8))continue;
        const int mask=1<<site;
        if((a.done&mask)&&!(a.taken&mask))return {site,1,0,a.cache[site]};
        if((a.done&mask)&&scope==2&&secretHall(a,site)&&!(a.beat[0]&chamberFlag(site)))
            return {site,2,0,hiddenRoom(a,site)};
        if(a.done&mask)continue;
        const int depth=hallStep(a,site);
        if(depth<2)return {site,3,depth,chamber(a,site,depth)};
        const auto centre=terrain.sites[site].p;
        if(site==6&&!(a.started&mask))return {site,4,0,centre,0,twinsDen(a)};
        // The last guards may still be behind us in the gallery.
        const bool gates=dungeon(a,site)&&!(a.started&mask);
        if(a.live[site]&&(gates||a.progress[site]>=1||site==6)){
            float closest=1.e8f;
            V last=centre;
            for(int j=0;j<h.nEnemies;++j)if(a.origins[j]==site&&h.enemies[j].hp>0){
                const float d=distance2(h.enemies[j].p,h.p);
                if(d<closest){closest=d;last=h.enemies[j].p;}
            }
            if(closest<1.e8f)return {site,5,0,last,2.7f};
        }
        return {site,6,0,centre,site==7?2.48f:4.1f};
    }
    if(scope==2){
        for(int k=0;k<encounterCount(a);++k){
            if(a.beat[0]&encounterFlag(k))continue;
            const int step6=encounterStage(a,k);
            const int kind=encounterKind(a,k);
            if(quarryReleased(kind,step6))for(int j=0;j<h.nEnemies;++j)
                if(int(h.enemies[j].uid&0xffffff)==encounterTarget(a))return {0,7,k,h.enemies[j].p,3.1f};
            const bool centre=kind==DrownedBell||kind==FalseNight||kind==CursedChest||kind==LastSurvivors;
            return {0,8,k,encounterGoal(a,k),centre&&step6>0&&step6<6?2.3f:0.f,!step6};
        }
        for(int k=0;k<supplyCount(a);++k)if(!(a.beat[0]&(1<<k)))return {0,9,k,supplyAt(a,k)};
    }
    return {};
}
inline void steer(const flight::Run& h,flight::Input& input,const BranchGoal& goal){
    const float left=distance2(h.p,goal.mark);
    const float clock6=h.seconds+h.tick*flight::Dt;
    flight::V target=goal.mark;
    if(goal.orbit>0&&left<49){
        target.x+=std::cos(1.32f*clock6)*goal.orbit;
        target.y+=std::sin(1.32f*clock6)*goal.orbit;
    }else target=flight::crossingGuide(h.act,h.p,target);
    const float d=std::sqrt(distance2(h.p,target));
    input.revive=goal.hold;
    input.dash=left>16.f*16.f&&h.dashCD<=0;
    if(d<.21f||(left<.42f&&!goal.orbit))input.move={};
    else input.move={(target.x-h.p.x)/d,(target.y-h.p.y)/d};
}
// An optional QA duo follows opposite streets until one of the two
// objectives is secured. Afterwards both follow the ordinary guide.
inline bool separateStreets(const flight::Run& h){
    return h.campaign.chapter==2&&h.campaign.region==2&&flight::crossing(h.act);
}
inline int streetMilestone(const flight::Run& h,flight::V first,flight::V second){
    if(!separateStreets(h))return 0;
    const auto& sites=flight::land(h.act).sites;
    if(!(h.act.done&6)&&distance2(first,sites[1].p)<81&&distance2(second,sites[2].p)<81)return 1;
    if((h.act.done&6)==6&&!(h.act.started&16)&&distance2(first,second)<64&&
        distance2(first,sites[3].p)<144&&distance2(second,sites[3].p)<144)return 2;
    return 0;
}
inline flight::Input walk(const flight::Run& h,int seat,const Rescues* fallen=nullptr,int scope=0,bool streets=false){
    using namespace flight;
    auto input=autopilot(h,seat);
    if(h.dead||h.reward||h.act.won()||guardianShot(h)>=0)return {};
    auto branch6=detour(h,scope);
    if(streets&&seat==1&&separateStreets(h)&&!(h.act.done&6))
        branch6={2,6,0,land(h.act).sites[2].p,4.1f};
    if(branch6.kind)steer(h,input,branch6);
    // A player can step out of a marked attack without using a dodge.
    // Preserve dodge for a late blast or a missile on the predicted course.
    int threats=0;
    bool urgent=false;
    for(int i=0;i<h.nZones;++i){
        const auto& z=h.zones[i];
        if(!timedDamage(z)&&z.kind!=Drain)continue;
        const float delay=z.kind==Drain?drainDelay(z):z.time;
        const float gap=boundary(z,h.p);
        if(delay<.81f&&gap<3.4f){
            ++threats;
            urgent|=delay<.19f&&gap<.4f;
        }
    }
    // Stay in reach of a fallen ally for the full revive instead of
    // repeatedly orbiting across the rescue circle and resetting progress.
    float reach=7.5f*7.5f;
    int aid=-1;
    if(fallen)for(int ally=0;ally<4;++ally){
        const auto& rescue=fallen->marker[ally];
        if(ally==seat||rescue.time<2.f||(rescue.helper>=0&&rescue.helper!=seat))continue;
        const float d2=distance2(h.p,fallen->positions[ally]);
        if(d2<reach){aid=ally;reach=d2;}
    }
    if(aid>=0&&!urgent){
        const auto p=fallen->positions[aid];
        input.revive=true;input.dash=false;
        const float d=std::sqrt(reach);
        input.move=d>1.65f?V{(p.x-h.p.x)/d,(p.y-h.p.y)/d}:V{};
        return input;
    }
    // Maintain casting distance around a wave. Do not run directly into
    // the nearest guard when the objective changes to "finish the guards".
    int close[MaxEnemies],nearby=0,missiles[MaxShots],arrows=0;
    for(int j=0;j<h.nEnemies;++j){
        const auto& e=h.enemies[j];
        const float d2=distance2(e.p,h.p);
        if(e.hp>0&&d2<49){
            close[nearby++]=j;
            if(d2<(e.r+1.1f)*(e.r+1.1f)&&(e.type!=0||e.clock<.16f))urgent=true;
        }
    }
    for(int j=0;j<h.nShots;++j)if(h.shots[j].hostile&&distance2(h.shots[j].p,h.p)<49)
        missiles[arrows++]=j;
    if(!threats&&!nearby&&!arrows)return input;
    if(branch6.kind&&branch6.hold&&!urgent&&distance2(h.p,branch6.mark)<2.1f){
        input.move={};input.dash=false;return input;
    }
    const float speed=stride(h);
    float best=-1.e6f;
    const auto wanted=input.move;
    for(int k=0;k<16;++k){
        const V bearing={std::cos(k*.392699082f),std::sin(k*.392699082f)};
        const V destination=walkRoom(h,h.p,{h.p.x+speed*.43f*bearing.x,h.p.y+speed*.43f*bearing.y},.4f);
        float score=(wanted.x*bearing.x+wanted.y*bearing.y)*2.f+.17f*distance2(destination,h.p);
        for(int i=0;i<h.nZones;++i){
            const auto& z=h.zones[i];
            if(!timedDamage(z)&&z.kind!=Drain)continue;
            const float delay=z.kind==Drain?drainDelay(z):z.time;
            if(delay>.96f)continue;
            const float gap=boundary(z,destination);
            if(gap<1.05f)score-=(1.05f-gap)*(delay<.4f?9.f:5.f);
        }
        for(int j=0;j<nearby;++j){
            const auto& e=h.enemies[close[j]];
            const float margin=std::sqrt(distance2(destination,e.p))-e.r;
            if(margin<2.55f)score-=(2.55f-margin)*(e.type>=15?8.f:2.8f);
            V mid={(h.p.x+destination.x)*.5f,(h.p.y+destination.y)*.5f};
            if(distance2(mid,e.p)<(e.r+.66f)*(e.r+.66f))score-=6.f;
        }
        for(int j=0;j<arrows;++j){
            const auto& s=h.shots[missiles[j]];
            const float dx=s.p.x-h.p.x,dy=s.p.y-h.p.y;
            const float vx=s.vel.x-speed*bearing.x,vy=s.vel.y-speed*bearing.y;
            const float t=-(dx*vx+dy*vy)/(vx*vx+vy*vy+.0001f);
            if(t>0&&t<.42f&&t<s.life&&(dx+vx*t)*(dx+vx*t)+(dy+vy*t)*(dy+vy*t)<(s.r+.54f)*(s.r+.54f))score-=8.f;
        }
        if(score>best){best=score;input.move=bearing;}
    }
    input.dash=urgent&&h.dashCD<=0;
    return input;
}
}
