#pragma once
#include "FlightUI.h"
#include "ActMusic.h"
#include "FenAtmosphere.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"

// One stereo stream with bounded polyphony and per-cue cooldowns.
struct FOrchestre
{
    static constexpr int SteamCue=50, PrisonCue=51, SoulCue=52;
    static constexpr int FileCount=119;
    struct FVoice { int id; float cursor,pitch,gain,pan; };
    // Offline capture uses the same sample mixer and avoids device timing.
    bool capture=false;
    TArray<uint8> recording;
    int recordTick=0;
    TStrongObjectPtr<USoundWaveProcedural> Bus;
    TWeakObjectPtr<UAudioComponent> Device;
    TArray<uint8> Samples[FileCount];
    TArray<FVoice> Voices;
    float Cool[FileCount]={}, Weights[4]={1,0,0,0}, Lowpass=0;
    float FusionGain=1;
    FActMusic score;
    TArray<uint8> themes[FActMusic::Tracks];
    int loadedThemes=0;
    int Beat=0, Files=0, Biome=0;
    uint64 Sent=0;
    FRandomStream Tape{71326};
    void Init(UWorld* world)
    {
        for(int i=0;i<FileCount;++i)
        {
            FString name=i>=25?FString::Printf(TEXT("s%d"),i-5):i<20?FString::Printf(TEXT("s%d"),i):(i==24?TEXT("wind"):FString::Printf(TEXT("m%d"),i-20));
            if(FFileHelper::LoadFileToArray(Samples[i],*(FPaths::ProjectContentDir()/TEXT("Score")/(name+TEXT(".pcm")))) && Samples[i].Num()>=4 && Samples[i].Num()%4==0) ++Files;
        }
        for(int i=0;i<FActMusic::Tracks;++i){
            FString name=i==FActMusic::Finale?TEXT("laurel.pcm"):FString::Printf(TEXT("act%d.pcm"),i);
            if(FFileHelper::LoadFileToArray(themes[i],*(FPaths::ProjectContentDir()/TEXT("Score")/name))
                &&themes[i].Num()>=4&&themes[i].Num()%4==0)++loadedThemes;
        }
        if(Files!=FileCount||capture) return;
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
    static bool Priority(int id){
        return id==4||id==11||id==45||id==29||id==44||id==48||id==49||(id>=53&&id<=60)||id==75||id==77||id==86||id==117;
    }
    void Fire(int id,float pitch=1,float gain=1,float pan=0)
    {
        if((!Bus&&!capture)||id<0||id>=FileCount||gain<=0||Files!=FileCount)return;
        constexpr float volume[]={.12f,.21f,.23f,.22f,.7f,.57f,.8f,.3f,.42f,.56f,.8f,.19f,.49f,.57f,.21f,.35f,.22f,.35f,.42f,.72f,0,0,0,0,0,.225f,.32f,.29f,.39f,.69f,.62f,.72f,.57f,.57f,.60f,
            .115f,.117f,.092f,.129f,.27f,.21f,.17f,.21f,.47f,.78f,.41f,.11f,.082f,.88f,.83f,
            .33f,.33f,.295f,
            .44f,.43f,.42f,.48f,.41f,.43f,.47f,.45f, .24f,.25f,.19f,.28f,.23f,.24f,.23f,.22f,
            .53f,.21f,.25f,.27f,.24f,.24f,.68f,.51f,.67f,.45f,0,0,0,.12f,.49f,.21f,.33f,.64f,.27f,.18f,
            0.18f,0.18f,0.18f,0.18f,0.18f,0.18f,0.18f,0.18f,0.18f,0.56f,0.56f,0.56f,0.56f,0.56f,0.56f,0.56f,0.56f,0.56f,0.59f,0.59f,0.59f,0.59f,0.59f,0.59f,0.59f,0.59f,0.59f,0.285f,0.72f,0.31f};
        static_assert(UE_ARRAY_COUNT(volume)==FileCount);
        const bool fusion=id>=SteamCue&&id<=SoulCue;
        if(Cool[id]>0){
            // A batch of simultaneous hits can arrive farthest first. Keep the
            // nearest sound until mixing starts, then never interrupt its tail.
            if(fusion||(id>=53&&id<=68))for(auto& v:Voices)if(v.id==id&&v.cursor==0&&v.gain<volume[id]*gain){
                v.gain=volume[id]*gain;v.pan=FMath::Clamp(pan,-.7f,.7f);break;
            }
            return;
        }
        // Reserve headroom for danger signals, even in a group of four.
        const bool bed=(id>=35&&id<=42)||id==46||(id>=61&&id<=74)||id==116||id==118;
        if(Voices.Num()>=(id==44||id==48||id==49?26:Priority(id)?24:bed?13:21))return;
        // The fastest runs sound every other landing. All cues still start on
        // actual contacts. Keep room for the warning and frost transients.
        constexpr float delays[]={.178f,.151f,.154f,.158f,2.43f,2.65f,3.61f,3.74f,.104f,.041f,.53f,.224f,.12f,3.05f,.78f,
            .71f,.91f,.84f,
            .38f,.52f,.41f,.61f,.62f,.47f,.47f,.36f, .21f,.22f,.23f,.21f,.23f,.22f,.23f,.21f,
            5.f,3.f,3.f,3.f,3.f,.36f,2.f,2.f,.72f,.72f,0,0,0,.094f,.56f,.12f,.24f,2.7f,.21f,.23f,
            0.088f,0.088f,0.088f,0.088f,0.088f,0.088f,0.088f,0.088f,0.088f,0.117f,0.117f,0.117f,0.117f,0.117f,0.117f,0.117f,0.117f,0.117f,0.185f,0.185f,0.185f,0.185f,0.185f,0.185f,0.185f,0.185f,0.185f,0.118f,0.44f,0.186f};
        static_assert(UE_ARRAY_COUNT(delays)==FileCount-35);
        Cool[id]=id>=35?delays[id-35]:id==11?.46f:id==25?.246f:id==26?.19f:id==27?.15f:id==1||id==2?.065f:.042f;
        const float drift=id==44||id==48||id==49?1.f:
            fusion?Tape.FRandRange(.982f,1.018f):Tape.FRandRange(.932f,1.074f);
        Voices.Add({id,0,pitch*drift,volume[id]*gain,FMath::Clamp(pan,-.7f,.7f)});
    }
    void Effect(const flight::Fx& event,const flight::Run& listener){
        const float dx=event.p.x-listener.p.x,dy=event.p.y-listener.p.y;
        const int kind=event.kind;
        const bool danger=kind==flight::Alarm||kind==flight::Major;
        const float range=danger?28.f:17.f;
        const float gain=1.f-FMath::SmoothStep(3.f,range,FMath::Sqrt(dx*dx+dy*dy));
        int id=flight::cue(kind);
        if(kind==flight::Fire)id=89+FMath::Clamp(int(event.value),0,8);
        if(kind==flight::Kill&&event.c.x>=26&&event.c.x<=33)id=61+int(event.c.x)-26;
        if(kind==flight::FrostBreak)id=43;
        if(kind==flight::SteamBurst)id=SteamCue;
        if(kind==flight::StarPrison)id=PrisonCue;
        if(kind==flight::SoulFire)id=SoulCue;
        const int hero=FMath::Clamp(int(event.c.x)-1,0,8);
        if(kind==flight::PowerWave&&event.c.y<0)id=107+hero;
        if(kind==flight::PowerCast)id=98+hero;
        if(kind==flight::Critical)Fire(26,1,gain,dy/16);
        if(kind==flight::PetStrike)id=84;
        if(kind==flight::PetEnd||kind==flight::BoneBurst)id=85;
        if(kind==flight::BoneBurst&&event.c.y>0)id=115;
        if(kind==flight::Alarm&&event.value==30)id=86;
        if(kind==flight::Major||(kind==flight::Pulse&&event.c.x>=15))id=87;
        if(kind==flight::ShardGain)id=88;
        if(id>=0)Fire(id,kind==flight::Fire?1-event.value*.027f:1,gain,dy/16);
    }
    // Apply one gain to the complete stereo mix, including ambience and menu sounds.
    static int16 OutputSample(float sample, float gain)
    {
        return int16(FMath::Clamp(sample,-32760.f,32760.f)*gain);
    }
#include "FenSound.inl"
    float MasterGain=-1;
    void Step(const flight::Run& r,const sail::Settings& o,bool flying,bool paused,float dt,bool victory=false)
    {
        if((!Bus&&!capture)||Files!=FileCount)return;
        for(auto& t:Cool) t-=dt;
        int key=flying?1:0;
        if(flying && r.rest<=0)
        {
            if(r.nEnemies>19 || r.event>=0 || r.wave%3==0) key=2;
            for(int i=0;i<r.nEnemies;++i) if(r.enemies[i].type>=20){key=3;break;}
        }
        const int targetTheme=loadedThemes==FActMusic::Tracks?score.update(r,flying,victory,dt):-1;
        if(targetTheme>=0)key=-1;
        FenListen(r,flying&&flight::wideFen(r.act)&&!paused&&!victory,dt);
        for(int k=0;k<4;++k) Weights[k]=FMath::FInterpTo(Weights[k],k==key?1.f:0.f,dt,1.8f);
        Lowpass=FMath::FInterpTo(Lowpass,paused?.54f:1.f,dt,8);
        float fx=.01f*o.effects, music=.0085f*o.music*Lowpass;
        const float pitches[]={1,.75f,1.5f,1.25f,.62f};
        const float speed=pitches[flying?r.biome:0];
        if(flying && !r.act.active && !paused && r.velocity.x*r.velocity.x+r.velocity.y*r.velocity.y>12 && r.dashTime<=0) Fire(25,1.f-r.pilot*.029f);
        if(Biome!=r.biome && flying){Biome=r.biome;Fire(13,speed);}
        int need=capture?(recordTick++%3==2?534:533):FMath::Clamp((10240-Bus->GetAvailableAudioByteCount())/4,0,2560);
        if(need<192) return;
        const float target=.01f*o.master;
        if(MasterGain<0) MasterGain=target;
        int16 block[5120];
        const int16* pcm[FileCount];
        int lengths[FileCount];
        for(int i=0;i<FileCount;++i)
        {
            pcm[i]=reinterpret_cast<const int16*>(Samples[i].GetData());
            lengths[i]=Samples[i].Num()/4;
        }
        // Ramp each stem across the whole buffer. Carry loop phase independently
        // of the menu beat and resume a previous arrangement on backtracking.
        int active[FActMusic::Tracks],activeCount=0;
        float slope[FActMusic::Tracks]{};
        for(int k=0;k<FActMusic::Tracks;++k){
            float goal=k==targetTheme?1.f:0.f;
            if(goal==0&&score.weight[k]<.0002f){score.weight[k]=0;continue;}
            const float tau=victory&&targetTheme>=0?.105f:.63f;
            slope[k]=(goal-score.weight[k])*(1.f-FMath::Exp(-need/(32000.f*tau)))/need;
            active[activeCount++]=k;
        }
        // Let alerts cut through the fusion layers, with a short attack and
        // slower release. The score, footsteps and the warning itself stay put.
        float fusionTarget=1;
        for(const auto& v:Voices)if(Priority(v.id)&&v.gain>.03f){fusionTarget=.38f;break;}
        for(int i=0;i<need;++i)
        {
            FusionGain+=FMath::Clamp(fusionTarget-FusionGain,-1.f/256,1.f/3200);
            float l=0,rr=0;
            for(int k=0;k<4;++k) if(Weights[k]>.001f)
            {
                int phase=(Beat%lengths[k+20])*2;
                l+=pcm[k+20][phase]*music*Weights[k];
                rr+=pcm[k+20][phase+1]*music*Weights[k];
            }
            for(int j=0;j<activeCount;++j){
                int k=active[j];
                score.weight[k]+=slope[k];
                int& pos=score.cursor[k];
                const int frames=themes[k].Num()/4;
                if(pos>=frames){
                    if(k==FActMusic::Finale)continue;
                    pos=0;
                }
                const int16* pair=reinterpret_cast<const int16*>(themes[k].GetData())+2*pos++;
                const float level=music*score.weight[k];
                l+=pair[0]*level;rr+=pair[1]*level;
            }
            FenMix(l,rr,fx,music,pcm,lengths,active,activeCount);
            int windPhase=(int(Beat*speed)%lengths[24])*2;
            l+=pcm[24][windPhase]*fx*.37f;
            rr+=pcm[24][windPhase+1]*fx*.37f;
            for(int j=Voices.Num()-1;j>=0;--j)
            {
                auto& v=Voices[j];
                int phase=int(v.cursor)*2;
                const float level=v.id>=SteamCue&&v.id<=SoulCue?v.gain*FusionGain:v.gain;
                l+=pcm[v.id][phase]*level*fx*(1-v.pan);
                rr+=pcm[v.id][phase+1]*level*fx*(1+v.pan);
                v.cursor+=v.pitch;
                if(v.cursor>=lengths[v.id]) Voices.RemoveAtSwap(j,1,EAllowShrinking::No);
            }
            // Ramp over at most 10 ms at 32 kHz to avoid a click on mute.
            MasterGain+=FMath::Clamp(target-MasterGain,-1.f/320,1.f/320);
            block[i*2]=OutputSample(l,MasterGain);
            block[i*2+1]=OutputSample(rr,MasterGain);
            Beat=(Beat+1)%lengths[20];
        }
        if(capture)recording.Append(reinterpret_cast<const uint8*>(block),need*4);
        else Bus->QueueAudio(reinterpret_cast<const uint8*>(block),need*4);
        Sent+=need;
    }
};
