#pragma once
#include "FlightUI.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"

// One stereo stream with bounded polyphony and per-cue cooldowns.
struct FOrchestre
{
    struct FVoice { int id; float cursor,pitch,gain; };
    TStrongObjectPtr<USoundWaveProcedural> Bus;
    TWeakObjectPtr<UAudioComponent> Device;
    TArray<uint8> Samples[35];
    TArray<FVoice> Voices;
    float Cool[35]={}, Weights[4]={1,0,0,0}, Lowpass=0;
    int Beat=0, Files=0, Biome=0;
    uint64 Sent=0;
    FRandomStream Tape{71326};
    void Init(UWorld* world)
    {
        for(int i=0;i<35;++i)
        {
            FString name=i>=25?FString::Printf(TEXT("s%d"),i-5):i<20?FString::Printf(TEXT("s%d"),i):(i==24?TEXT("wind"):FString::Printf(TEXT("m%d"),i-20));
            if(FFileHelper::LoadFileToArray(Samples[i],*(FPaths::ProjectContentDir()/TEXT("Score")/(name+TEXT(".pcm")))) && Samples[i].Num()>=4) ++Files;
        }
        if(Files!=35) return;
        Bus.Reset(NewObject<USoundWaveProcedural>());
        Bus->NumChannels=2;
        Bus->SetSampleRate(32000);
        Bus->Duration=INDEFINITELY_LOOPING_DURATION;
        Bus->bLooping=false;
        Voices.Reserve(26);
        Device=UGameplayStatics::SpawnSound2D(world,Bus.Get(),.83f,1,0,nullptr,false,true);
    }
    void Stop()
    {
        if(Device.IsValid()) Device->Stop();
        Bus.Reset();
    }
    void Fire(int id,float pitch=1)
    {
        if(!Bus || id<0 || id>=35 || Cool[id]>0 || Voices.Num()>=25) return;
        constexpr float volume[]={.12f,.21f,.23f,.22f,.7f,.57f,.8f,.3f,.42f,.56f,.8f,.19f,.49f,.57f,.21f,.35f,.22f,.35f,.42f,.72f,0,0,0,0,0,.225f,.32f,.29f,.39f,.69f,.62f,.72f,.57f,.57f,.60f};
        static_assert(UE_ARRAY_COUNT(volume)==35);
        Cool[id]=id==11?.46f:id==25?.246f:id==26?.19f:id==27?.15f:id==1 || id==2?.065f:.042f;
        Voices.Add({id,0,float(pitch*Tape.FRandRange(.932f,1.074f)),volume[id]});
    }
    // Apply one gain to the complete stereo mix, including ambience and menu sounds.
    static int16 OutputSample(float sample, float gain)
    {
        return int16(FMath::Clamp(sample,-32760.f,32760.f)*gain);
    }
    float MasterGain=-1;
    void Step(const flight::Run& r,const sail::Settings& o,bool flying,bool paused,float dt)
    {
        if(!Bus) return;
        for(auto& t:Cool) t-=dt;
        int key=flying?1:0;
        if(flying && r.rest<=0)
        {
            if(r.nEnemies>19 || r.event>=0 || r.wave%3==0) key=2;
            for(int i=0;i<r.nEnemies;++i) if(r.enemies[i].type>=20){key=3;break;}
        }
        for(int k=0;k<4;++k) Weights[k]=FMath::FInterpTo(Weights[k],k==key?1.f:0.f,dt,1.8f);
        Lowpass=FMath::FInterpTo(Lowpass,paused?.54f:1.f,dt,8);
        float fx=.01f*o.effects, music=.0085f*o.music*Lowpass;
        const float pitches[]={1,.75f,1.5f,1.25f,.62f};
        const float speed=pitches[flying?r.biome:0];
        if(flying && !paused && r.velocity.x*r.velocity.x+r.velocity.y*r.velocity.y>12 && r.dashTime<=0) Fire(25,1.f-r.pilot*.029f);
        if(Biome!=r.biome && flying){Biome=r.biome;Fire(13,speed);}
        int need=FMath::Clamp((10240-Bus->GetAvailableAudioByteCount())/4,0,2560);
        if(need<192) return;
        const float target=.01f*o.master;
        if(MasterGain<0) MasterGain=target;
        int16 block[5120];
        const int16* pcm[35];
        int lengths[35];
        for(int i=0;i<35;++i)
        {
            pcm[i]=reinterpret_cast<const int16*>(Samples[i].GetData());
            lengths[i]=Samples[i].Num()/4;
        }
        for(int i=0;i<need;++i)
        {
            float l=0,rr=0;
            for(int k=0;k<4;++k) if(Weights[k]>.001f)
            {
                int phase=(Beat%lengths[k+20])*2;
                l+=pcm[k+20][phase]*music*Weights[k];
                rr+=pcm[k+20][phase+1]*music*Weights[k];
            }
            int windPhase=(int(Beat*speed)%lengths[24])*2;
            l+=pcm[24][windPhase]*fx*.37f;
            rr+=pcm[24][windPhase+1]*fx*.37f;
            for(int j=Voices.Num()-1;j>=0;--j)
            {
                auto& v=Voices[j];
                int phase=int(v.cursor)*2;
                l+=pcm[v.id][phase]*v.gain*fx;
                rr+=pcm[v.id][phase+1]*v.gain*fx;
                v.cursor+=v.pitch;
                if(v.cursor>=lengths[v.id]) Voices.RemoveAtSwap(j,1,EAllowShrinking::No);
            }
            // Ramp over at most 10 ms at 32 kHz to avoid a click on mute.
            MasterGain+=FMath::Clamp(target-MasterGain,-1.f/320,1.f/320);
            block[i*2]=OutputSample(l,MasterGain);
            block[i*2+1]=OutputSample(rr,MasterGain);
            Beat=(Beat+1)%lengths[20];
        }
        Bus->QueueAudio(reinterpret_cast<const uint8*>(block),need*4);
        Sent+=need;
    }
};
