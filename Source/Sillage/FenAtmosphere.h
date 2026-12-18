#pragma once
#include "Flight.h"

// Presentation is a pure function of the map, the replicated expedition
// clock and a point. Camera, audio, peer and replay can query independently.
namespace flight {
enum FenRegion { Wharf, Weald, Peat, Hamlet, Abbey, Heart, RegionCount };
enum FenSky { Gloaming, Drizzle, Tempest, Veil, RedMoon, SkyCount };
inline constexpr int sectorOf(int site){
    constexpr int biome[SiteCount]={Wharf,Wharf,Weald,Peat,Heart,Hamlet,Abbey,Abbey,Weald};
    return site>=0&&site<SiteCount?biome[site]:Wharf;
}
inline int fenSector(const Act& act,V at){
    float best=1.e9f;
    int nearest=0;
    const auto& map=land(act);
    for(int j=0;j<SiteCount;++j){
        const auto p=map.sites[j].p;
        const float x=at.x-p.x,y=at.y-p.y,d=x*x+y*y;
        if(d<best){best=d;nearest=j;}
    }
    return sectorOf(nearest);
}
inline int fenSector(const Run& r){return fenSector(r.act,r.p);}
inline constexpr int FrontSeconds=69;
inline constexpr int fenWeather(uint32_t seed,int seconds){
    // Showers gather into a storm or clear into mist. Red moon occurs just
    // once per cycle. No consumption of the combat or loot random stream.
    constexpr int fronts[]={Gloaming,Drizzle,Tempest,Veil,Gloaming,Veil,Drizzle,
                            Tempest,Drizzle,Gloaming,Veil,RedMoon,Veil,Drizzle,Gloaming,Veil};
    const unsigned bias=(seed*0x9e3779b9u)>>28;
    return fronts[(bias+unsigned(seconds/FrontSeconds))%16u];
}
inline int fenWeather(const Run& r){return fenWeather(r.seed,r.seconds);}
inline float fenThunder(const Run& r){
    if(fenWeather(r)!=Tempest)return 0;
    // Four distant rumbles in the middle of the front. No flashing burst.
    const float local=float(r.seconds%FrontSeconds)+r.tick*Dt;
    const float strikes[]={11.f,27.f,38.f,57.f};
    for(float t:strikes){
        const float age=local-t-float((r.seed>>5)%3u);
        if(age>=0&&age<1.8f){
            const float w=age<.27f?age/.27f:(1.8f-age)/1.53f;
            return w*w*(3-2*w);
        }
    }
    return 0;
}
}
