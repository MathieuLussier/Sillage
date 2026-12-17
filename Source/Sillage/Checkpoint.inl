// Private host checkpoint. No transport handles, addresses or invitations are stored.
struct CompanySave {
    static constexpr uint32 Format=1110;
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
        constexpr int legacy=283504,last=283824,modern=last+5*92,ranked=modern+5*24;
        const int64 size=IFileManager::Get().FileSize(*path);
        if((size!=sizeof(CompanySave)&&size!=legacy&&size!=last&&size!=modern&&size!=ranked)||!FFileHelper::LoadFileToArray(bytes,*path)||bytes.Num()!=size)return false;
        if(size==legacy||size==last||size==modern||size==ranked){
            const int old=int(size),stride=old==legacy?56536:old==last?56600:old==ranked?56716:56692,delta=5*(sizeof(flight::Run)-stride);
            constexpr int start=STRUCT_OFFSET(CompanySave,team)+STRUCT_OFFSET(flight::Team,world);
            constexpr int end=STRUCT_OFFSET(CompanySave,team)+STRUCT_OFFSET(flight::Team,controls);
            static_assert(end-start==5*sizeof(flight::Run)&&sizeof(CompanySave)==last+5*(sizeof(flight::Run)-56600));
            const auto* b=bytes.GetData();
            uint32 prev;FMemory::Memcpy(&prev,b+old-4,4);
            if(FCrc::MemCrc32(b,old-4)!=prev)return false;
            FMemory::Memcpy(this,b,start);
            if(old==ranked?version!=192:old==modern?(version!=180&&version!=190):version!=(old==legacy?160u:170u))return false;
            auto unpack=[&](flight::Run& run,const uint8* data){
                run.line={};
                if(old==ranked){FMemory::Memcpy(&run,data,56716);return;}
                if(old==modern)FMemory::Memcpy(&run,data,56692);
                else if(old==legacy)flight::restoreRun7(run,data);
                else flight::restoreRun8(run,data);
                flight::migrateRanks(run);
            };
            unpack(team.world,b+start);
            for(int i=0;i<4;++i)unpack(team.heroes[i],b+start+(i+1)*stride);
            FMemory::Memcpy(team.controls,b+end-delta,old-4-(end-delta));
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
