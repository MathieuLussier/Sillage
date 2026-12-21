#pragma once
#include "FlightUI.h"
#include "Deliveries.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

// Windows x64 fixed layout. Alternate slots so a torn write always leaves the other intact.
struct FVoyage
{
    uint32 Magic=0x454C4953;
    static constexpr uint32 CurrentVersion=29;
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
    uint32 networkPrefs=4; // diagnostics, pings, checkpoint opt-in, hide combat numbers
    // A player can switch modes without abandoning a suspended solo adventure.
    flight::Run other;
    int otherActive=0,otherGranted=0,singleCampaign=1;
    int32 trophies=0,charm=0;
    int32 records[2][4]{}; // best cleared chapter or wave, indexed by mode and difficulty
    // Variable-length list follows the fixed v29 record in the same file.
    // Count and digest are themselves covered by the fixed header CRC.
    uint32 ReceiptCount=0,ReceiptCRC=0;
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
    // v20 ends each run before Signature and each rack before reserve.
    // Copy only verified contiguous spans. Old files remain in Carnet2.
    static constexpr int32 RunDelta=sizeof(flight::Run)-STRUCT_OFFSET(flight::Run,signature);
    static constexpr int32 ChestDelta=STRUCT_OFFSET(flight::Arsenal,wardrobe)-STRUCT_OFFSET(flight::Arsenal,overflow);
    static_assert(ChestDelta==584);
    static constexpr int32 RackDelta=sizeof(flight::Arsenal)-STRUCT_OFFSET(flight::Arsenal,reserve);
    bool Import20(const TArray<uint8>& bytes){
        constexpr int32 end=STRUCT_OFFSET(FVoyage,ReceiptCount)-2*RunDelta-RackDelta;
        if(bytes.Num()!=((end+11)&~7))return false;
        const auto* src=bytes.GetData();
        uint32 checksum=0;FMemory::Memcpy(&checksum,src+end,4);
        if(FCrc::MemCrc32(src,end)!=checksum)return false;
        auto* dest=reinterpret_cast<uint8*>(this);
        constexpr int32 a=STRUCT_OFFSET(FVoyage,Active),b=STRUCT_OFFSET(FVoyage,granted),c=STRUCT_OFFSET(FVoyage,otherActive);
        FMemory::Memcpy(dest,src,a-RunDelta);
        if(Magic!=0x454C4953||Version!=20)return false;
        FMemory::Memcpy(dest+a,src+a-RunDelta,b-a-RackDelta);
        FMemory::Memcpy(dest+b,src+b-RunDelta-RackDelta,c-b-RunDelta);
        FMemory::Memcpy(dest+c,src+c-2*RunDelta-RackDelta,STRUCT_OFFSET(FVoyage,ReceiptCount)-c);
        Run.signature={};other.signature={};Run.survey={};other.survey={};Run.imprint={};other.imprint={};Run.modLock=other.modLock=0;
        Run.campaign={};other.campaign={};ReceiptCount=ReceiptCRC=0;
        Run.loot={};other.loot={};
        if(Version<26){Run.shards={};other.shards={};}
        const auto buildings=collection.rack.buildings;
        const auto endings=collection.endings;
        collection=flight::Collection{};collection.rack.buildings=buildings;collection.endings=endings;
        Version=CurrentVersion;Checksum=Hash();return Sound();
    }
    bool ReadBytes(const TArray<uint8>& bytes)
    {
        if(bytes.Num()==sizeof(FVoyage)){
            FMemory::Memcpy(this,bytes.GetData(),sizeof(FVoyage));
            return Version==CurrentVersion&&Sound();
        }
        // v25 and earlier have no shard tail. Only v24+ contain both maps.
        uint32 version=0;
        if(bytes.Num()<8)return false;
        const auto* src=bytes.GetData();
        FMemory::Memcpy(&version,src+4,4);
        if(version<21||version>28)return false;
        const int32 chest=version<27?sizeof(flight::Wardrobe)+(version<25?ChestDelta:0):0;
        const int32 extra=sizeof(flight::Campaign)+(version<28?sizeof(flight::PersonalLoot):0)+(version<27?sizeof(flight::Imprint)+4:0)+
            (version<26?sizeof(flight::ShardPouch):0)+(version<24?sizeof(flight::Survey):0);
        if(bytes.Num()!=int32(sizeof(FVoyage))-8-2*extra-chest)return false;
        constexpr int32 a=STRUCT_OFFSET(FVoyage,Active),b=STRUCT_OFFSET(FVoyage,granted),c=STRUCT_OFFSET(FVoyage,otherActive);
        const int32 end=STRUCT_OFFSET(FVoyage,ReceiptCount)-2*extra-chest;
        uint32 crc=0;FMemory::Memcpy(&crc,src+end,4);
        if(FCrc::MemCrc32(src,end)!=crc)return false;
        auto* dest=reinterpret_cast<uint8*>(this);
        FMemory::Memcpy(dest,src,a-extra);
        FMemory::Memcpy(dest+a,src+a-extra,b-a-chest);
        if(chest){FMemory::Memzero(dest+b-chest,chest);collection.rack.wardrobe={};}
        FMemory::Memcpy(dest+b,src+b-extra-chest,c-b-extra);
        FMemory::Memcpy(dest+c,src+c-2*extra-chest,STRUCT_OFFSET(FVoyage,ReceiptCount)-c);
        Run.campaign={};other.campaign={};ReceiptCount=ReceiptCRC=0;
        if(version<28){Run.loot={};other.loot={};}
        if(version<27){Run.imprint={};other.imprint={};Run.modLock=other.modLock=0;}
        if(Version<26){Run.shards={};other.shards={};}
        if(version<24){Run.survey={};other.survey={};}
        if(version>=25){Version=CurrentVersion;Checksum=Hash();return Sound();}
        if(collection.rack.pages>3||!collection.rack.sound())return false;
        if(Version==22&&(flight::wideFen(Run.act)||flight::wideFen(other.act)))return false;
        if(Version==21&&(collection.rack.reliquary||Run.rules.reserved[1]||other.rules.reserved[1]))return false;
        if(!collection.rack.arrange())return false;
        Version=CurrentVersion;Checksum=Hash();
        return Sound();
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
        if(networkPrefs>15||soloGranted<0||soloGranted>100000||collection.latest< -1||collection.latest>=8||
            collection.blade< -1||collection.blade>=4||(collection.cloak!= -1&&(collection.cloak<4||collection.cloak>=8)))return false;
        for(int i=0;i<8;++i){
            auto item=collection.items[i];
            if(item&&(flight::design(item)!=i+1||!flight::valid(i<4?flight::Loadout{item,0}:flight::Loadout{0,item})))return false;
        }
        const auto& o=Options;
        for(int i:{o.music,o.effects,o.shake,o.intensity}) if(i<0 || i>100) return false;
        if(o.displayMode>2 || o.french>1 || o.master>100 || o.resolution<0 || o.resolution>sail::NativeSize || o.fps<0 || o.fps>360) return false;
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
    flight::Deliveries Log;
    static constexpr int64 MaxLedgerBytes=128ll*1024*1024;
    static bool DecodeLedger(const TArray<uint8>& bytes,FVoyage& data,flight::Deliveries& result){
        if(bytes.Num()<int32(sizeof(FVoyage))){
            if(!data.ReadBytes(bytes))return false;
            result.receipts.clear();
            return true;
        }
        FMemory::Memcpy(static_cast<void*>(&data),bytes.GetData(),sizeof(data));
        const int32 tail=bytes.Num()-int32(sizeof(data));
        if(!data.Sound()||uint64(tail)!=uint64(data.ReceiptCount)*sizeof(flight::Delivery)||
           data.ReceiptCRC!=FCrc::MemCrc32(bytes.GetData()+sizeof(data),tail))return false;
        result.receipts.resize(data.ReceiptCount);
        if(tail)FMemory::Memcpy(result.receipts.data(),bytes.GetData()+sizeof(data),tail);
        return result.sound(data.collection.rack);
    }
    static void MigrateAdventure(flight::Run& run,const flight::Profile& owner){
        if(!run.act.active||run.campaign.chapter||run.route.ending)return;
        const FGuid id=FGuid::NewGuid();
        flight::importCampaign(run,{id.A,id.B,id.C,id.D},1,flight::training(owner,run.pilot).rank);
    }
    FString Folder;
    flight::TalentBuilds Builds;
    struct Presets {
        uint32 Format=0x314c4154; // TAL1
        flight::TalentBuilds Trees;
        uint32 Checksum=0;
        uint32 Hash()const{return FCrc::MemCrc32(this,sizeof(Presets)-sizeof(Checksum));}
    };
    static_assert(sizeof(Presets)==8+4*flight::NPilots*flight::TalentBuilds::Count);
    struct ReadabilityFile {
        uint32 Format=0x31585553; // SUX1
        sail::Readability Prefs;
        uint32 Checksum=0;
        uint32 Hash()const{return FCrc::MemCrc32(this,sizeof(ReadabilityFile)-sizeof(Checksum));}
    };
    static_assert(sizeof(ReadabilityFile)==36);
    FString AccessPath()const{return Folder/TEXT("Interface.sav");}
    sail::Readability LoadAccess()const{
        const auto fallback=sail::Readability::migrate(Data.networkPrefs);
        if(Folder.IsEmpty()||IFileManager::Get().FileSize(*AccessPath())!=int64(sizeof(ReadabilityFile)))return fallback;
        TArray<uint8> raw;
        ReadabilityFile file;
        if(!FFileHelper::LoadFileToArray(raw,*AccessPath())||raw.Num()!=int32(sizeof(file)))return fallback;
        FMemory::Memcpy(&file,raw.GetData(),sizeof(file));
        if(file.Format!=0x31585553||file.Checksum!=file.Hash()||!file.Prefs.valid())return fallback;
        return file.Prefs;
    }
    bool SaveAccess(const sail::Readability& prefs)const{
        if(Folder.IsEmpty()||!prefs.valid())return false;
        ReadabilityFile file;
        file.Prefs=prefs;
        file.Checksum=file.Hash();
        const FString dest=AccessPath(),tmp=dest+TEXT(".tmp");
        auto bytes=MakeArrayView(reinterpret_cast<const uint8*>(&file),int32(sizeof(file)));
        return FFileHelper::SaveArrayToFile(bytes,*tmp)&&IFileManager::Get().Move(*dest,*tmp,true,false,false,true);
    }
    FString BuildPath()const{return Folder/TEXT("Talents.sav");}
    void ReadBuilds(){
        Builds={};
        if(IFileManager::Get().FileSize(*BuildPath())!=int64(sizeof(Presets)))return;
        TArray<uint8> raw;
        if(!FFileHelper::LoadFileToArray(raw,*BuildPath())||raw.Num()!=int32(sizeof(Presets)))return;
        Presets file;
        FMemory::Memcpy(&file,raw.GetData(),sizeof(file));
        if(file.Format==0x314c4154&&file.Checksum==file.Hash()&&file.Trees.sound())Builds=file.Trees;
    }
    bool StoreBuild(const flight::Profile& profile,int hero,int slot){
        Presets file;
        file.Trees=Builds;
        if(!file.Trees.store(profile,hero,slot)||!file.Trees.sound())return false;
        file.Checksum=file.Hash();
        const FString dest=BuildPath(),tmp=dest+TEXT(".tmp");
        auto bytes=MakeArrayView(reinterpret_cast<const uint8*>(&file),int32(sizeof(file)));
        if(!FFileHelper::SaveArrayToFile(bytes,*tmp)||!IFileManager::Get().Move(*dest,*tmp,true,false,false,true))return false;
        Builds=file.Trees;
        return true;
    }
    int32 BadCopies=0;
    FString Path(int n) const { return Folder/(n ? TEXT("A.sav"):TEXT("B.sav")); }
    bool Open(bool QA,bool isolatedStudy=false)
    {
        Folder=FPaths::ProjectSavedDir()/(QA?TEXT("BancEssai"):TEXT("Carnet6"));
        if(!QA&&isolatedStudy)Folder=FPaths::ProjectSavedDir()/TEXT("Prototypes24")/TEXT("Carnet6");
        if(QA&&FParse::Param(FCommandLine::Get(),TEXT("AmberStudy")))Folder/=TEXT("AmberStudy");
        if(QA&&FParse::Param(FCommandLine::Get(),TEXT("CampaignTour")))Folder/=TEXT("CampaignTour");
        if(QA&&FParse::Param(FCommandLine::Get(),TEXT("ActTour")))Folder/=TEXT("ActTour");
        if(QA&&FParse::Param(FCommandLine::Get(),TEXT("ActReel")))Folder/=TEXT("ActReel");
        if(QA&&FParse::Param(FCommandLine::Get(),TEXT("InputProof")))Folder/=TEXT("InputProof");
        int32 slot=0;
        if(QA&&FParse::Value(FCommandLine::Get(),TEXT("CoopTest="),slot))Folder/=FString::Printf(TEXT("Peer%d"),slot);
        IFileManager::Get().MakeDirectory(*Folder,true);
        ReadBuilds();
        for(int i=0;i<2;++i)
        {
            FString file=Path(i);
            if(!IFileManager::Get().FileExists(*file)) continue;
            TArray<uint8> buf;
            const int64 size=IFileManager::Get().FileSize(*file);
            if(size>0&&size<=MaxLedgerBytes && FFileHelper::LoadFileToArray(buf,*file))
            {
                auto temp=MakeUnique<FVoyage>();
                flight::Deliveries receipts;
                if(DecodeLedger(buf,*temp,receipts))
                {
                    if(temp->Serial>Data.Serial){Data=*temp;Log=MoveTemp(receipts);}
                    continue;
                }
            }
            ++BadCopies;
        }
        if(!QA&&!isolatedStudy&&!Data.Serial&&!BadCopies){
            FString prior=FPaths::ProjectSavedDir()/TEXT("Carnet2");
            bool recent=false;
            for(const TCHAR* root:{TEXT("Carnet5"),TEXT("Carnet4"),TEXT("Carnet3")}){
                const FString folder=FPaths::ProjectSavedDir()/root;
                if(!IFileManager::Get().FileExists(*(folder/TEXT("A.sav")))&&
                   !IFileManager::Get().FileExists(*(folder/TEXT("B.sav"))))continue;
                prior=folder;recent=true;break;
            }
            for(const TCHAR* name:{TEXT("A.sav"),TEXT("B.sav")}){
                TArray<uint8> raw;
                if(!IFileManager::Get().FileExists(*(prior/name)))continue;
                auto old=MakeUnique<FVoyage>();
                if(IFileManager::Get().FileSize(*(prior/name))>sizeof(FVoyage)||
                   !FFileHelper::LoadFileToArray(raw,*(prior/name))||!(recent?old->ReadBytes(raw):old->Import20(raw))){++BadCopies;continue;}
                if(old->Serial>Data.Serial)Data=*old;
            }
            for(const TCHAR* name:{TEXT("Graphics.txt"),TEXT("Name.txt"),TEXT("Company.sav")})
                if(!IFileManager::Get().FileExists(*(Folder/name))&&IFileManager::Get().FileExists(*(prior/name)))
                    IFileManager::Get().Copy(*(Folder/name),*(prior/name),false);
        }
        // Only import settings from a sound 1.11 record, never load a 1.x run.
        if(!QA&&!isolatedStudy&&!Data.Serial){
            const FString prior=FPaths::ProjectSavedDir()/TEXT("Carnet");
            uint64 newest=0;
            for(const TCHAR* name:{TEXT("A.sav"),TEXT("B.sav")}){
                TArray<uint8> raw;
                if(IFileManager::Get().FileSize(*(prior/name))!=114664||
                    !FFileHelper::LoadFileToArray(raw,*(prior/name))||raw.Num()!=114664)continue;
                uint32 crc=0;FMemory::Memcpy(&crc,raw.GetData()+114660,4);
                if(FCrc::MemCrc32(raw.GetData(),114660)!=crc)continue;
                auto prefs=MakeUnique<FVoyage>();
                FMemory::Memcpy(static_cast<void*>(prefs.Get()),raw.GetData(),STRUCT_OFFSET(FVoyage,Run));
                if(prefs->Magic!=Data.Magic||prefs->Version!=12||prefs->Serial<=newest)continue;
                prefs->Version=FVoyage::CurrentVersion;prefs->Checksum=prefs->Hash();
                if(prefs->Sound()){newest=prefs->Serial;Data.Options=prefs->Options;}
            }
            if(newest)for(const TCHAR* name:{TEXT("Graphics.txt"),TEXT("Name.txt")})
                if(!IFileManager::Get().FileExists(*(Folder/name)))
                    IFileManager::Get().Copy(*(Folder/name),*(prior/name),false);
        }
        if(!Data.Serial)Data.Profile.pilots=(1u<<flight::NPilots)-1;
        // Upgrade a legacy adventure only on explicit Resume, leaving the other slot untouched.
        return Data.Serial!=0;
    }
    bool Save()
    {
        const uint64 tail=Log.receipts.size()*sizeof(flight::Delivery);
        if(tail+sizeof(Data)>uint64(MaxLedgerBytes)||!Log.sound(Data.collection.rack))return false;
        Data.ReceiptCount=uint32(Log.receipts.size());
        Data.ReceiptCRC=tail?FCrc::MemCrc32(Log.receipts.data(),int32(tail)):0;
        Data.Serial++;
        Data.Checksum=Data.Hash();
        FString dest=Path(Data.Serial%2), tmp=dest+TEXT(".tmp");
        TArray<uint8> bytes;
        bytes.Reserve(int32(sizeof(Data)+tail));
        bytes.Append(reinterpret_cast<const uint8*>(&Data),int32(sizeof(Data)));
        if(tail)bytes.Append(reinterpret_cast<const uint8*>(Log.receipts.data()),int32(tail));
        if(Data.Sound() && FFileHelper::SaveArrayToFile(bytes,*tmp) &&
            IFileManager::Get().Move(*dest,*tmp,true,false,false,true)) return true;
        Data.Serial--;
        UE_LOG(LogTemp,Error,TEXT("Carnet: failed to write %s"),*dest);
        return false;
    }
};
