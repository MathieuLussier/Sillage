#pragma once
#include "FlightUI.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

// Windows x64 fixed layout. Alternate slots so a torn write always leaves the other intact.
struct FVoyage
{
    uint32 Magic=0x454C4953;
    static constexpr uint32 CurrentVersion=12;
    uint32 Version=CurrentVersion;
    uint64 Serial=0;
    flight::Profile Profile;
    sail::Settings Options;
    flight::Run Run;
    int32 Active=0, Pilot=0;
    struct Credit { FGuid match; int coins=0,kills=0; };
    Credit sessions[12]{};
    flight::Collection collection;
    int granted[12]{},soloGranted=0;
    uint32 networkPrefs=0; // diagnostics, pings, checkpoint opt-in
    // A player can switch modes without abandoning a suspended solo adventure.
    flight::Run other;
    int otherActive=0,otherGranted=0,singleCampaign=0;
    int32 trophies=0,charm=0;
    int32 records[2][4]{}; // best cleared chapter or wave, indexed by mode and difficulty
    uint32 Checksum=0;
    void Record(const flight::Run& run){
        const int level=run.rules.challenge;
        if(level<0||level>3)return;
        int& best=records[run.route.active?1:0][level];
        best=FMath::Max(best,run.route.active?run.route.completed:run.wave-int(run.rest<=0));
    }
    bool Upgrade(){
        flight::migrateRanks(Run);flight::migrateRanks(other);
        Version=CurrentVersion;Checksum=Hash();return Sound();
    }

    uint32 Hash() const { return FCrc::MemCrc32(this,STRUCT_OFFSET(FVoyage,Checksum)); }
    // V1 stored two tail padding bytes after the last key. Check the original CRC
    // before interpreting one as master volume. Never write during a read.
    static constexpr int LegacySize=56624;
    bool ReadBytes(const TArray<uint8>& bytes)
    {
        if(bytes.Num()==sizeof(FVoyage))
        {
            FMemory::Memcpy(this,bytes.GetData(),sizeof(FVoyage));

            return Version==CurrentVersion && Sound();
        }
        if(bytes.Num()==114504){
            constexpr int delta=sizeof(flight::Lineage),end=114500;
            constexpr int head=STRUCT_OFFSET(FVoyage,Run),middle=STRUCT_OFFSET(FVoyage,Active);
            constexpr int next=STRUCT_OFFSET(FVoyage,other),tail=STRUCT_OFFSET(FVoyage,otherActive);
            static_assert(STRUCT_OFFSET(flight::Run,line)==56716&&STRUCT_OFFSET(FVoyage,Checksum)==end+2*delta);
            const auto* b=bytes.GetData();
            uint32 prev;FMemory::Memcpy(&prev,b+end,4);
            if(FCrc::MemCrc32(b,end)!=prev)return false;
            FMemory::Memcpy(this,b,head);
            if(Version!=11)return false;
            Run.line={};other.line={};
            FMemory::Memcpy(&Run,b+head,56716);
            FMemory::Memcpy(&Active,b+middle-delta,next-middle);
            FMemory::Memcpy(&other,b+next-delta,56716);
            FMemory::Memcpy(&otherActive,b+tail-2*delta,end+2*delta-tail);
            Version=CurrentVersion;Checksum=Hash();return Sound();
        }
        if(bytes.Num()==114424){
            constexpr int end=114420,delta=sizeof(flight::Run)-56692;
            constexpr int head=STRUCT_OFFSET(FVoyage,Run),middle=STRUCT_OFFSET(FVoyage,Active);
            constexpr int next=STRUCT_OFFSET(FVoyage,other),tail=STRUCT_OFFSET(FVoyage,otherActive);
            static_assert(STRUCT_OFFSET(flight::Run,rules)==56692&&STRUCT_OFFSET(FVoyage,records)==end+2*delta);
            const auto* b=bytes.GetData();
            uint32 prev;FMemory::Memcpy(&prev,b+end,4);
            if(FCrc::MemCrc32(b,end)!=prev)return false;
            FMemory::Memcpy(this,b,head);
            if(Version!=9&&Version!=10)return false;
            FMemory::Memcpy(&Run,b+head,56692);
            FMemory::Memcpy(&Active,b+middle-delta,next-middle);
            FMemory::Memcpy(&other,b+next-delta,56692);
            FMemory::Memcpy(&otherActive,b+tail-2*delta,20);
            return Upgrade();
        }
        if(bytes.Num()==114232){
            constexpr int end=114228,delta=sizeof(flight::Run)-56600;
            static_assert(STRUCT_OFFSET(FVoyage,records)==end+2*delta+8);
            const auto* b=bytes.GetData();
            uint32 prev;FMemory::Memcpy(&prev,b+end,4);
            if(FCrc::MemCrc32(b,end)!=prev)return false;
            FMemory::Memcpy(this,b,STRUCT_OFFSET(FVoyage,Run));
            if(Version!=8)return false;
            flight::restoreRun8(Run,b+STRUCT_OFFSET(FVoyage,Run));
            constexpr int a=STRUCT_OFFSET(FVoyage,Active),o=STRUCT_OFFSET(FVoyage,other);
            FMemory::Memcpy(&Active,b+a-delta,o-a);
            flight::restoreRun8(other,b+o-delta);
            FMemory::Memcpy(&otherActive,b+end-12,12);
            return Upgrade();
        }
        if(bytes.Num()==114064){
            const auto* b=bytes.GetData();
            constexpr int delta=sizeof(flight::Run)-56536;
            constexpr int rack=sizeof(flight::Arsenal);
            constexpr int end=STRUCT_OFFSET(FVoyage,records)-delta*2-rack-8;
            static_assert(end==114056&&rack==44);
            uint32 prev;FMemory::Memcpy(&prev,b+end,4);
            if(FCrc::MemCrc32(b,end)!=prev)return false;
            FMemory::Memcpy(this,b,STRUCT_OFFSET(FVoyage,Run));
            if(Version!=7)return false;
            flight::restoreRun7(Run,b+STRUCT_OFFSET(FVoyage,Run));
            constexpr int a=STRUCT_OFFSET(FVoyage,Active),g=STRUCT_OFFSET(FVoyage,granted),o=STRUCT_OFFSET(FVoyage,other);
            FMemory::Memcpy(&Active,b+a-delta,g-a-rack);
            collection.rack={};
            FMemory::Memcpy(granted,b+g-delta-rack,o-g);
            flight::restoreRun7(other,b+o-delta-rack);
            FMemory::Memcpy(&otherActive,b+end-12,12);
            return Upgrade();
        }
        if(bytes.Num()==56912||bytes.Num()==57200){
            const uint8* b=bytes.GetData();
            const int oldEnd=bytes.Num()==56912?56904:57192;
            uint32 prev;FMemory::Memcpy(&prev,b+oldEnd,4);
            if(FCrc::MemCrc32(b,oldEnd)!=prev)return false;
            FMemory::Memcpy(this,b,16);
            if(Version!=(oldEnd==56904?5u:6u))return false;
            // The old profile had exactly five mastery and five talent slots.
            FMemory::Memcpy(&Profile,b+16,144);
            FMemory::Memcpy(Profile.mastery,b+160,20);
            FMemory::Memcpy(Profile.talents,b+180,20);
            FMemory::Memcpy(Profile.slain,b+200,100);
            Profile.pilots|=480;
            FMemory::Memcpy(&Options,b+304,sizeof(Options));
            FMemory::Memcpy(&Run,b+556,56340);
            FMemory::Memcpy(&Active,b+56896,8);
            if(Version==6)FMemory::Memcpy(sessions,b+56904,sizeof(sessions));
            return Upgrade();
        }
        if(bytes.Num()!=LegacySize) return false;
        const uint8* src=bytes.GetData();
        uint32 crc;
        FMemory::Memcpy(&crc,src+56616,4);
        if(FCrc::MemCrc32(src,56616)!=crc) return false;
        // Layout shared by v1-v4. Verify the wire CRC before adding empty counters.
        FMemory::Memcpy(this,src,16);
        if(Magic!=0x454C4953 || Version<1 || Version>4) return false;
        Profile={};
        FMemory::Memcpy(&Profile,src+16,144);
        Profile.pilots|=480;
        FMemory::Memcpy(&Options,src+160,sizeof(Options));
        Run=flight::Run{};
        FMemory::Memcpy(&Run,src+412,56196);
        FMemory::Memcpy(&Active,src+56608,4);
        FMemory::Memcpy(&Pilot,src+56612,4);
        Checksum=Hash();
        return Decode();
    }
    bool Decode()
    {
        if(Version>=1 && Version<=3)
        {
            if(Magic!=0x454C4953 || Hash()!=Checksum) return false;
            if(Version==1){
                if(Options.resolution>2) return false;
                Options.master=100;
            }
            if(Version<3){
                Run.power={};
                Run.nFx=0;
                for(auto& foe:Run.enemies) foe.powerHit=0;
            }
            Options.french=0;
            Run.waiting=0;
            // Legacy runs stored elapsed time only. Retain all living enemies and
            // estimate just the reinforcement slots left in the original 35 s.
            if(Active && Run.waveTime>0 && Run.waveTime<35 && Run.rest==0 && Run.wave>0 && Run.nEnemies>=0 && Run.nEnemies<=flight::MaxEnemies){
                int n=flight::waveSize(Run);
                int pending=FMath::CeilToInt(n*(1.f-Run.waveTime/35.f));
                Run.waiting=uint16_t(FMath::Clamp(pending,0,FMath::Max(0,n-Run.nEnemies)));
            }
            return Upgrade();
        }
        if(Version==4 && Hash()==Checksum)return Upgrade();
        return Sound();
    }
    bool Sound() const
    {
        if(Magic!=0x454C4953 || Version!=CurrentVersion || Hash()!=Checksum || !Serial || Serial==MAX_uint64 ||
            Active<0 || Active>1 || Pilot<0 || Pilot>=flight::NPilots || !flight::valid(Profile) || !(Profile.pilots & (1<<Pilot))) return false;
        for(const auto& mode:records)for(int n:mode)if(n<0||n>1000000000)return false;
        if(Active && (!flight::valid(Run) || Run.dead)) return false;
        if(otherActive&&(!flight::valid(other)||other.dead))return false;
        if(trophies<0||trophies>255||charm<0||charm>flight::TrophyCount||(charm&&!(trophies&(1<<(charm-1))))||!collection.rack.sound())return false;
        if(networkPrefs>7||soloGranted<0||soloGranted>100000||collection.latest< -1||collection.latest>=8||
            collection.blade< -1||collection.blade>=4||(collection.cloak!= -1&&(collection.cloak<4||collection.cloak>=8)))return false;
        for(int i=0;i<8;++i){
            auto item=collection.items[i];
            if(item&&(flight::design(item)!=i+1||!flight::valid(i<4?flight::Loadout{item,0}:flight::Loadout{0,item})))return false;
        }
        const auto& o=Options;
        for(int i:{o.music,o.effects,o.shake,o.intensity}) if(i<0 || i>100) return false;
        if(o.french>1 || o.master>100 || o.resolution<0 || o.resolution>sail::NativeSize || o.fps<0 || o.fps>360) return false;
        for(int i=0;i<sail::BindCount;++i)
            if(!memchr(o.keys[i],0,32) || !o.key(i).IsValid()) return false;
        return true;
    }
};
static_assert(STRUCT_OFFSET(flight::Run,skill)==56340);
static_assert(std::is_trivially_copyable_v<FVoyage> && STRUCT_OFFSET(FVoyage,Profile)==16);
static_assert(STRUCT_OFFSET(flight::Profile,mastery)==144 && STRUCT_OFFSET(flight::Run,talents)==56196);
struct FLedger
{
    FVoyage Data;
    FString Folder;
    int32 BadCopies=0;
    FString Path(int n) const { return Folder/(n ? TEXT("A.sav"):TEXT("B.sav")); }
    bool Open(bool QA)
    {
        Folder=FPaths::ProjectSavedDir()/(QA?TEXT("BancEssai"):TEXT("Carnet"));
        int32 slot=0;
        if(QA&&FParse::Value(FCommandLine::Get(),TEXT("CoopTest="),slot))Folder/=FString::Printf(TEXT("Peer%d"),slot);
        IFileManager::Get().MakeDirectory(*Folder,true);
        for(int i=0;i<2;++i)
        {
            FString file=Path(i);
            if(!IFileManager::Get().FileExists(*file)) continue;
            TArray<uint8> buf;
            const int64 size=IFileManager::Get().FileSize(*file);
            if((size==sizeof(FVoyage) || size==114504 || size==114424 || size==114232 || size==114064 || size==56912 || size==57200 || size==FVoyage::LegacySize) && FFileHelper::LoadFileToArray(buf,*file))
            {
                auto temp=MakeUnique<FVoyage>();
                if(temp->ReadBytes(buf))
                {
                    if(temp->Serial>Data.Serial) Data=*temp;
                    continue;
                }
            }
            ++BadCopies;
        }
        return Data.Serial!=0;
    }
    bool Save()
    {
        Data.Serial++;
        Data.Checksum=Data.Hash();
        FString dest=Path(Data.Serial%2), tmp=dest+TEXT(".tmp");
        auto bytes=MakeArrayView(reinterpret_cast<const uint8*>(&Data),int32(sizeof(Data)));
        if(Data.Sound() && FFileHelper::SaveArrayToFile(bytes,*tmp) &&
            IFileManager::Get().Move(*dest,*tmp,true,false,false,true)) return true;
        Data.Serial--;
        UE_LOG(LogTemp,Error,TEXT("Carnet: failed to write %s"),*dest);
        return false;
    }
};
