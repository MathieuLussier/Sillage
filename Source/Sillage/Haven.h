#pragma once
#include "Flight.h"
#include "CoreMinimal.h"

namespace haven {
using V=flight::V;
enum Station { Smith, Library, Armourer, Vendor, Map, Dummy, Total };
inline constexpr V sites[Total]={{4.5f,-6.4f},{4.5f,0},{4.5f,6.4f},{-.8f,8},{1,0},{-4,0}};
inline float gap(V a,V b){return FMath::Square(a.x-b.x)+FMath::Square(a.y-b.y);}
inline V spawn(int i){return {-1.35f,(i%2?1.f:-1.f)*(i<2?1.33f:3.f)};}
inline V walk(V p,V wish,float dt){
    const float k=FMath::Clamp(dt,0.f,.08f)*6.f/FMath::Sqrt(FMath::Max(1.f,gap(wish,{})));
    p.x=FMath::Clamp(p.x+wish.x*k,-6.45f,4.72f);
    p.y=FMath::Clamp(p.y+wish.y*k,-9.f,8.f);
    for(int i=Map;i<=Dummy;++i){
        auto c=sites[i];float d=FMath::Sqrt(gap(p,c)),r=i==Map?1.46f:.92f;
        if(d<r&&d>.001f)p={c.x+(p.x-c.x)*r/d,c.y+(p.y-c.y)*r/d};
    }
    return p;
}
inline int nearby(V p){
    int pick=-1;float best=2.48f*2.48f;
    for(int j=0;j<Total;++j)if(gap(p,sites[j])<best){pick=j;best=gap(p,sites[j]);}
    return pick;
}
// Presentation of the camp dummy only. These counters never act as
// combat input edges and are not part of the checkpoint or the ledger.
struct Rehearsal {
    uint32 swings=0;
    uint16 casts=0,techniques=0,ticks=0;
    uint8 nextBeat=0,feast=0;
    float reload=0;
    bool valid()const{
        return FMath::IsFinite(reload)&&reload>=0&&reload<=5&&ticks<=300&&
            nextBeat<=flight::TwinAxe&&(feast==0||feast==6||feast==8);
    }
    void record(const flight::Run& r){
        for(int j=0;j<r.nFx;++j)if(r.fx[j].kind==flight::Fire)++swings;
        casts=uint16(r.casts);techniques=uint16(r.skill.uses);ticks=r.power.ticks;
        nextBeat=uint8(flight::weaponBeat(r));
        feast=uint8(r.pilot==5?flight::feastStrikes(r):0);
        reload=FMath::Max(0.f,r.fire);
    }
};
static_assert(sizeof(Rehearsal)==16);
struct Visitor{
    V p{},v{},dir{-1,0};
    Rehearsal practice;
    bool placed=false;
    void move(int seat,V input,float dt){
        if(!placed){p=spawn(seat);placed=true;}
        const auto dest=walk(p,input,dt);
        const float step=FMath::Max(dt,.0001f);
        v={(dest.x-p.x)/step,(dest.y-p.y)/step};
        if(gap(v,{})>.01f)dir=v;
        p=dest;
    }
};
}
