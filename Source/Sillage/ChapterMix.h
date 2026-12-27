#pragma once
#include "CampaignCues.h"

// Interleaved stereo, 32 kHz. All event and layer decisions are made once
// per step or block. No file access, allocation or RNG in the sample loop.
namespace chapter_listen {
struct Stereo {
    const int16_t* pcm=nullptr;
    int frames=0;
    bool valid()const{return pcm&&frames>0;}
};
inline constexpr int takes(VoiceInfo info){return info.variants?info.variants:1;}
struct Bank {
    Stereo clips[Count][3]{};
    int place=-1,chief=-1;
    bool available()const{
        if(chief<0)return false;
        for(int j=0;j<Count;++j){
            const auto& info=chapterVoiceInfo[j];
            if(info.local()&&place<0)continue;
            for(int k=0;k<takes(info);++k)if(!clips[j][k].valid())return false;
        }
        return (place<0||clips[Road][0].frames==3*clips[Crowd][0].frames)&&
            clips[Fight][0].frames==3*clips[Fury][0].frames;
    }
};
struct Mixer {
    static constexpr int Lanes=10;
    struct Playing {
        Stereo track{};
        int frame=0,priority=0;
        float l=0,r=0;
        Voice cue=Count;
    };
    struct Layer {
        Stereo wave{};
        int position=0,remaining=0;
        float level=0,goal=0,delta=0;
        void target(float value,int frames){
            if(!wave.valid())return;
            remaining=frames;goal=value;
            delta=(goal-level)/float(frames);
        }
        void play(float& l,float& r){
            if(!wave.valid())return;
            // Always land on the requested bus value, including true
            // zero. Accumulated float error must not bleed past a fade.
            if(remaining>0)level=--remaining?level+delta:goal;
            const auto* sample=wave.pcm+2*position;
            l+=sample[0]*level;r+=sample[1]*level;
            if(++position>=wave.frames)position=0;
        }
    };
    Frame latest{};
    Layer air{},way{},company{},combat{},finale{};
    Playing live[Lanes]{};
    int blockLeft=0;
    float coverGoal=0,underGoal=1;
    int playing=0,accepted=0,replaced=0,discarded=0,high=0;
    int hits[Count]{};
    float cover=0,advance=0,under=1,underStep=0,oldLeft=0,oldRight=0;
    bool ready=false;

    void attach(const Bank& bank){
        // No pointer into the previous map may survive a change of bank.
        playing=0;latest=Frame{};
        ready=bank.available();
        air={bank.clips[Air][0]};way={bank.clips[Road][0]};
        company={bank.clips[Crowd][0]};combat={bank.clips[Fight][0]};
        finale={bank.clips[Fury][0]};
        blockLeft=0;cover=0;under=1;advance=underStep=0;oldLeft=oldRight=0;
    }
    void queue(const Bank& bank,const Frame& next){
        if(!ready||next.place!=bank.place||next.chief!=bank.chief)return;
        latest=next;
        for(int k=0;k<next.count;++k){
            const auto& e=next.events[k];
            const auto& info=chapterVoiceInfo[e.voice];
            if(e.take<1||e.take>info.variants||e.series<0||
               e.series!=(info.local()?bank.place:bank.chief))continue;
            const int rank=info.priority;
            int slot=playing;
            if(slot==Lanes){
                slot=0;
                for(int j=1;j<playing;++j)if(live[j].priority<live[slot].priority||
                    (live[j].priority==live[slot].priority&&live[j].frame>live[slot].frame))slot=j;
                if(live[slot].priority>=rank){++discarded;continue;}
                // Keep a short natural tail across a priority change.
                const auto& cut=live[slot];
                const auto* data=cut.track.pcm+2*cut.frame;
                oldLeft+=data[0]*cut.l;oldRight+=data[1]*cut.r;
                ++replaced;
            }
            float level=e.gain*(rank>=6?.92f:rank>=4?.69f:.48f);
            // The four low calls of guardian 10 sit close to the duel bed.
            if(bank.chief==9&&(e.voice==Call1||e.voice==Call2||e.voice==Call3||e.voice==Call4))
                level*=1.3335214f; // +2.5 dB, both takes, before panning
            // Leave the first reaction and actual contacts intact. When another
            // reaction is still in its loud body, trim the new one once (-3 dB).
            if(e.voice==Wound){
                for(int j=0;j<playing;++j)if(live[j].cue==Wound&&live[j].frame<11200){
                    level*=.7079458f;
                    break;
                }
            }
            if(slot==playing)++playing;
            live[slot]={bank.clips[e.voice][e.take-1],0,rank,
                        level*(1-.63f*e.pan),level*(1+.63f*e.pan),e.voice};
            ++hits[e.voice];++accepted;high=std::max(high,playing);
        }
    }
    void begin(int frames,float effects,float music,bool active,bool paused){
        if(!ready||frames<1)return;
        const float duel=latest.battle/std::max(.55f,latest.space);
        const float target=active?std::clamp(latest.bed+(latest.place<0?1.f:.65f)*duel,0.f,1.f):0;
        const float blend=std::min(1.f,frames/(active?940.f:4920.f));
        blockLeft=frames;coverGoal=cover+(target-cover)*blend;
        advance=(coverGoal-cover)/frames;
        const float space=(active?latest.space:1.f)*(paused?.47f:1.f);
        underGoal=space;underStep=(space-under)/frames;
        const float score=active?music*.76f:0;
        air.target(active?effects*.61f*latest.bed*space:0,frames);
        way.target(score*latest.road,frames);
        company.target(score*.71f*latest.surge,frames);
        combat.target(score*latest.battle,frames);
        finale.target(score*.69f*latest.fury,frames);
    }
    void sample(float& l,float& r,float effects,float room){
        if(!ready)return;
        if(blockLeft>0&&!--blockLeft){cover=coverGoal;under=underGoal;}
        else if(blockLeft>0){cover+=advance;under+=underStep;}
        const float heritage=std::clamp(1.f-cover,0.f,1.f);
        l*=heritage;r*=heritage;
        float a=0,b=0;
        air.play(a,b);way.play(a,b);company.play(a,b);
        combat.play(a,b);finale.play(a,b);
        l+=a*(.64f+.36f*room)+effects*oldLeft;
        r+=b*(.64f+.36f*room)+effects*oldRight;
        oldLeft*=.96875f;oldRight*=.96875f;
        if(std::abs(oldLeft)<.01f)oldLeft=0;
        if(std::abs(oldRight)<.01f)oldRight=0;
        for(int j=playing-1;j>=0;--j){
            auto& voice=live[j];
            const float voiceGain=effects*(voice.priority>=5?1:room*under);
            const auto* pair=voice.track.pcm+2*voice.frame;
            l+=pair[0]*voice.l*voiceGain;r+=pair[1]*voice.r*voiceGain;
            if(++voice.frame==voice.track.frames)live[j]=live[--playing];
        }
    }
};
}
