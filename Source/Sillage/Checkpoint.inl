// Private host checkpoint. No transport handles, addresses or invitations are stored.
struct CompanySave {
    static constexpr uint32 Format=2012;
    uint32 magic=0x53475631,version=Format;
    FGuid session,ids[4];
    uint32 users[4]{};
    int roster=0,finished=0;
    flight::Team team;
    uint32 crc=0;
    uint32 hash()const{return FCrc::MemCrc32(this,STRUCT_OFFSET(CompanySave,crc));}
    static uint32 identity(EOS_ProductUserId user){
        if(!user)return 0;
        return FCrc::StrCrc32(*FDirectory::ownerText(user));
    }
    bool read(const FString& path){
        TArray<uint8> bytes;
        const auto size=IFileManager::Get().FileSize(*path);
        constexpr int32 old5=STRUCT_OFFSET(flight::Run,signature);
        constexpr int32 old9=STRUCT_OFFSET(flight::Run,survey);
        constexpr int32 end=STRUCT_OFFSET(CompanySave,crc);
        constexpr int32 start=STRUCT_OFFSET(CompanySave,team)+STRUCT_OFFSET(flight::Team,world);
        constexpr int32 old10=STRUCT_OFFSET(flight::Run,shards);
        constexpr int32 old11=STRUCT_OFFSET(flight::Run,imprint);
        const int32 prefix=size==end+4-5*(int32(sizeof(flight::Run))-old11)?old11:size==end+4-5*(int32(sizeof(flight::Run))-old10)?old10:
            size==end+4-5*(int32(sizeof(flight::Run))-old5)?old5:old9;
        const int32 prior=end-5*(int32(sizeof(flight::Run))-prefix);
        if((size!=sizeof(CompanySave)&&size!=prior+4)||!FFileHelper::LoadFileToArray(bytes,*path)||bytes.Num()!=size)return false;
        if(size==prior+4){
            const auto* src=bytes.GetData();
            uint32 old=0;FMemory::Memcpy(&old,src+prior,4);
            if(FCrc::MemCrc32(src,prior)!=old)return false;
            auto* dest=reinterpret_cast<uint8*>(this);
            FMemory::Memcpy(dest,src,start);
            if(prefix==old11?version!=2011:prefix==old10?version!=2010:prefix==old5?version!=2005:(version<2007||version>2009))return false;
            for(int i=0;i<5;++i){
                auto& run=i?team.heroes[i-1]:team.world;
                run.signature={};run.survey={};run.shards={};run.imprint={};run.modLock=0;
                FMemory::Memcpy(static_cast<void*>(&run),src+start+prefix*i,prefix);
            }
            FMemory::Memcpy(dest+start+5*sizeof(flight::Run),src+start+5*prefix,prior-start-5*prefix);
            version=Format;crc=hash();
        }else FMemory::Memcpy(this,bytes.GetData(),sizeof(CompanySave));
        if(magic!=0x53475631||version!=Format||finished||crc!=hash()||!session.IsValid()||
           !(roster&1)||roster<3||roster>15||team.current!=0||team.world.nEnemies<0||team.world.nEnemies>flight::MaxEnemies||team.world.route.ending)return false;
        for(int i=0;i<4;++i){
            flight::Run view;
            team.view(i,view);
            if((team.turn&&(view.reward||view.route.choosing)&&(team.votes[i]< -1||team.votes[i]>=team.options(i)))||!flight::valid(view)||((roster&(1<<i))&&!ids[i].IsValid()))return false;
        }
        return true;
    }
    bool write(const FString& path){
        crc=hash();
        FString tmp=path+TEXT(".tmp");
        return FFileHelper::SaveArrayToFile(MakeArrayView(reinterpret_cast<const uint8*>(this),int32(sizeof(CompanySave))),*tmp)&&
            IFileManager::Get().Move(*path,*tmp,true,false,false,true);
    }
};
static_assert(std::is_trivially_copyable_v<CompanySave>);
