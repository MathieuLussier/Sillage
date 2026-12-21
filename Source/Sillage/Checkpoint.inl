// Private host checkpoint. No transport handles, addresses or invitations are stored.
struct CompanySave {
    static constexpr uint32 Format=2014;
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
        constexpr int32 old12=STRUCT_OFFSET(flight::Run,loot);
        constexpr int32 old13=STRUCT_OFFSET(flight::Run,campaign);
        const int32 prefix=size==end+4-5*(int32(sizeof(flight::Run))-old13)?old13:
            size==end+4-5*(int32(sizeof(flight::Run))-old12)?old12:
            size==end+4-5*(int32(sizeof(flight::Run))-old11)?old11:size==end+4-5*(int32(sizeof(flight::Run))-old10)?old10:
            size==end+4-5*(int32(sizeof(flight::Run))-old5)?old5:old9;
        const int32 prior=end-5*(int32(sizeof(flight::Run))-prefix);
        if((size!=sizeof(CompanySave)&&size!=prior+4)||!FFileHelper::LoadFileToArray(bytes,*path)||bytes.Num()!=size)return false;
        if(size==prior+4){
            const auto* src=bytes.GetData();
            uint32 old=0;FMemory::Memcpy(&old,src+prior,4);
            if(FCrc::MemCrc32(src,prior)!=old)return false;
            auto* dest=reinterpret_cast<uint8*>(this);
            FMemory::Memcpy(dest,src,start);
            if(prefix==old13?version!=2013:prefix==old12?version!=2012:prefix==old11?version!=2011:prefix==old10?version!=2010:prefix==old5?version!=2005:(version<2007||version>2009))return false;
            for(int i=0;i<5;++i){
                auto& run=i?team.heroes[i-1]:team.world;
                run.signature={};run.survey={};run.shards={};run.imprint={};run.modLock=0;run.loot={};run.campaign={};
                FMemory::Memcpy(static_cast<void*>(&run),src+start+prefix*i,prefix);
            }
            FMemory::Memcpy(dest+start+5*sizeof(flight::Run),src+start+5*prefix,prior-start-5*prefix);
            if(team.world.act.active&&roster>=3&&roster<=15){
                const flight::CampaignId key{session.A,session.B,session.C,session.D};
                for(int i=0;i<5;++i){
                    auto& r=i?team.heroes[i-1]:team.world;
                    if(r.pilot<0||r.pilot>=flight::NPilots)return false;
                    flight::importCampaign(r,key,roster,flight::training(r).rank);
                }
            }
            version=Format;crc=hash();
        }else FMemory::Memcpy(this,bytes.GetData(),sizeof(CompanySave));
        if(magic!=0x53475631||version!=Format||crc!=hash()||!session.IsValid()||
           !(roster&1)||roster<3||roster>15||team.current!=0||team.world.nEnemies<0||team.world.nEnemies>flight::MaxEnemies)return false;
        if(finished){
            // Only a finished campaign with unclaimed receipts may reopen.
            // It can publish the last result, never advance the simulation.
            if(!team.world.campaign.cleared||finished<=16||finished>31||((finished&15)&~roster))return false;
        }else if(team.world.route.ending)return false;
        const auto& campaign=team.world.campaign;
        if(campaign.chapter&&(campaign.id!=flight::CampaignId{session.A,session.B,session.C,session.D}||campaign.roster!=roster))return false;
        for(int i=0;i<4;++i){
            flight::Run view;
            team.view(i,view);
            if(view.campaign.id!=campaign.id||view.campaign.chapter!=campaign.chapter||
               view.campaign.cleared!=campaign.cleared||view.campaign.roster!=campaign.roster||
               ((campaign.ready&(1<<i))&&!flight::admissible(view,view.campaign.pending)))return false;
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

// Round-trip a private host file, then reproduce the exact pre-drop layout.
bool FCompanyNet::TrialLoot(const FString& folder){
    if(!FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))||!folder.EndsWith(TEXT("ActTour")))return false;
    const FString path=folder/TEXT("LootTrial.sav");
    const auto data=MakeUnique<CompanySave>(),copy=MakeUnique<CompanySave>();
    data->roster=3;data->session=FGuid::NewGuid();
    for(auto& id:data->ids)id=FGuid::NewGuid();
    const int heroes[]={5,5,8,2};
    auto& team=data->team;
    team.begin(54321,heroes);team.enterAct();team.tick(3);
    team.world.act.done=team.world.act.started=6;
    team.heroes[0].act.taken=team.heroes[1].act.taken=6;
    auto& guest=team.heroes[1];
    if(!team.moveLoot(1,guest.loot.order(1,false))||!data->write(path)||!copy->read(path))return false;
    const auto& loaded=copy->team.heroes[1];
    if(copy->team.heroes[0].loot.dropped||loaded.loot.dropped!=2||loaded.loot.held(loaded.act)!=4||
       loaded.loot.ground[0].x!=guest.loot.ground[0].x||loaded.loot.ground[0].y!=guest.loot.ground[0].y||
       !copy->team.moveLoot(1,loaded.loot.order(1,true)))return false;
    data->version=2012;
    constexpr int32 start=STRUCT_OFFSET(CompanySave,team)+STRUCT_OFFSET(flight::Team,world);
    constexpr int32 end=STRUCT_OFFSET(CompanySave,crc);
    const auto* src=reinterpret_cast<const uint8*>(data.Get());
    TArray<uint8> bytes;
    bytes.Append(src,start);
    for(int i=0;i<5;++i)bytes.Append(src+start+i*sizeof(flight::Run),STRUCT_OFFSET(flight::Run,loot));
    constexpr int32 tail=start+5*sizeof(flight::Run);
    bytes.Append(src+tail,end-tail);
    const uint32 hash=FCrc::MemCrc32(bytes.GetData(),bytes.Num());
    bytes.Append(reinterpret_cast<const uint8*>(&hash),4);
    if(!FFileHelper::SaveArrayToFile(bytes,*path)||!copy->read(path)||loaded.loot.revision||
       loaded.loot.dropped||loaded.loot.held(loaded.act)!=6||copy->session!=data->session)return false;
    bytes[12]^=1;
    return FFileHelper::SaveArrayToFile(bytes,*path)&&!copy->read(path);
}
