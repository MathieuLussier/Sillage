#pragma once
#include "Flight.h"
#include <cstdint>
#include <cmath>

namespace sail {
// This state never participates in simulation, replication or run saves.
// A threat interrupts the first reading and defers the tip without marking it read.
struct FirstSteps {
    enum Topic { Banks, Vote, Link, Loot, Down, Glossary, Hunt, Dungeon, Count };
    int current=-1,review=-1;
    float since=0,next=0,quietSince=-1;
    bool over=false;
    // Keep a clear window for the six marks on the ground between
    // the two fires. The triangle itself still uses the true bearing.
    // At 16:9 the team cards end at x=429. A 156 px label fits
    // above the pointer, between the group and the first footprints.
    struct ForkSign {float x,y,captionY;};
    static ForkSign forkSign(float horizontal,float vertical,float wave,bool reduced){
        const float pulse=reduced?0.f:wave;
        const float side=horizontal<0?-1.f:1.f;
        const float py=450+vertical*215.f;
        return {800+side*280.f+horizontal*pulse,py+vertical*pulse,py-41.f};
    }
    static bool quiet(const flight::Run& run){
        if(run.dead||run.reward||run.flash>0||run.hp<=0||run.nZones>0||run.eventTime>0)return false;
        for(int i=0;i<run.nEnemies;++i){
            const auto& e=run.enemies[i];
            const float x=e.p.x-run.p.x,y=e.p.y-run.p.y;
            if(e.hp>0&&(x*x+y*y<196||e.warn>0))return false;
        }
        for(int i=0;i<run.nShots;++i)if(run.shots[i].hostile)return false;
        return true;
    }
    void hide(){current=-1;quietSince=-1;over=false;}
    void startRun(){hide();next=0;}
    int wanted(const flight::Run& run,std::uint32_t seen)const{
        if(flight::expedition(run.act)){
            // Warn on approach, before the brazier or hunt is triggered.
            const auto near=[&](flight::V p){
                const float x=p.x-run.p.x,y=p.y-run.p.y;
                return x*x+y*y<22.f*22.f;
            };
            if(!(seen&(1u<<Hunt)))for(int site:{5,8})
                if(!(run.act.started&(1<<site))&&near(flight::land(run.act).sites[site].p))return Hunt;
            if(!(seen&(1u<<Dungeon)))for(int site:{6,7})
                if(!flight::hallStep(run.act,site)&&near(flight::chamber(run.act,site,0)))return Dungeon;
        }
        if(run.act.taken&&!(seen&(1u<<Loot)))return Loot;
        if(run.resonance.fusion&&!(seen&(1u<<Link)))return Link;
        if(run.level>1&&!(seen&(1u<<Vote)))return Vote;
        if(!run.act.started&&run.seconds<17&&!(seen&(1u<<Banks)))return Banks;
        if(run.level>=3&&!(seen&(1u<<Glossary)))return Glossary;
        return -1;
    }
    bool step(float now,bool safe,int topic,std::uint32_t& seen,bool dismiss){
        if(!safe){hide();return false;}
        if(quietSince<0)quietSince=now;
        if(current>=0){
            if(dismiss||now-since>=7.f){
                seen|=1u<<current;hide();next=now+15.f;return true;
            }
            if(current!=topic)hide();
            return false;
        }
        if(topic>=0&&topic<Count&&now>=next&&now-quietSince>=1.1f){
            current=topic;since=now;
        }
        return false;
    }
};
}
