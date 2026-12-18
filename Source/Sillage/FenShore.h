// The playable shoreline is sampled from the same signed distance field as
// the bank projector. One vertex-colour terrain per run, no runtime collision,
// no contribution to the navmesh. Negative distance means open water.
#pragma once
#include "Flight.h"
#include <algorithm>

namespace flight {
// Same side chamber as closestTrail. Its passage runs parallel to X.
inline float sideDepth(const FenLayout& map,int h,float x,float y){
    const auto& room=map.annex[h];
    if(!room.radius)return -1000;
    const float from=map.node[30+2*h].x,to=room.p.x;
    const float u=std::clamp(x,std::min(from,to),std::max(from,to));
    const float dy2=(y-room.p.y)*(y-room.p.y);
    return std::max(room.radius-std::sqrt((x-to)*(x-to)+dy2),
                      3.6f-std::sqrt((x-u)*(x-u)+dy2));
}
// The same roof mask removes rain above a corridor and excludes exterior
// scatter from its masonry. The mouth is the junction, not a global latitude.
inline bool inMarshHall(const Act& act,const FenLayout& map,float x,float y,float extra=0){
    for(int id:{6,7})if(dungeon(act,id)){
        if(sideDepth(map,id-6,x,y)>=-extra)return true;
        const auto& mouth=map.node[29+2*(id-6)];
        const auto& room=map.sites[id];
        if((y-mouth.y)*(room.p.y<0?-1.f:1.f)<-extra)continue;
        auto square=[](float v){return v*v;};
        if(square(x-room.p.x)+square(y-room.p.y)<square(room.radius+extra))return true;
        for(int k=30+(id-6)*2;k<32+(id-6)*2;++k){
            const auto& e=map.spans[k];
            const auto p=map.node[e.a];
            const float f=std::clamp(((x-p.x)*e.axis.x+(y-p.y)*e.axis.y)*e.inverse,0.f,1.f);
            if(square(x-p.x-f*e.axis.x)+square(y-p.y-f*e.axis.y)<square(e.radius+extra))return true;
        }
    }
    return false;
}
struct MarshSample {
    float shore=-1000, road=1000;
    int site=0,neighbour=0;
    float blend=0;
};
inline MarshSample sampleMarsh(const FenLayout& map,float x,float y){
    MarshSample out;
    float nearest=1.e8f,next=1.e8f;
    for(int i=0;i<SiteCount;++i){
        const auto& l=map.sites[i];
        const float dx=x-l.p.x,dy=y-l.p.y,d2=dx*dx+dy*dy;
        if(d2<nearest){
            next=nearest;out.neighbour=out.site;
            nearest=d2;out.site=i;
        }else if(d2<next){next=d2;out.neighbour=i;}
        out.shore=std::max(out.shore,l.radius-std::sqrt(d2));
    }
    const float slope=std::clamp((std::sqrt(next)-std::sqrt(nearest))/18.f,0.f,1.f);
    out.blend=.5f*(1-slope*slope*(3-2*slope));
    for(int h:{0,1})out.shore=std::max(out.shore,sideDepth(map,h,x,y));
    for(int i=0;i<map.spanCount;++i){
        const auto& e=map.spans[i];
        float dx=x-map.node[e.a].x,dy=y-map.node[e.a].y;
        const float t=std::clamp((dx*e.axis.x+dy*e.axis.y)*e.inverse,0.f,1.f);
        dx-=t*e.axis.x;dy-=t*e.axis.y;
        float distance=std::sqrt(dx*dx+dy*dy);
        out.shore=std::max(out.shore,e.radius-distance);
        out.road=std::min(out.road,distance+(i>=12?.84f:0.f));
    }
    return out;
}
}
