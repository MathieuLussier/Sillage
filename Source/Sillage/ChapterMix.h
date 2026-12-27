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
// Stereo treatment for a single guardian cue, reset on each new take.
// Keep the low body of the blow. Dampen sustained ringing more than the
// initial contact, with a lighter touch on the player's dodge signal.
struct GuardianTone {
    struct Channel {float body=0,tail=0,z1=0,z2=0,last=0;};
    Channel left{},right{};
    float rate=0,dry=1,trim=1,decay=0;
    float b=0,a1=0,a2=0,depth=0;
    static float ring(int id,Voice voice,int take){
        // Narrow peaks in the 56–500 ms body of individual recordings.
        if(id==1){
            if(voice==Hit2&&take==2)return 2500;
            if(voice==Breath)return take==1?1510.f:1570.f;
            if(voice==Turn)return take==1?1720.f:1800.f;
        }else if(id==2){
            if(voice==Call1&&take==2)return 3000;
            if(voice==Hit3)return take==1?2085.f:2270.f;
            if(voice==Launch3)return take==1?2350.f:2510.f;
        }else if(id==4){
            if(voice==Call1)return take==1?1315.f:1380.f;
            if(voice==Hit3)return take==1?2245.f:2445.f;
            if(voice==End&&take==1)return 1485;
            if(voice==Launch1)return take==1?1490.f:1630.f;
            if(voice==Launch3&&take==1)return 2370;
        }else if(id==6&&voice==Call3&&take==2)return 3680;
        else if(id==7){
            if(voice==End&&take==1)return 2230;
            if(voice==Wound&&take!=1)return take==2?3180.f:1305.f;
        }
        return 0;
    }
    void setup(const Event& e){
        if(e.voice<Breath||e.voice>End)return;
        const int id=e.series+1;
        const bool alert=e.voice==Call1||e.voice==Call2||e.voice==Call3||e.voice==Call4;
        const bool bright=id==1||id==4||id==7||id==9||id==12;
        const bool strong=id==3||id==5||id==6||id==8||id==9||id==11||id==12;
        rate=alert?.24f:.18f;
        dry=(alert?.41f:.31f)-(bright?.08f:0.f);
        trim=(strong?.86f:1.f)*(alert?1.f:.95f);
        decay=alert?.26f:.52f;
        const float hz=ring(id,e.voice,e.take);
        if(hz>0){
            // Subtract a band-pass at the measured partial (Q = 4.5).
            const float omega=6.283185307f*hz/32000.f;
            const float alpha=std::sin(omega)/9.f;
            b=alpha/(1+alpha);a1=2*std::cos(omega)/(1+alpha);a2=2*b-1;
            depth=alert?.36f:.57f;
        }
    }
    float filter(Channel& c,float x,float weight)const{
        if(b>0){
            const float band=b*x+c.z1;
            c.z1=a1*band+c.z2;c.z2=a2*band-b*x;
            x-=depth*band;
        }
        c.body+=rate*(x-c.body);
        const float front=c.body+dry*(x-c.body);
        c.tail+=.16f*(front-c.tail);
        c.last=trim*(front+weight*(c.tail-front));
        return c.last;
    }
};
struct Mixer {
    static constexpr int Lanes=10;
    struct Playing {
        Stereo track{};
        int frame=0,priority=0;
        float l=0,r=0;
        Voice cue=Count;
        GuardianTone tone{};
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
                oldLeft+=(cut.tone.rate?cut.tone.left.last:data[0])*cut.l;
                oldRight+=(cut.tone.rate?cut.tone.right.last:data[1])*cut.r;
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
            live[slot].tone.setup(e);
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
            auto& tone=voice.tone;
            float x=pair[0],y=pair[1];
            if(tone.rate){
                // From 40 to 180 ms at 32 kHz, independent of block size.
                const float weight=tone.decay*std::clamp((voice.frame-1280)/4480.f,0.f,1.f);
                x=tone.filter(tone.left,x,weight);
                y=tone.filter(tone.right,y,weight);
            }
            l+=x*voice.l*voiceGain;r+=y*voice.r*voiceGain;
            if(++voice.frame==voice.track.frames)live[j]=live[--playing];
        }
    }
};
}
