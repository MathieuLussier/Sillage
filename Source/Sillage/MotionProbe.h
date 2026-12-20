#pragma once
#include "CoreMinimal.h"
#include "MotionScene.h"

// Game thread only. No output or per-actor storage unless the QA harness is on.
// Distinct namespaces keep an army, its owner and a hostile uid independent.
namespace sillage::probe {
inline constexpr uint64 Hero(int seat){return 0x100000000ull+uint32(seat);}
inline constexpr uint64 Minion(int seat,int slot){return 0x200000000ull+uint32(seat*5+slot);}
inline constexpr uint64 Foe(int uid){return 0x300000000ull+uint32(uid);}
inline const TCHAR* Label(int i){
    static const TCHAR* names[]={TEXT("idle"),TEXT("walk"),TEXT("run"),TEXT("turn"),TEXT("stop"),
        TEXT("strafe"),TEXT("dodge"),TEXT("attack"),TEXT("wall"),TEXT("live")};
    return names[i];
}
struct Contact {
    FVector heel{},toe{};
    int frame=-1;
    bool support=false;
};
struct Drift {
    int samples=0,contacts=0,restarts=0;
    double jump=0;
    double slip=0,penetration=0,lift=0;
};
struct Record {
    int frame=0,tick=0,id=0;
    uint64 actor=0;
    const TCHAR* what=nullptr;
    float value=0;
};
struct Study {
    int frame=0,tick=0,section=motion::Idle,invalid=0,overflow=0;
    bool team=false,combatProfile=false;
    uint32 sequence[4][3]{};
    int mask=0;
    float dt=0;
    // The QA camera follows the submitted point, including a bird mid-flight.
    int follow=0;
    uint64 subject=0;
    FVector focus{};
    TMap<uint64,Contact> feet;
    TMap<uint64,int> models;
    TSet<int> bends;
    TArray<Record> events;
    // Opt-in hero fixture only. Each record holds a header, three
    // instance axes and the exact displaced rows sent to the material.
    int skinHero=-1;
    TArray<uint8> skin;
    Drift phase[3][motion::Sections]{};
};
inline Study* active=nullptr;
inline void Event(const TCHAR* what,uint64 actor,int id,float value=0){
    if(!active)return;
    if(active->events.Num()>=32768){++active->overflow;return;}
    active->events.Add(Record{active->frame,active->tick,id,actor,what,value});
}
inline void Sound(int id){Event(TEXT("voice"),0,id);}
inline void Gesture(uint64 actor,int kind){
    if(!active)return;
    uint32 serial=0;
    if(active->team&&actor>=Hero(0)&&actor<=Hero(3)&&kind>=1&&kind<=3){
        const int seat=int(actor-Hero(0));
        if(!(active->mask&(1<<seat)))return;
        serial=active->sequence[seat][kind-1];
    }
    Event(TEXT("gesture"),actor,kind,float(serial));
}
// Record only a successful Draw. A loaded asset, a matching filename and a
// successful fixture can all coexist with the fallback renderer.
inline void Model(uint64 actor,int id,const FVector& at){
    if(!active)return;
    if(active->follow&&int(actor>>32)==active->follow&&(!active->subject||active->subject==actor)){
        active->subject=actor;
        active->focus=at;
    }
    const int* prior=active->models.Find(actor);
    if(prior&&*prior==id)return;
    active->models.Add(actor,id);
    Event(TEXT("model"),actor,id);
}

// heel and toe are rendered sole points (metres), NOT intended IK targets.
// Changing contact, disappearing, or missing a frame starts a fresh interval.
inline void Foot(uint64 actor,int limb,FVector heel,FVector toe,bool support,bool continuous=true){
    if(!active)return;
    auto& s=*active;
    const int group=int(actor>>32)-1;
    if(group<0||group>=3||limb<0||limb>=32||heel.ContainsNaN()||toe.ContainsNaN()){
        ++s.invalid;return;
    }
    auto& prev=s.feet.FindOrAdd((actor<<5)|uint64(limb));
    if(prev.frame==s.frame){++s.invalid;return;}
    // A planted-only comparison misses the very frame on which the
    // ankle returns to the ground. Retain those steps in the opt-in
    // skin fixture. Bits 1 and 2 distinguish release, swing and landing.
    if(s.skinHero>=0&&actor==Hero(0)&&limb<2&&prev.frame+1==s.frame&&s.dt>0){
        const double travel=FMath::Max((heel-prev.heel).Size(),(toe-prev.toe).Size());
        Event(TEXT("soleDelta"),actor,limb+2*int(prev.support)+4*int(support),float(travel));
    }
    auto& d=s.phase[group][s.section];
    if(support){
        ++d.contacts;
        const double h=FMath::Min(heel.Z,toe.Z);
        d.penetration=FMath::Max(d.penetration,-h);
        d.lift=FMath::Max(d.lift,h);
        if(prev.support&&prev.frame+1==s.frame&&s.dt>0){
            const auto delta=FMath::Max((heel-prev.heel).Size2D(),(toe-prev.toe).Size2D());
            if(continuous){
                ++d.samples;
                d.slip=FMath::Max(d.slip,delta/s.dt);
            }else{
                // Rebinding after a teleport or a change of scale is a
                // discontinuity. Keep the raw step in a separate counter.
                ++d.restarts;d.jump=FMath::Max(d.jump,delta);
                Event(TEXT("rebase"),actor,limb,float(delta));
            }
        }
    }
    prev={heel,toe,s.frame,support};
}
}
