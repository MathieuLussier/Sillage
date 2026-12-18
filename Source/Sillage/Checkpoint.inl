// Private host checkpoint. No transport handles, addresses or invitations are stored.
struct CompanySave {
    static constexpr uint32 Format=2009;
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
        constexpr int32 prefix=STRUCT_OFFSET(flight::Run,signature);
        constexpr int32 delta=sizeof(flight::Run)-prefix;
        constexpr int32 end=STRUCT_OFFSET(CompanySave,crc)-5*delta;
        if((size!=sizeof(CompanySave)&&size!=end+4)||!FFileHelper::LoadFileToArray(bytes,*path)||bytes.Num()!=size)return false;
        if(size==end+4){
            const auto* src=bytes.GetData();
            uint32 old=0;FMemory::Memcpy(&old,src+end,4);
            if(FCrc::MemCrc32(src,end)!=old)return false;
            auto* dest=reinterpret_cast<uint8*>(this);
            constexpr int32 start=STRUCT_OFFSET(CompanySave,team)+STRUCT_OFFSET(flight::Team,world);
            FMemory::Memcpy(dest,src,start);
            if(version!=2005)return false;
            for(int i=0;i<5;++i){
                auto& run=i?team.heroes[i-1]:team.world;
                FMemory::Memcpy(static_cast<void*>(&run),src+start+prefix*i,prefix);
                run.signature={};
            }
            FMemory::Memcpy(dest+start+5*sizeof(flight::Run),src+start+5*prefix,end-start-5*prefix);
            version=Format;crc=hash();
        }else FMemory::Memcpy(this,bytes.GetData(),sizeof(CompanySave));
        if((version==2007||version==2008)&&crc==hash()){version=Format;crc=hash();}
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
