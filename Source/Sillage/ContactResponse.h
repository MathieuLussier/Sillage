#pragma once
#include "Flight.h"

// Presentation only. The impact axis is hero -> victim at the damage step.
// Only the dedicated projectile effects know the direction of flight.
namespace sillage::contact {
constexpr float Duration=9*flight::Dt;
inline bool impact(const flight::Fx& f){
    return (f.kind==flight::Impact||f.kind==flight::Critical)&&f.value>0;
}
inline int victim(const flight::Fx& f){
    return impact(f)&&f.b.y>0&&f.b.y<=16777216.f&&f.b.y==float(int(f.b.y))?int(f.b.y):0;
}
inline bool secondary(const flight::Fx& f){
    return f.family==flight::MinionHit||f.family==flight::WoundHit||f.family==flight::FlameHit;
}
// Keep a short volley on a single clock. A personal strike can take over
// immediately from a pet or another seat; repeats must not hold the pose.
inline int priority(const flight::Fx& f,int seat){
    return (seat<0||int(f.owner)==seat?4:0)+(secondary(f)?0:2)+(f.kind==flight::Critical);
}
// Same continuity rule as Playback::render. A stable slot or model is not
// sufficient: an ID can be reused by a younger enemy of the same breed.
struct Life {
    int uid=0,type=0,breed=0;
    float age=0;
    static Life of(const flight::Enemy& e){return {e.uid,e.type,int(e.breed),e.age};}
    bool matches(const flight::Enemy& e)const{
        return uid==e.uid&&type==e.type&&breed==int(e.breed)&&e.age>=age;
    }
};
// Local to one guest draw. The two masks index different arrays of the view:
// an earlier pose may have ended even if there are no new effects at all.
struct GuestContacts {
    bool replaced[flight::MaxEnemies]{};
    bool retired[flight::MaxFx]{};
    bool hasReplacements=false;
};
struct Response {
    Life life{};
    flight::V axis{};
    float age=0,strength=0;
    int uid=0,rank=-1;
    // Observe before grouping, and on frames with no new effects.
    bool observe(const flight::Enemy& e,bool crossedLife=false){
        const bool replaced=crossedLife||(life.uid&&!life.matches(e));
        if(replaced||(uid&&uid!=e.uid))*this={};
        life=Life::of(e);
        return replaced;
    }
    bool start(const flight::Fx& f,float gain,int seat=-1){
        const int target=victim(f);
        if(!target||(life.uid&&life.uid!=target))return false;
        const int next=priority(f,seat);
        if(rank>next||(rank==next&&(age<5*flight::Dt||secondary(f))))return false;
        uid=target;rank=next;axis=f.c;age=0;
        strength=(f.kind==flight::Critical?1.f:.78f)*(secondary(f)?.52f:1.f)*gain;
        return true;
    }
    float advance(const flight::Enemy& e,float dt,bool reducedMotion){
        observe(e);
        if(rank<0)return 0;
        age+=dt;
        if(age>=Duration||e.hp<=0){
            rank=-1;age=0;uid=0;axis={};strength=0;
            return 0;
        }
        // A warning cancels movement permanently for this hit. Its priority
        // lasts until the original deadline even when the queue drops the mark.
        if(e.warn>0||e.rush>0){uid=0;axis={};strength=0;}
        if(!uid)return 0;
        const float mass=e.type>=20?.21f:e.type>=15||e.breed==4||e.type==5?.42f:
                         e.type==4||e.type==6||e.breed==2||e.breed==7||e.breed==8?.67f:1.f;
        const float t=age/Duration;
        return strength*mass*(reducedMotion?.25f:1.f)*(1-t*t*(3-2*t));
    }
};
}
