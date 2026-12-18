#pragma once
#include "Flight.h"

// Local to each listener. Keep the old theme through the ambiguous part of a fork.
struct FActMusic {
    static constexpr int Finale=flight::SiteCount, Tracks=Finale+1;
    int site=-1, candidate=-1, cursor[Tracks]{};
    float settled=0, weight[Tracks]{};
    bool winning=false;
    int update(const flight::Run& r,bool playing,bool victory,float dt){
        if(victory&&!winning)cursor[Finale]=0;
        winning=victory;
        if(!playing||!r.act.active||victory){
            site=candidate=-1;settled=0;
            return victory&&cursor[Finale]<6*32000?Finale:-1;
        }
        auto distance=[&](int i){
            const auto p=flight::land(r.act).sites[i].p;
            float x=p.x-r.p.x,y=p.y-r.p.y;
            return x*x+y*y;
        };
        int best=0;
        for(int i=1;i<Finale;++i){
            if(i==4&&!flight::gateOpen(r.act))continue;
            if(distance(i)<distance(best))best=i;
        }
        if(site<0)site=best;
        if(best!=candidate){candidate=best;settled=0;}
        if(best==site||distance(best)+24>distance(site))settled=0;
        else if((settled+=dt)>.34f)site=best;
        return site;
    }
};
