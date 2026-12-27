#pragma once
// Observe a completed step before effects expire. Independent of the
// sound device, sample bank, gameplay generator and mutation of Run.
#include "Flight.h"
#include <array>

namespace chapter_listen {
#define ENTRY(id,name,variants,batch,spacing,priority) id,
enum Voice : int {
#include "ChapterVoices.inl"
    Count
};
#undef ENTRY
struct VoiceInfo {
    const char* key;
    int variants, batch, spacing, priority;
    bool local() const {return batch<=3;}
};
#define ENTRY(id,name,variants,batch,spacing,priority) {#name,variants,batch,spacing,priority},
inline constexpr VoiceInfo chapterVoiceInfo[]={
#include "ChapterVoices.inl"
};
#undef ENTRY
static_assert(sizeof(chapterVoiceInfo)/sizeof(*chapterVoiceInfo)==Count && Hit4==Call1+11);
struct Event {
    Voice voice=Air;
    int series=-1, take=0;
    float gain=0, pan=0;
};
struct Frame {
    // Music has its own bus. No event here can use a music role.
    static constexpr int Capacity=6;
    int count=0;
    Event events[Capacity]{};
    float bed=0, road=0, surge=0, battle=0, fury=0, space=1;
    int place=-1, chief=-1;
    bool contains(Voice k)const {
        for(int i=0;i<count;++i)if(events[i].voice==k)return true;
        return false;
    }
};
inline float distance(flight::V a,flight::V b){
    const float x=a.x-b.x,y=a.y-b.y;
    return std::sqrt(x*x+y*y);
}
inline float intensity(float d,float radius){
    // Do not admit a silent, distant event to a scarce warning slot.
    // Use the distance itself for the boundary, even with /fp:fast.
    if(!(d<radius))return 0;
    if(d<=3)return 1;
    const float t=(radius-d)/(radius-3.f);
    return t*t*(3-2*t);
}
inline flight::V anchor(const flight::Zone& z,flight::V at){
    if(z.kind!=flight::Beam)return z.a;
    const float x=z.b.x-z.a.x,y=z.b.y-z.a.y;
    const float t=std::clamp(((at.x-z.a.x)*x+(at.y-z.a.y)*y)/(x*x+y*y+.00001f),0.f,1.f);
    return {z.a.x+x*t,z.a.y+y*t};
}
struct Listener {
    using Point=flight::V;
    struct Gesture {
        int key=0;
        float eta=0;
        Point origin{};
        int shape=0;
        bool sent=false;
    };
    flight::CampaignId party{};
    uint32_t seed=0;
    int stage=0, now=-1, uid=0, phase=0, gestures=0;
    int release=0, warning=0, gaps[Count]{}, variant[Count]{};
    float health=0, horde=0, duel=0, late=0, air=0, tread=0, weight=0;
    Point last{}, boss{};
    Gesture prior[flight::MaxZones]{};

    Frame step(const flight::Run& r,bool muted=false){
        const auto& c=r.campaign;
        const int place=c.place(), chief=c.ruler();
        Frame out;
        if(!r.act.active||!c.chapter||!flight::chapterActive(chief)){
            *this=Listener{};return out;
        }
        const bool terrain=flight::chapterActive(place);
        out.place=terrain?place:-1;out.chief=chief;
        const int stamp=r.seconds*60+r.tick;
        const bool fresh=party!=c.id||seed!=r.seed||stage!=c.chapter||stamp<now;
        if(fresh){
            *this=Listener{};party=c.id;seed=r.seed;stage=c.chapter;
        }
        const int delta=now<0?1:stamp-now;
        const bool discontinuity=fresh||delta>6;
        const bool active=!muted&&!r.dead&&!c.halt()&&c.cleared<c.chapter&&!r.route.ending;
        const bool hear=!muted&&!discontinuity&&delta>0;
        const int elapsed=discontinuity?1:delta;
        now=stamp;
        if(hear&&delta>0){
            for(auto& n:gaps)n=std::max(0,n-elapsed);
        }
        Event candidates[Count]{};
        auto put=[&](Voice voice,Point source,float radius,float level=1.f){
            const auto& info=chapterVoiceInfo[voice];
            if(!hear||gaps[voice]>0||(!active&&voice!=End)||(info.local()&&!terrain))return;
            auto& choice=candidates[voice];
            const float gain=intensity(distance(source,r.p),radius)*level;
            if(gain>choice.gain)
                choice={voice,info.local()?place:chief,0,gain,std::clamp((source.y-r.p.y)/15.f,-.94f,.94f)};
        };
        const flight::Enemy* foe=nullptr;
        int nearby=0;
        for(int i=0;i<r.nEnemies;++i){
            const auto& e=r.enemies[i];
            if(e.hp<=0)continue;
            if(e.type==20&&r.act.origins[i]==4)foe=&e;
            else if(distance(e.p,r.p)<14)++nearby;
        }
        if(foe){
            const bool found=uid!=foe->uid||discontinuity;
            if(found){tread=0;put(Breath,foe->p,29.f);}
            else{
                if(phase!=foe->phase)put(Turn,foe->p,34.f);
                if(health>foe->hp)put(Wound,foe->p,21.f,.56f);
                const float travelled=distance(boss,foe->p);
                if(travelled<.9f)tread+=travelled;
                if(tread>=1.6f){put(Stride,foe->p,17,.54f);tread=0;}
                if(!gaps[Breath]&&foe->clock>1.15f)put(Breath,foe->p,23,.46f);
            }
            uid=foe->uid;boss=foe->p;phase=foe->phase;health=foe->hp;
        }else uid=0;
        if(terrain){
            if(!discontinuity&&distance(last,r.p)<.8f)weight+=distance(last,r.p);
            if(weight>=1.43f){put(Foot,r.p,12,.42f);weight=0;}
            const int seen=r.act.done&14;
            if(!(r.act.started&16))for(int i=1;i<=3;++i)if(seen&(1<<i))
                put(Landmark,flight::land(r.act).sites[i].p,14,.54f);
        }
        last=r.p;
        for(int i=0;i<r.nFx;++i){
            const auto& e=r.fx[i];
            if(e.kind!=flight::Major&&e.kind!=flight::Kill)continue;
            if(e.kind==flight::Major&&e.c.x==21.f)put(End,e.p,38);
            if(e.attack==3||e.attack==4)put(Fallen,e.p,18,.68f);
        }
        Gesture current[flight::MaxZones]{};
        int used=0;
        for(int i=0;i<r.nZones;++i){
            const auto& z=r.zones[i];
            if(!z.firstGesture||z.firstGesture>4||z.source<0)continue;
            const bool king=z.source==20&&!z.arcRole;
            if(!king&&z.arcRole!=1&&z.arcRole!=2)continue;
            const int move=int(z.firstGesture)-1;
            const float eta=z.kind==flight::Drain?flight::drainDelay(z):z.time;
            const int key=move+4*int(z.arcRole)+16*int(z.signer);
            auto& lead=current[used++];
            lead={key,eta,z.a,z.kind,false};
            const Gesture* previous=nullptr;
            if(!discontinuity)for(int j=0;j<gestures;++j){
                const auto& old=prior[j];
                if(old.key==key&&old.shape==z.kind&&distance(old.origin,z.a)<.01f&&
                   std::abs(old.eta-eta-elapsed*flight::Dt)<.013f){previous=&old;break;}
            }
            const auto at=anchor(z,r.p);
            if(!king){
                if(!previous&&eta>0)put(z.arcRole==1?Creature:Detour,at,23);
                continue;
            }
            if(!previous&&eta>.19f)put(Voice(Call1+move*3),at,32);
            lead.sent=previous&&previous->sent;
            if(eta<=.19f&&!lead.sent){
                if(eta>0)put(Voice(Launch1+move*3),at,32);
                lead.sent=true;
            }
            if(z.kind==flight::Drain&&eta<0&&previous&&previous->eta>=0)
                put(Voice(Hit1+move*3),at,26);
        }
        // Resolve a contact only from a matching authoritative pulse. A
        // clearing, a swallowed network frame or a death is not a strike.
        if(!discontinuity)for(int j=0;j<gestures;++j){
            const auto& old=prior[j];
            if(old.key>=4||old.shape==flight::Drain||old.eta>(elapsed+.01f)*flight::Dt)continue;
            for(int i=0;i<r.nFx;++i){
                const auto& e=r.fx[i];
                if(e.kind!=flight::Pulse||e.attack!=1||e.c.x!=20||e.c.y!=float(old.shape)||
                   distance(e.p,old.origin)>.01f)continue;
                flight::Zone z;z.kind=old.shape;z.a=e.p;z.b=e.b;
                put(Voice(Hit1+3*old.key),anchor(z,r.p),26);
            }
        }
        gestures=used;std::copy_n(current,used,prior);

        // Count from the cue we actually heard, even after a skipped update.
        constexpr int hold=22, recovery=12;
        warning=std::max(0,warning-elapsed);
        // Reserve warning room before admitting steps or reactions.
        for(int rank=8;rank>=1&&out.count<Frame::Capacity;--rank)
            for(int k=0;k<Count&&out.count<Frame::Capacity;++k){
                if(chapterVoiceInfo[k].priority!=rank||candidates[k].gain<=0)continue;
                Event& e=out.events[out.count++];
                e=candidates[k];
                const int count=chapterVoiceInfo[k].variants;
                // Independent of the loot generator. Never repeat a take
                // for the same family when two or more are available.
                const uint32_t salt=seed^(uint32_t(stamp)*2654435761u+uint32_t(k)*37);
                const int shift=count>1?1+int(salt%uint32_t(count-1)):0;
                variant[k]=(variant[k]+shift)%count;
                e.take=variant[k]+1;
                gaps[k]=chapterVoiceInfo[k].spacing;
                if(rank>=5)warning=hold+recovery;
            }
        if(nearby>=9)release=100;
        else release=std::max(0,release-elapsed);
        const bool fighting=active&&foe&&distance(foe->p,r.p)<31.f;
        auto ramp=[&](float& v,bool rise,float on,float off){
            v=std::clamp(v+(rise?on:-off)*elapsed*flight::Dt,0.f,1.f);
        };
        ramp(air,active,1.45f,3.2f);
        ramp(horde,active&&release>0,1.8f,.75f);
        ramp(duel,fighting,1.45f,1.1f);
        ramp(late,fighting&&phase,1.9f,1.4f);
        if(!muted){
            // Keep the attack clear, then bring all backing layers back together.
            const float t=std::min(1.f,warning/float(recovery));
            out.space=1.f-.45f*t*t*(3.f-2.f*t);
            if(terrain){
                out.bed=air*(1-.65f*duel);
                out.road=air*(1-duel)*out.space;
                out.surge=out.road*horde;
            }
            out.battle=air*duel*out.space;
            out.fury=out.battle*late;
        }
        return out;
    }
};
}
