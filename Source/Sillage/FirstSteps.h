#pragma once
#include "Flight.h"
#include <cstdint>
#include <cmath>

namespace sail {
// This state never participates in simulation, replication or run saves.
// A threat interrupts the first reading and defers the tip without marking it read.
struct FirstSteps {
    enum Topic { Banks, Vote, Link, Loot, Down, Glossary, Count };
    int current=-1,review=-1;
    float since=0,next=0,quietSince=-1;
    bool voiced=false,over=false;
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
        if(run.act.taken&&!(seen&(1u<<Loot)))return Loot;
        if(run.resonance.fusion&&!(seen&(1u<<Link)))return Link;
        if(run.level>1&&!(seen&(1u<<Vote)))return Vote;
        if(!run.act.started&&run.seconds<17&&!(seen&(1u<<Banks)))return Banks;
        if(run.level>=3&&!(seen&(1u<<Glossary)))return Glossary;
        return -1;
    }
    bool step(float now,bool safe,int topic,std::uint32_t& seen,bool dismiss){
        voiced=false;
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
            current=topic;since=now;voiced=true;
        }
        return false;
    }
};
// Independent of polyphony and effect cooldowns. The guide has its own volume.
struct BellVoice {
    static constexpr int Length=8500;
    int cursor=Length;
    float level=0;
    void start(int volume){cursor=volume>0?0:Length;level=.01f*volume;}
    void mix(const std::int16_t* stereo,int frames,float gain,float& left,float& right){
        if(cursor>=Length||cursor>=frames)return;
        left+=stereo[2*cursor]*level*gain;
        right+=stereo[2*cursor+1]*level*gain;
        ++cursor;
    }
};
}
