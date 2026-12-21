// Host-only fixtures exercise the disk format and the authoritative passage.
// No state, profile or progress is taken from a live network session.
bool FCompanyNet::TrialCampaign(const FString& folder){
    if(!FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))||!folder.EndsWith(TEXT("CampaignTour")))return false;
    auto source=MakeUnique<CompanySave>(),disk=MakeUnique<CompanySave>();
    auto& team6=source->team;
    source->session=FGuid::NewGuid();source->roster=15;
    for(auto& id:source->ids)id=FGuid::NewGuid();
    const int classes6[4]={6,6,8,3};
    team6.begin(917,classes6);
    team6.enterAct(1);team6.tick(15);
    const auto path6=folder/TEXT("Company2013.sav");
    source->version=2013;
    constexpr int32 start6=STRUCT_OFFSET(CompanySave,team)+STRUCT_OFFSET(flight::Team,world);
    constexpr int32 end6=STRUCT_OFFSET(CompanySave,crc);
    constexpr int32 tail6=start6+5*sizeof(flight::Run);
    const auto* src6=reinterpret_cast<const uint8*>(source.Get());
    TArray<uint8> bytes6;bytes6.Append(src6,start6);
    for(int i=0;i<5;++i)bytes6.Append(src6+start6+i*sizeof(flight::Run),STRUCT_OFFSET(flight::Run,campaign));
    bytes6.Append(src6+tail6,end6-tail6);
    const uint32 check6=FCrc::MemCrc32(bytes6.GetData(),bytes6.Num());
    bytes6.Append(reinterpret_cast<const uint8*>(&check6),4);
    if(!FFileHelper::SaveArrayToFile(bytes6,*path6)||!disk->read(path6)||
        !disk->team.heroes[1].campaign.imported||disk->session!=source->session)return false;
    auto& restored6=disk->team;
    auto& w6=restored6.world;
    w6.act.done=w6.act.started=14;w6.act.patrol=60;
    for(auto& h:restored6.heroes){h.act.taken=14;h.p=flight::land(w6.act).sites[4].p;}
    w6.p=restored6.heroes[0].p;
    restored6.tick(15);
    if(!w6.act.live[4])return false;
    for(int i=0;i<w6.nEnemies;++i)if(w6.enemies[i].type==20)w6.enemies[i].hp=0;
    w6.xp=w6.need-.25f;
    restored6.tick(15);
    const auto offers=folder/TEXT("CompanyOffers.sav");
    if(!w6.act.won()||!restored6.heroes[1].reward||!disk->write(offers)||!source->read(offers))return false;
    for(int i=0;i<4;++i){
        const auto& h=team6.heroes[i];
        if(!h.reward||h.choice[0]!=restored6.heroes[i].choice[0]||
            !team6.pick(i,flight::handToken(h),i%team6.options(i),true))return false;
    }
    team6.tick(15);
    const auto halt6=folder/TEXT("CompanyStop.sav");
    const auto& world6=team6.world;
    if(!world6.campaign.halt())return false;
    for(int i=0;i<4;++i)if(!team6.confirmHalt(i,1,flight::prepare(team6.heroes[i]),true))return false;
    if(!source->write(halt6)||!disk->read(halt6)||w6.campaign.ready!=15||w6.xp!=world6.xp||
       restored6.heroes[1].campaign.size!=1)return false;
    const auto entry6=folder/TEXT("CompanyEntry.sav");
    if(!restored6.depart(7,4)||restored6.depart(7,4)||!disk->write(entry6)||!source->read(entry6))return false;
    auto view6=MakeUnique<flight::Run>();
    team6.view(3,*view6);
    return view6->campaign.chapter==2&&view6->campaign.ready==0&&view6->campaign.size==1&&
        view6->campaign.secured(1)==30&&view6->xp==w6.xp&&view6->need==w6.need&&view6->level==w6.level;
}
