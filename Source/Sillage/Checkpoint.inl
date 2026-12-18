// Private host checkpoint. No transport handles, addresses or invitations are stored.
struct CompanySave {
    static constexpr uint32 Format=2005;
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
        if(IFileManager::Get().FileSize(*path)!=sizeof(CompanySave)||
           !FFileHelper::LoadFileToArray(bytes,*path)||bytes.Num()!=sizeof(CompanySave))return false;
        FMemory::Memcpy(this,bytes.GetData(),sizeof(CompanySave));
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
