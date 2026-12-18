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
        r.p={flight::land(r.act).sites[1].p.x-14,flight::land(r.act).sites[1].p.y-4};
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
        r.p=flight::land(r.act).sites[scene==0?0:scene==1?5:scene==2?1:7].p;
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
    if(frame==10){
        // Exercise the shared camp, field and portrait renderer without
        // adding the test poses to the active scene or touching a profile.
        auto sample=MakeUnique<FWindStage>();
        for(int i=0;i<FWindStage::Count;++i)sample->batch[i].Mesh=Stage.batch[i].Mesh;
        auto count=[&](int mesh){return sample->batch[mesh].Poses.Num();};
        bool held=true,gestures=true;
        Check(Stage.loaded==int(FWindStage::Count),TEXT("All staged meshes loaded"));
        for(int hero=0;hero<flight::NPilots;++hero){
            FWindStage::Motion pose{};
            pose.shift=.8f;
            sample->Hero(pose,hero,FVector::ZeroVector,1,FLinearColor::Black,false);
            auto& weapon=sample->batch[FWindStage::Weapon+hero].Poses;
            if(weapon.IsEmpty()){gestures=false;continue;}
            const auto shift=weapon.Last().GetRotation();
            pose.shift=0;pose.gesture=.5f;
            sample->Hero(pose,hero,FVector::ZeroVector,1,FLinearColor::Black,false);
            gestures&=!shift.Equals(weapon.Last().GetRotation(),.02);
            for(int house=1;house<=flight::Houses;++house){
                flight::Loadout gear{};
                gear.pieces[0]=uint16((3<<6)|house);
                sample->Hero({},hero,FVector::ZeroVector,1,FLinearColor::Black,false,0,0,gear);
            }
            held=held&&count(FWindStage::Weapon+hero)==flight::Houses+2&&count(FWindStage::Guard+hero)==flight::Houses+2;
        }
        Check(gestures,TEXT("9 distinct Shift and power weapon rotations"));
        Check(!count(FWindStage::GreatBlade)&&held,TEXT("All 9 heroes keep both hands and no back sword across 3 weapon families"));
    }
    if(frame==14)Shot(TEXT("home"));
    if(frame==16){
        ui.page=Page::Options;ui.focus=11;
        if(!(d.networkPrefs&8)){ui.index=3;Handle(Action::NetworkPref);}
        Shot(TEXT("settings"));
    }
    if(frame==19){
        auto copy=MakeUnique<FLedger>();
        Check(copy->Open(true)&&(copy->Data.networkPrefs&8),TEXT("Damage numbers preference survives reload"));
        ui.index=3;Handle(Action::NetworkPref);ui.page=Page::Home;ui.focus=0;
    }
    if(frame==20){ui.index=1;Handle(Action::PlaySolo);}
    if(frame==26){ui.pilot=5;Handle(Action::Start);}
    if(frame==37){
        Check(Music.loadedThemes==FActMusic::Tracks&&Music.Files==FOrchestre::FileCount,TEXT("Act I soundtrack loaded"));
        Check(r.act.active&&d.Active&&flight::valid(r),TEXT("Act I start from menu"));
        Shot(TEXT("arrival"));
    }
    if(frame==45){
        Handle(Action::Suspend);
        auto backup=MakeUnique<FLedger>();
        Check(backup->Open(true)&&backup->Data.Active&&backup->Data.Run.seed==r.seed&&
            backup->Data.Run.act.active&&backup->Data.Run.act.plan==r.act.plan&&r.act.plan!=0,TEXT("Act I isolated save and reload"));
        Handle(Action::Resume);
        r.p=flight::land(r.act).sites[1].p;
    }
    if(frame==49){r.p={-30,-1};ui.quality=0;}
    if(frame==51)Shot(TEXT("fork-low"));
    if(frame==53){r.p={-30,6};ui.quality=2;}
    if(frame==55)Shot(TEXT("fork-return"));
    if(frame==57)r.p=flight::land(r.act).sites[1].p;
    if(frame==62)Shot(TEXT("relay"));
    if(frame==71)r.xp=r.need;
    if(frame==73||frame==74||frame==75)ui.mouse=FVector2D(ui.output.X*.889,ui.output.Y*.7855);
    if(frame==75){
        Check(ui.pickHover&&ui.previewCard<0,TEXT("Hover without selecting"));
        Shot(TEXT("hover"));
    }
    if(frame==77)Key(EKeys::One);
    if(frame==84){
        Check(ui.previewCard==0,TEXT("Select medallion without confirming"));
        Check(ui.page==Page::Play&&r.reward&&ui.pickOpen,TEXT("Act I upgrade"));
        Shot(TEXT("choices"));
    }
    if(frame==86)Key(EKeys::One);
    if(frame==88){Check(ui.previewCard==-1,TEXT("Clear medallion"));Key(EKeys::Escape);}
    if(frame==89){Check(!ui.pickOpen&&r.reward,TEXT("Fold and retain"));Key(EKeys::Tab);}
    if(frame==90)Key(EKeys::One);
    if(frame==92)Key(EKeys::Enter);
    if(frame==94){Check(!r.reward,TEXT("Explicit confirmation"));r.xp=r.need;}
    if(frame==101)Key(EKeys::Two);
    if(frame==106)Shot(TEXT("passives"));
    if(frame==116){ui.index=0;Handle(Action::Choose);r.p=flight::land(r.act).sites[7].p;}
    if(frame==139)Shot(TEXT("crypt"));
    if(frame==142){
        r.p=flight::land(r.act).sites[2].p;r.act.started=r.act.done=r.act.taken=2;
        Shot(TEXT("crossing"));
    }
    if(frame==150){
        flight::start(r,d.Profile,91321,5);flight::beginAct(r);
        r.act.started=r.act.done=r.act.taken=6;
        r.p={32.5f,-1.5f};Shot(TEXT("wall"));
    }
    if(frame==163)Shot(TEXT("quest"));
    if(frame==159){r.p=flight::Backwater[1];Shot(TEXT("ford"));}
    if(frame==168){
        flight::start(r,d.Profile,91321,5);flight::beginAct(r);
        r.act.started=r.act.done=r.act.taken=494;
        r.p=flight::land(r.act).sites[4].p;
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
    if(frame==440){Check(ui.finale(),TEXT("Act I finale before tally"));Shot(TEXT("finale"));}
    if(frame==557){
        Check(ui.page==Page::Results&&r.act.won()&&!d.Active&&d.soloGranted==510,TEXT("Act I sealed the four rewards"));
        int coins=d.Profile.coins;
        Grant(r,0,d.soloGranted);
        Check(d.Profile.coins==coins,TEXT("Act I receipt is idempotent"));
        Shot(TEXT("results"));
    }
    if(frame==573){
        flight::start(r,d.Profile,603711,6);flight::beginAct(r);
        r.p=flight::land(r.act).sites[1].p;
        r.act.patrol=60;r.act.done=r.act.started=2;
        r.fire=1;r.invuln=3;
        for(int i=0;i<7;++i){
            auto& unit=r.enemies[r.nEnemies++];
            constexpr int types[]={0,1,2,5,7,9,10};unit={};unit.type=types[i];unit.uid=++r.serial;
            unit.p={r.p.x+3,r.p.y+(i-3)*2.f};
            unit.hp=unit.maxHp=440;unit.chill=i==0||i==2||i==4?2.f:0.f;
            unit.clock=.45f;unit.age=1;
        }
        InFlight=true;ui.lastSample=-1;ui.callTime=0;ui.page=Page::Play;
    }
    if(frame==581)Shot(TEXT("shatter"));
    if(frame==592){
        Check(r.skill.uses==1&&r.shield>=12&&ui.dps>0&&ui.nextHit>0,TEXT("Oracle shield, visible hits and personal DPS"));
        Shot(TEXT("combat"));
    }
    if(frame==604||frame==640||frame==676){
        int which=(frame-604)/36;
        flight::start(r,d.Profile,603711,6);flight::beginAct(r);
        r.p=flight::land(r.act).sites[1].p;
        r.act.patrol=60;r.act.done=r.act.started=2;
        r.fire=5;r.invuln=4;
        auto& foe=r.enemies[r.nEnemies++];
        foe={};foe.uid=++r.serial;foe.p={r.p.x+2,r.p.y+3};
        foe.hp=foe.maxHp=2000;foe.clock=3;foe.age=1;
        foe.chill=which!=2?3.f:0;
        foe.mark=which?3.f:0;
        foe.burn=which==1?0:3.f;
    }
    if(frame==611||frame==647||frame==683){
        const int which=(frame-611)/36;
        Check(r.resonance.lock&&r.resonance.fusion==which+1,TEXT("Elemental reaction in combat"));
        Shot(which==0?TEXT("steam"):which==1?TEXT("prison"):TEXT("souls"));
    }
    if(frame==691){
        r.nEnemies=0;
        r.zones[0]={{r.p.x,r.p.y}, {}, 2.2f,2,3,flight::Drain,3};
        r.zones[1]={{r.p.x+3,r.p.y-5}, {}, 2.5f,.72f,1.45f,flight::Blast,3};
        r.zones[2]={{r.p.x-5,r.p.y+2},{r.p.x+3,r.p.y+8},.66f,.56f,1.13f,flight::Beam,3};
        r.nZones=3;
    }
    if(frame==699)Shot(TEXT("hazards"));
    if(frame==701)ui.quality=0;
    if(frame==705)Shot(TEXT("hazards-low"));
    if(frame==708)ui.quality=2;
    if(frame==710){
        InFlight=false;ui.page=Page::Tree;ui.treeHero=6;ui.back=Page::Home;
        d.Profile.mastery[6]=3000;d.Profile.talents[6]=0;
    }
    if(frame==715||frame==719||frame==723)Key(EKeys::Enter);
    if(frame==717||frame==721)Key(EKeys::Down);
    if(frame==726){
        Check(d.Profile.talents[6]==73,TEXT("Three ranks from the menu"));
        Shot(TEXT("tree"));
    }
    if(frame==730)Key(EKeys::F);
    if(frame==733){
        Check(ui.comparing==18&&ui.testPaths[0].damage>0&&ui.testPaths[1].damage>0&&d.Profile.talents[6]==73,TEXT("Compare paths without spending"));
        Shot(TEXT("study"));
    }
    if(frame==738)Key(EKeys::F);
    if(frame==741)Key(EKeys::R);
    if(frame==745){
        Check(!d.Profile.talents[6]&&flight::points(d.Profile,6)==4,TEXT("Free refund"));
        StopQA();
    }
}
