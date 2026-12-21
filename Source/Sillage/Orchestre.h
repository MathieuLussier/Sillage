#pragma once
#include "MotionProbe.h"
#include "ContactMix.h"
#include "BestiaryAudio.h"
#include "FlightUI.h"
#include "ActMusic.h"
#include "FenAtmosphere.h"
#include "ChapterMix.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"

// One stereo stream with bounded polyphony and per-cue cooldowns.
struct FOrchestre
{
    static constexpr int SteamCue=50, PrisonCue=51, SoulCue=52;
    static constexpr int LegacyCount=119, FoeWarn=sillage::bestiary::Warn,
        FoeFall=sillage::bestiary::Fall;
    // Impacts share a budget with pets, dash used to share a recording
    // with weapon preparation. Keep the old takes for those neighbours.
    static constexpr int ImpactSample=sillage::bestiary::End, BlockSample=ImpactSample+1,
        BreakSample=BlockSample+1, DashSample=BreakSample+1, ReservedSample=DashSample+1,
        SparkSample=ReservedSample+1, ChainSample=SparkSample+1, DiscoverySample=ChainSample+1,
        PetEndSample=DiscoverySample+1, FileCount=PetEndSample+1;
    // Logical cue IDs drive budgets, independent of the selected recording.
    int LastTake[17]{},DarkCursor=0;
    float DarkLevel=0,Clatter=0,Room=1,Alert=0;
    bool SecondPhase=false;
    uint32 CrownSeed=0;
    static int Family(int id){
        if(id>=89&&id<98)return id-89;
        if(id==1||id==84)return 9;
        if(id==2||(id>=61&&id<=68)||id==85)return 10;
        if(id==3||id==26)return 11;
        if(id==7||id==14||id==15||id==27)return 12;
        if(id==88)return 13;
        if(id==4)return 14;
        if(id==5)return 15;
        if(id==8)return 16;
        return -1;
    }
    int Take(int family){
        int& last=LastTake[family];
        last=(last+Tape.RandRange(1,3))%4;
        return LegacyCount+4*family+last;
    }
    struct FVoice { int id,sample; float cursor,pitch,gain,pan; float bodyL=0,bodyR=0,rounding=0; };
    // Offline capture uses the same sample mixer and avoids device timing.
    bool capture=false;
    TArray<uint8> recording;
    int recordTick=0;
    TStrongObjectPtr<USoundWaveProcedural> Bus;
    TWeakObjectPtr<UAudioComponent> Device;
    TArray<uint8> Samples[FileCount];
    TArray<FVoice> Voices;
    float Cool[FileCount]={}, Weights[4]={1,0,0,0}, Lowpass=0;
    sillage::mix::Gate OwnerGate[FileCount]{};
    float FullDelay[FileCount]{};
    float FusionGain=1;
    FActMusic score;
    TArray<uint8> themes[FActMusic::Tracks];
    TArray<uint8> surge[FActMusic::Finale];
    int loadedThemes=0,loadedSurges=0;
    int Beat=0, Files=0, Biome=0;
    double windCursor=0;
    uint64 Sent=0;
    FRandomStream Tape{71326};
    // A region and a guardian can come from different series. Only keep
    // the active pair in memory, even with twelve complete sets on disk.
    TArray<uint8> ChapterClips[chapter_listen::Count][3];
    chapter_listen::Bank ChapterBank;
    chapter_listen::Listener Ear;
    chapter_listen::Mixer Arc;
    int ArcLoads=0,ArcMissing=0;
    bool ArcOn=false;
    void Listen(const flight::Run& run,bool muted=false){
        if((!Bus&&!capture)||!run.act.active||!run.campaign.chapter)return;
        auto next6=Ear.step(run,muted);
        if(next6.chief<0||flight::chapterStageOf(next6.chief)>flight::PublishedChapterStage)return;
        if(next6.place>=0&&flight::chapterStageOf(next6.place)>flight::PublishedChapterStage)return;
        if(ChapterBank.place!=next6.place||ChapterBank.chief!=next6.chief){
            ChapterBank={};
            ChapterBank.place=next6.place;ChapterBank.chief=next6.chief;
            int files6=0;
            for(int j6=0;j6<chapter_listen::Count;++j6){
                const auto& meta6=chapter_listen::chapterVoiceInfo[j6];
                const int index6=meta6.local()?next6.place:next6.chief;
                if(index6<0)continue;
                for(int k6=0;k6<chapter_listen::takes(meta6);++k6){
                    auto& buffer6=ChapterClips[j6][k6];
                    FString token6=UTF8_TO_TCHAR(meta6.key);
                    if(meta6.variants)token6+=FString::Printf(TEXT("-%d"),k6+1);
                    const auto path6=FPaths::ProjectContentDir()/TEXT("Score/Chapters")/
                        FString::Printf(TEXT("%02d"),index6+1)/(token6+TEXT(".pcm"));
                    if(!FFileHelper::LoadFileToArray(buffer6,*path6)||buffer6.Num()<4||buffer6.Num()%4)continue;
                    ChapterBank.clips[j6][k6]={reinterpret_cast<const int16*>(buffer6.GetData()),buffer6.Num()/4};
                    ++files6;
                }
            }
            Arc.attach(ChapterBank);
            ++ArcLoads;
            if(!Arc.ready)++ArcMissing;
            UE_LOG(LogTemp,Display,TEXT("ChapterSound place=%d guardian=%d files=%d ready=%d"),
                next6.place+1,next6.chief+1,files6,int(Arc.ready));
        }
        Arc.queue(ChapterBank,next6);
        ArcOn=Arc.ready;
        if(next6.space<1&&next6.count)Alert=FMath::Max(Alert,.24f);
    }
    void Init(UWorld* world)
    {
        for(int i=0;i<FileCount;++i)
        {
            FString name=i>=25?FString::Printf(TEXT("s%d"),i-5):i<20?FString::Printf(TEXT("s%d"),i):(i==24?TEXT("wind"):FString::Printf(TEXT("m%d"),i-20));
            if(FFileHelper::LoadFileToArray(Samples[i],*(FPaths::ProjectContentDir()/TEXT("Score")/(name+TEXT(".pcm")))) && Samples[i].Num()>=4 && Samples[i].Num()%4==0
                && (i!=ReservedSample||Samples[i].Num()==4*8500)) ++Files;
        }
        for(int i=0;i<FActMusic::Tracks;++i){
            FString name=i==FActMusic::Finale?TEXT("laurel.pcm"):FString::Printf(TEXT("act%d.pcm"),i);
            if(FFileHelper::LoadFileToArray(themes[i],*(FPaths::ProjectContentDir()/TEXT("Score")/name))
                &&themes[i].Num()>=4&&themes[i].Num()%4==0)++loadedThemes;
        }
        for(int i=0;i<FActMusic::Finale;++i){
            const FString file=FString::Printf(TEXT("surge%d.pcm"),i);
            if(FFileHelper::LoadFileToArray(surge[i],*(FPaths::ProjectContentDir()/TEXT("Score")/file))&&
               surge[i].Num()>=4&&surge[i].Num()%4==0&&FMath::Abs(themes[i].Num()-3*surge[i].Num())<=8)++loadedSurges;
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
        return id>=187||id==4||id==11||id==45||id==29||id==44||id==48||id==49||(id>=53&&id<=60)||id==75||id==77||id==86||id==117;
    }
    static bool Footfall(int id){
        return id==25||(id>=35&&id<=38)||id==46||id==82||id==116;
    }
    void Fire(int id,float pitch=1,float gain=1,float pan=0,bool personal=false)
    {
        if((!Bus&&!capture)||id<0||id>=FileCount||gain<=0||Files!=FileCount)return;
        // Share the old warning and death budgets across species, but keep
        // the timbre of the nearest speaker (including whole-wave kills).
        const int direct=id==flight::Impact?ImpactSample:id==26?BlockSample:
            id==BreakSample?BreakSample:id==flight::Dash?DashSample:
            id==flight::Spark?SparkSample:id==flight::Chain?ChainSample:
            id==DiscoverySample?DiscoverySample:id==85?PetEndSample:-1;
        if(id==DiscoverySample)id=flight::Secret; // zone transitions still request slot 13 directly
        else if(id==BreakSample)id=43;
        else if(id>=ImpactSample)return; // other appended slots are sample-only
        const int actorSample=(id>=FoeWarn||(id>=61&&id<=68))?id:-1;
        if(id>=sillage::bestiary::ExtraWarn)id=sillage::bestiary::budget(id);
        else if(id>=FoeFall)id=2;
        else if(id>=FoeWarn)id=118;
        constexpr float volume[]={.12f,.21f,.23f,.22f,.7f,.57f,.8f,.3f,.42f,.56f,.8f,.19f,.49f,.57f,.21f,.35f,.22f,.35f,.42f,.72f,0,0,0,0,0,.225f,.32f,.29f,.39f,.69f,.62f,.72f,.57f,.57f,.60f,
            .115f,.117f,.092f,.129f,.27f,.21f,.17f,.21f,.47f,.78f,.41f,.11f,.082f,.88f,.83f,
            .33f,.33f,.295f,
            .44f,.43f,.42f,.48f,.41f,.43f,.47f,.45f, .24f,.25f,.19f,.28f,.23f,.24f,.23f,.22f,
            .53f,.21f,.25f,.27f,.24f,.24f,.68f,.51f,.67f,.45f,0,0,0,.12f,.49f,.21f,.33f,.64f,.27f,.18f,
            0.18f,0.18f,0.18f,0.18f,0.18f,0.18f,0.18f,0.18f,0.18f,0.56f,0.56f,0.56f,0.56f,0.56f,0.56f,0.56f,0.56f,0.56f,0.59f,0.59f,0.59f,0.59f,0.59f,0.59f,0.59f,0.59f,0.59f,0.285f,0.72f,0.31f};
        static_assert(UE_ARRAY_COUNT(volume)==LegacyCount);
        const int family=Family(id);
        const bool extra=id>=187;
        if((id>=LegacyCount&&!extra)||id==189)return;
        const float scalar=extra?(id==187?.74f:id==188?.68f:.45f):volume[id];
        const bool common=family>=0&&family!=14&&family!=13;
        // Gate all kill timbres together. A full screen clear cannot drive
        // eight death cues, a critical, a pickup and every hit at once.
        if(family==10)id=2;
        if(family==12)id=7;
        if(family==9)id=1;
        // Shield blocks (26) have their own cooldown, independent of critical hits.
        if(common&&gain<.075f)return;
        const float trim=family==9?.94f:family==10?.86f:family==11?.96f:family==12?.39f:
            family==13?1.28f:family==14?.67f:family==16?.49f:id==47?.15f:
            id==35||id==46||id==82||id==116?.53f:id>=53&&id<=60?.76f:id==11?.85f:1.f;
        gain*=trim;
        if(family>=0&&family<9)gain*=1.47f;
        if(family==9&&direct<0)pitch*=.94f;
        const bool fusion=id>=SteamCue&&id<=SoulCue;
        if(!OwnerGate[id].admits(Cool[id],personal)){
            // A batch of simultaneous hits can arrive farthest first. Keep the
            // nearest sound until mixing starts, then never interrupt its tail.
            if((!OwnerGate[id].personal||personal)&&(common||fusion||id==118||(id>=53&&id<=68)))for(auto& v:Voices)if(v.id==id&&v.cursor==0&&v.gain<scalar*gain){
                if(family==9){v.sample=direct>=0?direct:Take(family);v.pitch=pitch;}
                // Keep a single nearest voice per family, including when a
                // pulse replaces a spark or a creature replaces a summon.
                else if(direct>=0)v.sample=direct;
                else if(actorSample>=0)v.sample=actorSample;
                else if(family==10||family==12)v.sample=Take(family);
                v.gain=scalar*gain;v.pan=FMath::Clamp(pan,-.7f,.7f);break;
            }
            return;
        }
        // Replace an unmixed partner in place. Never cut an audible tail.
        if(personal&&Cool[id]>0)for(auto& v:Voices)if(v.id==id&&v.cursor==0){
            if(direct>=0)v.sample=direct;
            v.gain=scalar*gain;v.pan=FMath::Clamp(pan,-.7f,.7f);v.pitch=pitch;
            Cool[id]=FullDelay[id];
            OwnerGate[id].personal=true;
            return;
        }
        if(common){
            int concurrent=0;
            for(const auto& v:Voices)concurrent+=Family(v.id)>=0&&v.id!=4;
            if(!sillage::mix::room(personal,concurrent,Voices.Num(),Clatter,family<9))return;
            gain/=1+(family<9?.22f:.38f)*Clatter;
        }
        // Reserve headroom for danger signals, even in a group of four.
        const bool bed=(id>=35&&id<=42)||id==46||(id>=61&&id<=74)||id==116||id==118;
        if(Voices.Num()>=(id==44||id==48||id==49?26:Priority(id)?24:bed?(personal?16:13):21))return;
        OwnerGate[id].personal=personal;
        // The fastest runs sound every other landing. All cues still start on
        // actual contacts. Keep room for the warning and frost transients.
        constexpr float delays[]={.178f,.151f,.154f,.158f,2.43f,2.65f,3.61f,3.74f,.104f,.041f,.53f,.224f,.12f,3.05f,.78f,
            .71f,.91f,.84f,
            .38f,.52f,.41f,.61f,.62f,.47f,.47f,.36f, .21f,.22f,.23f,.21f,.23f,.22f,.23f,.21f,
            5.f,3.f,3.f,3.f,3.f,.36f,2.f,2.f,.72f,.72f,0,0,0,.094f,.56f,.12f,.24f,2.7f,.21f,.23f,
            0.088f,0.088f,0.088f,0.088f,0.088f,0.088f,0.088f,0.088f,0.088f,0.117f,0.117f,0.117f,0.117f,0.117f,0.117f,0.117f,0.117f,0.117f,0.185f,0.185f,0.185f,0.185f,0.185f,0.185f,0.185f,0.185f,0.185f,0.118f,0.44f,0.186f};
        static_assert(UE_ARRAY_COUNT(delays)==LegacyCount-35);
        Cool[id]=extra?(id==187?4.f:.78f):id>=35?delays[id-35]:id==11?.46f:id==25?.246f:id==26?.19f:id==27?.15f:id==1||id==2?.065f:.042f;
        int sample=id;
        if(family>=0){
            sample=direct>=0?direct:actorSample>=0?actorSample:Take(family);
            constexpr float gate[]={.158f,.175f,.143f,.18f,.17f,.14f,.173f,.18f,.193f,
                                     .102f,.35f,.165f,.248f,.32f,.29f,.23f,.52f};
            Cool[id]=gate[family];
            if(common)Clatter+=.18f;
        }
        if(id==118&&actorSample>=0){sample=actorSample;Cool[id]=.45f;}
        FullDelay[id]=Cool[id];
        if(id>=98&&id<=115)sample=194+id-98;
        if(id==47)sample=Take(15);
        // The same danger IDs and surface contacts keep their priority and
        // cooldowns even when a legacy electronic chirp is replaced.
        constexpr int accents[]={11,86,87,45,117,35,36,37,38,116,46,82};
        static_assert(213+UE_ARRAY_COUNT(accents)==FoeWarn);
        for(int i=0;i<int(UE_ARRAY_COUNT(accents));++i)if(id==accents[i])sample=213+i;
        if(actorSample>=sillage::bestiary::ExtraWarn)sample=actorSample;
        if(direct>=0)sample=direct;
        if(Priority(id)&&gain>.16f)Alert=FMath::Max(Alert,id==187||id==188?.92f:.23f);
        const float drift=id==44||id==48||id==49?1.f:
            fusion?Tape.FRandRange(.982f,1.018f):Tape.FRandRange(.932f,1.074f);
        // Only the hard, repetitive contacts lose top end. Never smear the warning bus.
        const float rounding=family==9||family==10||family==11?.51f:family>=0&&family<9?.3f:0;
        Voices.Add({id,sample,0,pitch*drift,scalar*gain,FMath::Clamp(pan,-.7f,.7f),0,0,rounding});
        if(sillage::probe::active)sillage::probe::Sound(id);
    }
    void Effect(const flight::Fx& event,const flight::Run& listener,int seat=0){
        const int kind=event.kind;
        if(kind==flight::Supplement)return;
        if(kind==flight::Hurt){
            if(event.recipient<4&&int(event.recipient)!=seat)return;
            // A break can accompany HP loss. Full absorption alone is not a wound.
            if(event.broken)Fire(BreakSample,1,.83f);
            if(event.b.x==0&&event.b.y>0){
                if(!event.broken)Fire(26,1,.53f);
                return;
            }
        }
        // Currency flies from p to its recipient at b. Long-range kills
        // should still give the collector audible confirmation.
        const auto& source=kind==flight::ShardGain?event.b:event.p;
        const float dx=source.x-listener.p.x,dy=source.y-listener.p.y;
        const bool danger=kind==flight::Alarm||kind==flight::Major;
        const float range=danger?30.f:kind==flight::Kill?20.f:17.f;
        const float gain=1.f-FMath::SmoothStep(3.f,range,FMath::Sqrt(dx*dx+dy*dy));
        int id=flight::cue(kind);
        if(kind==flight::Fire)id=89+FMath::Clamp(int(event.value),0,8);
        if(kind==flight::Kill&&event.c.x>=1&&event.c.x<=15)id=FoeFall+int(event.c.x)-1;
        if(kind==flight::Kill&&event.c.x>=26&&event.c.x<=33)id=61+int(event.c.x)-26;
        if(kind==flight::FrostBreak)id=43;
        if(kind==flight::SteamBurst)id=SteamCue;
        if(kind==flight::StarPrison)id=PrisonCue;
        if(kind==flight::SoulFire)id=SoulCue;
        const int hero=FMath::Clamp(int(event.c.x)-1,0,8);
        if(kind==flight::PowerWave&&event.c.y<0)id=107+hero;
        if(kind==flight::PowerCast)id=98+hero;
        if(kind==flight::Heal&&event.c.y==-11)id=188;
        if(kind==flight::Secret)id=event.value==11?212:DiscoverySample;
        if(kind==flight::Heal&&event.value<=0)return;
        if(kind==flight::PetStrike)id=84;
        if(kind==flight::PetEnd||kind==flight::BoneBurst)id=85;
        if(kind==flight::BoneBurst&&event.c.y>0)id=115;
        if(kind==flight::Alarm&&event.value==30)id=86;
        if(kind==flight::Major)id=sillage::bestiary::fall(int(event.c.x)-1,event.attack);
        if(kind==flight::Pulse&&event.c.x>=15)id=87;
        if(kind==flight::ShardGain)id=88;
        const bool remote=event.owner<4?int(event.owner)!=seat:dx*dx+dy*dy>1.35f;
        const bool other=kind==flight::Fire&&(remote||event.value!=listener.pilot);
        const bool partner=(kind==flight::PowerCast||(kind==flight::PowerWave&&event.c.y<0))
                           &&(hero!=listener.pilot||remote);
        if((kind==flight::Impact||kind==flight::Critical||kind==flight::Heal||kind==flight::PetStrike)
           &&event.owner<4&&remote&&int(event.recipient)!=seat){
            if(Alert<=0&&id>=0)Fire(id,1,gain*.34f,dy/15);
            return;
        }
        const bool personal=(kind==flight::Fire&&!other)||
            ((kind==flight::Impact||kind==flight::Critical)&&event.owner<4&&!remote)||
            ((kind==flight::PowerCast||(kind==flight::PowerWave&&event.c.y<0))&&!partner);
        const float pitch=kind==flight::Fire?flight::releasePitch(event.attack):1.f;
        if(id>=0)Fire(id,pitch,gain*(other?.46f:partner?.55f:danger?1.18f:1.f),dy/15,personal);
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
        const bool song6=ArcOn&&flying&&r.act.active&&r.campaign.chapter&&!victory&&
            r.campaign.ruler()==ChapterBank.chief&&int(r.campaign.chapter)==Ear.stage&&
            Ear.party==r.campaign.id&&Ear.seed==r.seed&&!r.campaign.halt()&&!r.campaign.final()&&!r.dead;
        if(!flying||!r.campaign.chapter)ArcOn=false;
        for(auto& t:Cool) t-=dt;
        // During a personal draft the network still advances. Discard new
        // landings before mixing and release any audible tails in 4 ms.
        if(paused)for(int j=Voices.Num()-1;j>=0;--j){
            auto& v=Voices[j];
            if(!Footfall(v.id))continue;
            Cool[v.id]=0;
            if(v.cursor==0)Voices.RemoveAtSwap(j,1,EAllowShrinking::No);
        }
        Alert=FMath::Max(0.f,Alert-dt);
        Clatter=FMath::Max(0.f,Clatter-dt*2.05f);
        bool dark=false;
        if(flying&&r.act.active&&!victory&&!song6)
            for(int j=0;j<r.nEnemies;++j)if(r.enemies[j].type==20&&r.enemies[j].phase&&
                FMath::Square(r.enemies[j].p.x-r.p.x)+FMath::Square(r.enemies[j].p.y-r.p.y)<42*42){
                dark=true;break;
            }
        if(dark&&(!SecondPhase||CrownSeed!=r.seed)){
            DarkCursor=0;
            Fire(187,.97f,.79f);
        }
        SecondPhase=dark;CrownSeed=r.seed;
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
        float fx=.01f*o.effects, music=(flying?.0085f:.0097f)*o.music*Lowpass;
        const int16* layers[FActMusic::Finale]{};
        int bars[FActMusic::Finale]{};
        if(loadedSurges==FActMusic::Finale)for(int k=0;k<FActMusic::Finale;++k){
            layers[k]=reinterpret_cast<const int16*>(surge[k].GetData());
            bars[k]=surge[k].Num()/4;
        }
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
        Arc.begin(need,fx,music,song6,paused);
        float fusionTarget=1;
        for(const auto& v:Voices)if(Priority(v.id)&&v.gain>.03f){fusionTarget=.38f;break;}
        for(int i=0;i<need;++i)
        {
            FusionGain+=FMath::Clamp(fusionTarget-FusionGain,-1.f/256,1.f/3200);
            Room+=FMath::Clamp((Alert>0?.46f:1.f)-Room,-1.f/340,1.f/5600);
            DarkLevel+=FMath::Clamp((dark?1.f:0.f)-DarkLevel,-1.f/9700,1.f/13400);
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
                const float level=music*score.weight[k]*(1-DarkLevel);
                l+=pair[0]*level;rr+=pair[1]*level;
            }
            FenMix(l,rr,fx,music,pcm,lengths,active,activeCount,layers,bars);
            if(DarkLevel>0){
                l+=pcm[189][2*DarkCursor]*music*DarkLevel*.82f;
                rr+=pcm[189][2*DarkCursor+1]*music*DarkLevel*.82f;
                if(++DarkCursor>=lengths[189])DarkCursor=0;
            }
            l*=.64f+.36f*Room;rr*=.64f+.36f*Room;
            Arc.sample(l,rr,fx,Room);
            // Keep the wind continuous across menu score loops and biome changes.
            const int windFrame=int(windCursor);
            const int windNext=windFrame+1<lengths[24]?windFrame+1:0;
            const float blend=float(windCursor-windFrame);
            const auto* wind=pcm[24];
            l+=FMath::Lerp(float(wind[windFrame*2]),float(wind[windNext*2]),blend)*fx*.37f;
            rr+=FMath::Lerp(float(wind[windFrame*2+1]),float(wind[windNext*2+1]),blend)*fx*.37f;
            windCursor+=speed;
            if(windCursor>=lengths[24])windCursor-=lengths[24];
            for(int j=Voices.Num()-1;j>=0;--j)
            {
                auto& v=Voices[j];
                const int frame=int(v.cursor),phase=frame*2;
                const int next=frame+1<lengths[v.sample]?phase+2:phase;
                const auto* data=pcm[v.sample];
                const float frac=v.cursor-frame;
                // Interpolation avoids the sharp edge of nearest-neighbour transposition.
                const bool hush=paused&&Footfall(v.id);
                const float level=fx*v.gain*(hush?1.f-i/128.f:1.f)*(Priority(v.id)?1.f:Room)*
                    (v.id>=SteamCue&&v.id<=SoulCue?FusionGain:1.f);
                const float left=data[phase]+frac*(data[next]-data[phase]);
                const float right=data[phase+1]+frac*(data[next+1]-data[phase+1]);
                v.bodyL=left+(v.bodyL-left)*v.rounding;
                v.bodyR=right+(v.bodyR-right)*v.rounding;
                l+=v.bodyL*level*(1-v.pan);
                rr+=v.bodyR*level*(1+v.pan);
                v.cursor+=v.pitch;
                if((hush&&i>=127)||v.cursor>=lengths[v.sample]) Voices.RemoveAtSwap(j,1,EAllowShrinking::No);
            }
            // Ramp over at most 10 ms at 32 kHz to avoid a click on mute.
            MasterGain+=FMath::Clamp(target-MasterGain,-1.f/320,1.f/320);
            // Stereo-linked soft knee protects overlapping casts without shifting the image.
            const float peak=FMath::Max(FMath::Abs(l),FMath::Abs(rr));
            if(peak>22400){
                const float excess=peak-22400;
                const float limit=(22400+excess/(1+excess/9100))/peak;
                l*=limit;rr*=limit;
            }
            block[i*2]=OutputSample(l,MasterGain);
            block[i*2+1]=OutputSample(rr,MasterGain);
            Beat=(Beat+1)%lengths[20];
        }
        if(capture)recording.Append(reinterpret_cast<const uint8*>(block),need*4);
        else Bus->QueueAudio(reinterpret_cast<const uint8*>(block),need*4);
        Sent+=need;
    }
};
