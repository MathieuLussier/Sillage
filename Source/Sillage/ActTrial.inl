// Isolated UI walk-through, compiled into the same package as the QA peers.
// Explicit scene setup here is for layout checks. Full unmodified traversal
// and reward assertions live in QA/FirstAct.cpp.
// Eight seconds at 30 fps. Same approach, fixed inputs and camera settings.
bool views=false;
// Isolated pose study. Drive a hostile and a summoned skeleton over the same
// stones with the same path. Only the renderer runs during this close-up.
void StudyFeet(int tick){
    r.nEnemies=1;
    auto& foe=r.enemies[0];
    auto& ally=r.skill.minions[0];
    if(!tick){
        foe={};foe.uid=1;foe.hp=foe.maxHp=100;foe.r=.65f;
        foe.p={r.p.x+1.63f,r.p.y-3.0f};
        ally.p={foe.p.x-1.87f,foe.p.y};ally.life=10;
    }
    const flight::V dir=tick<146?flight::V{0,1}:tick<167?flight::V{-1,0}:
        tick<275?flight::V{0,-1}:flight::V{0,1};
    const float speed=tick<30||tick>=405||(tick>=275&&tick<326)?0.f:3.12f;
    if(speed>0)foe.dir=ally.dir=dir;
    for(auto* pos:{&foe.p,&ally.p}){
        pos->x+=dir.x*speed*flight::Dt;pos->y+=dir.y*speed*flight::Dt;
    }
    foe.age+=flight::Dt;ally.life-=flight::Dt;
}
void ActReel(){
    if(frame==25){
        views=FParse::Param(FCommandLine::Get(),TEXT("VistaStudy"));
        flight::start(r,{},603711,Stage.closeup?8:views?6:5);
        flight::beginAct(r);
        r.p={flight::SitesAct[1].p.x-14,flight::SitesAct[1].p.y-4};
        if(Stage.closeup){r.p={-30.1f,7.65f};r.act.started=r.act.done=2;}
        InFlight=true;ui.page=Page::Play;ui.quality=2;d.Options.shake=0;
        d.Options.master=84;d.Options.music=31;d.Options.effects=85;
        Music.recordTick=0;Music.recording.Reset();
    }
    // Four editorial cuts. No scripted hits, movement and attacks use step().
    if(views&&frame>=25&&frame<505&&(frame-25)%120==0){
        int scene=(frame-25)/120;
        flight::start(r,{},603711,6);flight::beginAct(r);
        r.act.patrol=60;
        r.p=flight::SitesAct[scene==0?0:scene==1?5:scene==2?1:7].p;
        if(scene==1){r.act.started=r.act.done=32;r.p.y-=10;}
        if(scene==3){r.act.started=r.act.done=128;r.p.y+=6;}
    }
    if(frame>=25&&frame<505&&(frame-25)%2==0&&!FParse::Param(FCommandLine::Get(),TEXT("MeasureRun")))
        Shot(*FString::Printf(TEXT("shot%04d"),(frame-25)/2));
    if(frame==505){
        Check(Music.recording.Num()==8*32000*4&&FFileHelper::SaveArrayToFile(Music.recording,*(Book.Folder/TEXT("scene.pcm"))),TEXT("Reel audio"));
    }
    if(frame==510){
        Check(ui.page==Page::Play&&r.act.started&&(Stage.closeup||flight::valid(r)),TEXT("Act I reel"));
        if(Stage.closeup)Check(Stage.hostile.samples>150&&Stage.allied.samples>150&&
            Stage.hostile.peak<.001&&Stage.allied.peak<.001,TEXT("Foot contact under 1 mm/s"));
        StopQA();
    }
}
void ActTour(){
    if(frame==3){
        d.Active=d.otherActive=0;d.Profile.pilots=511;
        ui.page=Page::Home;ui.suspended=false;ui.campaign=true;
        ui.seed=603711;
    }
    if(frame==14)Shot(TEXT("home"));
    if(frame==20){ui.index=1;Handle(Action::PlaySolo);}
    if(frame==26){ui.pilot=5;Handle(Action::Start);}
    if(frame==37){
        Check(r.act.active&&d.Active&&flight::valid(r),TEXT("Act I start from menu"));
        Shot(TEXT("arrival"));
    }
    if(frame==45){
        Handle(Action::Suspend);
        auto backup=MakeUnique<FLedger>();
        Check(backup->Open(true)&&backup->Data.Active&&backup->Data.Run.seed==r.seed&&
            backup->Data.Run.act.active,TEXT("Act I isolated save and reload"));
        Handle(Action::Resume);
        r.p=flight::SitesAct[1].p;
    }
    if(frame==49){r.p={-30,-1};ui.quality=0;}
    if(frame==51)Shot(TEXT("fork-low"));
    if(frame==53){r.p={-30,6};ui.quality=2;}
    if(frame==55)Shot(TEXT("fork-return"));
    if(frame==57)r.p=flight::SitesAct[1].p;
    if(frame==62)Shot(TEXT("relay"));
    if(frame==71)r.xp=r.need;
    if(frame==84){
        Check(ui.page==Page::Draft,TEXT("Act I upgrade"));
        Shot(TEXT("choices"));
    }
    if(frame==93){ui.index=0;Handle(Action::Choose);r.xp=r.need;}
    if(frame==106)Shot(TEXT("passives"));
    if(frame==116){ui.index=0;Handle(Action::Choose);r.p=flight::SitesAct[7].p;}
    if(frame==139)Shot(TEXT("crypt"));
    if(frame==142){
        r.p=flight::SitesAct[2].p;r.act.started=r.act.done=r.act.taken=2;
        Shot(TEXT("crossing"));
    }
    if(frame==150){
        flight::start(r,d.Profile,91321,5);flight::beginAct(r);
        r.act.started=r.act.done=r.act.taken=6;
        r.p={32.5f,-1.5f};Shot(TEXT("wall"));
    }
    if(frame==159){r.p=flight::Backwater[1];Shot(TEXT("ford"));}
    if(frame==168){
        flight::start(r,d.Profile,91321,5);flight::beginAct(r);
        r.act.started=r.act.done=r.act.taken=494;
        r.p=flight::SitesAct[4].p;
    }
    if(frame==259){
        Check(flight::valid(r)&&r.act.live[4]==1&&flight::guardianShot(r)>1&&r.nZones==0,TEXT("Act I guardian"));
        Shot(TEXT("guardian"));
    }
    if(frame==370){
        Check(flight::guardianShot(r)<0&&r.nZones>=3,TEXT("Act I warnings follow the cinematic"));
        Shot(TEXT("lanes"));
    }
    if(frame==384)for(int i=0;i<r.nEnemies;++i)r.enemies[i].hp=0;
    if(frame==392){
        Check(ui.page==Page::Results&&r.act.won()&&!d.Active&&d.soloGranted==510,TEXT("Act I sealed the four rewards"));
        int coins=d.Profile.coins;
        Grant(r,0,d.soloGranted);
        Check(d.Profile.coins==coins,TEXT("Act I receipt is idempotent"));
        Shot(TEXT("results"));
    }
    if(frame==404)StopQA();
}
