#pragma once
// Prepared encounters for -SkyTest and the standalone rehearsal only.
// Caller owns both copies. No host, ledger, inventory, or victory path.
#include "RoutePilot.h"

namespace chapter_scene {
enum class Cue { None, First, Second, Fourth, Seventh, Coast, Trace, Omen, Gate,
    Approach, Arrival, Prepare, Closing, Dodge, Impact, Clear, Change, After, Opening, End, Release, Flanks, Centre };
inline const char* name(Cue cue){
    constexpr const char* labels[]={"none","first","second","fourth","seventh","coast","trace","omen",
        "gate","approach","arrival","prepare","closing","dodge","impact","clear","change","after","opening","end","release","flanks","centre"};
    return labels[int(cue)];
}
struct Director {
    int age=0,chapter=0,place=0,chief=0,phaseAt=0,castAt=0,contactAt=0,replyAt=0;
    int selectedZone=-1,zoneCount=0,kind=-1,activeUntil=0,error=0;
    float radius=0,margin=0,damage=0,evaded=0,health=0;
    bool closing=false,armed=false,over=false;
    flight::V witness{},escape{};
    uint32_t seed=0;
    Cue cue=Cue::None;
    static constexpr int GateTime=104;
    bool fail(int code){error=code;return false;}
    bool start(flight::Run& h,uint32_t key,int act){
        *this=Director{};seed=key;chapter=act;
        if(!key||act<1||act>flight::playableActs())return fail(1);
        flight::start(h,{},seed,3);
        flight::beginCampaign(h,{3,24,17,6},{});
        // Just the prologue, as in ChapterPairs. The coverage reader will
        // independently compare the actual draw with the requested seed.
        for(int index=1;index<chapter;++index){
            h.act.started=h.act.done=h.act.taken=30;
            flight::step(h,{});
            if(!flight::leaveHalt(h,flight::prepare(h)))return fail(2);
        }
        place=h.campaign.place();chief=h.campaign.ruler();
        if(h.campaign.chapter!=chapter||!flight::chapterActive(chief)||place<0||h.seed!=seed)return fail(3);
        h.act.patrol=60;h.fire=60;
        return true;
    }
    static int findKing(const flight::Run& h){
        for(int i=0;i<h.nEnemies;++i)if(h.enemies[i].type==20&&h.act.origins[i]==4)return i;
        return -1;
    }
    static flight::V anchor(const flight::Zone& z,flight::V at){
        if(z.kind!=flight::Beam)return z.a;
        const float x=z.b.x-z.a.x,y=z.b.y-z.a.y;
        const float k=((at.x-z.a.x)*x+(at.y-z.a.y)*y)/(x*x+y*y+.00001f);
        const float u=k<0?0:k>1?1:k;
        return {z.a.x+x*u,z.a.y+y*u};
    }
    // Pick the earliest actual impact, then the closest viable target on
    // that beat. Never alter its location, delay, direction or radius.
    bool threaten(flight::Run& h,int source=20,bool pools=false){
        int best=-1;float soon=1000,dist=10000;
        for(int n=0;n<h.nZones;++n){
            const auto& z=h.zones[n];
            if(z.source!=source||(!flight::timedDamage(z)&&!(pools&&z.kind==flight::Drain)))continue;
            const auto target=flight::constrainRoom(h,anchor(z,h.p),.4f);
            const float d=journeytest::distance2(h.p,target);
            const float onset=z.kind==flight::Drain?flight::drainDelay(z):z.time;
            if(journeytest::boundary(z,target)>-.1f||onset>soon+.0001f||(onset>=soon-.0001f&&d>=dist))continue;
            witness=target;soon=onset;dist=d;best=n;
        }
        if(best<0)return fail(5);
        selectedZone=best;
        const auto& selected=h.zones[best];
        h.p=witness;h.velocity={};h.dashCD=h.invuln=h.dashTime=0;
        health=h.hp;kind=selected.kind;radius=flight::dangerRadius(selected);
        margin=journeytest::boundary(selected,witness);zoneCount=h.nZones;
        castAt=age;
        // Use the actual navigable ground and all other open shapes to
        // choose the direction. The dash is resolved by the ordinary step.
        float gap=-10000;
        for(int k=0;k<24;++k){
            const float a=k*.261799388f;
            const flight::V dir{std::cos(a),std::sin(a)};
            const flight::V to{h.p.x+6.3f*dir.x,h.p.y+6.3f*dir.y};
            const auto land=flight::constrainRoom(h,to,.4f);
            float freeRoom=100.f;
            for(int j=0;j<h.nZones;++j){
                const auto& z=h.zones[j];
                if(z.source!=source||(!flight::timedDamage(z)&&!(pools&&z.kind==flight::Drain)))continue;
                const float d=journeytest::boundary(z,land);
                if(d<freeRoom)freeRoom=d;
            }
            freeRoom-=journeytest::distance2(to,land);
            if(freeRoom>gap){escape=dir;gap=freeRoom;}
        }
        if(gap<.05f)return fail(6);
        return true;
    }
    bool tick(flight::Run& h,flight::Run& comparison){
        cue=Cue::None;
        if(error||over||age>1350)return fail(7);
        ++age;
        flight::Input command{};
        if(age==50){
            h.act.started=h.act.done=h.act.taken=2;
            h.p=flight::land(h.act).sites[1].p;
        }
        if(age==GateTime){
            h.act.started=h.act.done=h.act.taken=14;
            h.p=flight::land(h.act).sites[4].p;
        }
        // Start at the western approach after the entry trigger. At the
        // arena centre a walking chaser can hit by body contact before its
        // delayed area, confounding the paired observation.
        if(age==GateTime+1){
            auto approach=flight::land(h.act).sites[4].p;approach.x-=7.6f;
            h.p=flight::constrainRoom(h,approach,.4f);
        }
        if(contactAt){
            // Do not stand still through the other blows or the transition.
            // Ordinary movement and dodge only, no offensive cooldowns.
            const auto avoid=journeytest::walk(h,0);
            command.move=avoid.move;command.dash=avoid.dash;
        }
        if(castAt&&!contactAt){
            float remaining=90;
            for(int j=0;j<h.nZones;++j){
                const auto& z=h.zones[j];
                if(z.source==20&&flight::timedDamage(z)&&z.time<remaining)remaining=z.time;
            }
            if(remaining<=flight::Dt){
                // Two copies of the last real image. Only one input differs.
                comparison=h;health=h.hp;
                flight::step(comparison,{});
                damage=health-comparison.hp;
                bool source=false;
                for(int i=0;i<comparison.nFx;++i){
                    const auto& fx=comparison.fx[i];
                    if(fx.kind==flight::Hurt&&fx.foe==21&&fx.attack>=2&&fx.attack<=4)source=true;
                }
                command.move=escape;command.dash=true;contactAt=age;
                if(!armed||damage<=0||!source)return fail(8);
            }
        }
        if(activeUntil&&age==activeUntil+37){
            const int who=findKing(h);
            if(who<0)return fail(9);
            auto& king=h.enemies[who];
            king.hp=king.maxHp*.49f;
            phaseAt=age;
        }
        flight::step(h,command);
        if(h.dead||h.act.won()||h.route.ending||h.reward)return fail(10);
        if(age<GateTime){
            switch(age){
            case 1:cue=Cue::First;break;
            case 2:cue=Cue::Second;break;
            case 4:cue=Cue::Fourth;break;
            case 7:cue=Cue::Seventh;break;
            case 13:cue=Cue::Coast;break;
            case 32:cue=Cue::Trace;break;
            case 68:cue=Cue::Omen;break;
            }
            return true;
        }
        const int who=findKing(h);
        if(who<0)return fail(11);
        auto& king=h.enemies[who];
        if(age==GateTime)cue=Cue::Gate;
        if(age==GateTime+90)cue=Cue::Approach;
        if(age==GateTime+157)cue=Cue::Arrival;
        if(!castAt&&flight::guardianShot(h)<0){
            if(!threaten(h))return false;
            // Hold the following cast while inspecting the entire first
            // phrase. The transition installs its own normal recovery.
            king.clock=10;
            cue=Cue::Prepare;
        }
        float first=1000;int zones=0;
        for(int j=0;j<h.nZones;++j){
            const auto& z=h.zones[j];
            if(z.source!=20||!flight::timedDamage(z))continue;
            ++zones;
            if(z.time<first)first=z.time;
        }
        if(castAt&&!contactAt){
            if(!closing&&first<=.23f){cue=Cue::Closing;closing=true;}
            if(first<=flight::Dt){cue=Cue::Dodge;armed=true;}
        }
        if(contactAt==age){
            evaded=health-h.hp;
            bool hit=false;
            for(int i=0;i<h.nFx;++i){
                const auto& fx=h.fx[i];
                if(fx.kind==flight::Pulse&&fx.attack&&fx.c.x==20)hit=true;
            }
            if(!hit||evaded!=0||h.dashTime<=0)return fail(12);
        }
        if(contactAt&&age==contactAt+5)cue=Cue::Impact;
        if(contactAt&&!activeUntil&&!zones)activeUntil=age;
        if(activeUntil&&age==activeUntil+28)cue=Cue::Clear;
        if(phaseAt){
            if(!king.phase||!h.vault.awakened)return fail(13);
            if(age==phaseAt+14)cue=Cue::Change;
            if(king.action&&!replyAt&&zones){
                replyAt=age;
                cue=Cue::After;
            }
            if(replyAt&&age==replyAt+36)cue=Cue::Opening;
            if(replyAt&&age==replyAt+64){cue=Cue::End;over=true;}
        }
        return true;
    }
};
} // namespace chapter_scene
