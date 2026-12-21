// Included inside FSky. Only -SkyTest activates the isolated QA profile.
// Stress testing drives the exact gameplay loop. The initial population is artificial.
bool DisplayTest=false, PendingSave=false, PendingLoad=false, Marathon=false, Benchmark=false, Gallery=false, Verify=false, KeyTest=false, PowerTest=false, WaveTest=false, SilenceTest=false, CursorTest=false, LegendTest=false, Simulating=false;
int Ensures=0, MaxFoes=0, MaxShots=0, MaxZones=0;
double Previous=0, TimeRun=0;
TArray<float> FrameMs;
void Check(bool ok,const TCHAR* label)
{
    if(!ok) ++Ensures;
    Log(FString(ok?TEXT("PASS "):TEXT("FAIL "))+label);
}
TArray<float> ActMs;
void StopQA()
{
    if(motionTiming||motionTrace)FinishMotionStudy();
    if(Stage.measure&&ActMs.Num()){
        ActMs.Sort();
        Log(FString::Printf(TEXT("MARCH samples=%d p50=%.2fms p95=%.2fms hostile=%d peak=%.6fm/s allied=%d peak=%.6fm/s"),
            ActMs.Num(),ActMs[ActMs.Num()/2],ActMs[ActMs.Num()*95/100],
            Stage.hostile.samples,Stage.hostile.peak,Stage.allied.samples,Stage.allied.peak));
    }
    if(chapterAudio){
        const auto& sound6=Music.Arc;
        FString counts6;
        for(int j6=0;j6<chapter_listen::Count;++j6){
            counts6+=FString::Printf(TEXT(" %s=%d"),UTF8_TO_TCHAR(chapter_listen::chapterVoiceInfo[j6].key),sound6.hits[j6]);
        }
        Log(FString::Printf(TEXT("SOUND banks=%d missing=%d accepted=%d replaced=%d rejected=%d max=%d frames=%llu%s"),
            Music.ArcLoads,Music.ArcMissing,sound6.accepted,sound6.replaced,sound6.discarded,sound6.high,Music.Sent,*counts6));
        Check(Music.ArcMissing==0&&Music.ArcLoads>0&&Music.Sent>0&&uint64(Music.recording.Num())==4*Music.Sent&&
            FFileHelper::SaveArrayToFile(Music.recording,*(Book.Folder/TEXT("Chapter.pcm"))),TEXT("Chapter stereo recording"));
    }
    Log(FString::Printf(TEXT("DONE audio=%d frames=%llu active=%d failed=%d"),Music.Files,Music.Sent,int(Music.Device.IsValid()),Ensures));
    FPlatformMisc::RequestExit(false);
}
void Fight(int n,bool pressure)
{
    flight::start(r,d.Profile,4627+n,n);
    ui.pilot=n;
    r.wave=pressure?100:5*(n+1);
    r.biome=n%5;
    r.level=pressure?78:9;
    for(int i=0;i<(pressure?60:4);++i) r.perks[i]=1;
    r.invuln=80;
    flight::step(r,{});
    // This artificial crowd starts in combat. Time spent in the opening
    // shot would swallow the scripted input and invalidate the load test.
    // SoloJourneyTrial exercises the actual entrance separately.
    r.vault.entrance=0;
    if(r.nEnemies>0) r.enemies[0].p={5.4f,-3};
    FRandomStream rng(480);
    int count=pressure?154:18;
    for(int i=r.nEnemies;i<count;++i)
    {
        float a=i*2.4f;
        float size=float(rng.FRandRange(3.6,pressure?14:11));
        auto& e=r.enemies[i];
        e.p={size*FMath::Cos(a),size*FMath::Sin(a)};
        e.uid=++r.serial;
        e.type=i%15;
        e.elite=i%5==0?i%8:-1;
        e.hp=e.maxHp=pressure?2300:98;
        e.clock=i*.011f;
        e.r=.52f;
        ++r.nEnemies;
    }
    if(pressure)
    {
        for(int i=0;i<295;++i)
        {
            auto& s=r.shots[r.nShots++];
            s.p={float(rng.FRandRange(-7,7)),float(rng.FRandRange(-10,10))};
            s.vel={3*FMath::Cos(i*1.6f),3*FMath::Sin(i*1.6f)};
            s.hostile=i%3==0;s.r=.14f;s.life=8;s.dmg=4;
        }
        for(int i=0;i<26;++i)
        {
            auto& z=r.zones[r.nZones++];
            z.a={float(rng.FRandRange(-7,7)),float(rng.FRandRange(-11,11))};
            z.r=1.35f;z.time=z.total=2;
        }
    }
    Stage.Focus=FVector2D::ZeroVector;
    ui.page=Page::Play;
    InFlight=true;
}
void LoadTest()
{
    if(frame==1) if(auto* cap=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))) cap->Set(0.f,ECVF_SetByCode);
    if(frame==1 || r.waveTime>=1.6f || r.nEnemies<110 || r.nShots<180 || r.dead) Fight(0,true);
    if(r.reward){flight::choose(r,0);ui.page=Page::Play;}
    MaxFoes=FMath::Max(MaxFoes,r.nEnemies);MaxShots=FMath::Max(MaxShots,r.nShots);MaxZones=FMath::Max(MaxZones,r.nZones);
    if(frame==105) Shot(TEXT("stress"));
    double now=FPlatformTime::Seconds();
    if(frame>260)
    {
        FrameMs.Add(float((now-Previous)*1000));
        TimeRun+=now-Previous;
    }
    Previous=now;
    if(TimeRun>=12 && FrameMs.Num()>=600)
    {
        FrameMs.Sort();
        int w=0,h=0;
        Controller->GetViewportSize(w,h);
        auto mem=FPlatformMemory::GetStats();
        Log(FString::Printf(TEXT("BENCH %dx%d gpu=%s frames=%d wall=%.3fs avg=%.1ffps p50=%.2fms p95=%.2fms p99=%.2fms max=%.2fms peakMiB=%llu enemies=%d shots=%d zones=%d"),
            w,h,*GRHIAdapterName,FrameMs.Num(),TimeRun,FrameMs.Num()/TimeRun,FrameMs[FrameMs.Num()/2],FrameMs[FrameMs.Num()*95/100],FrameMs[FrameMs.Num()*99/100],FrameMs.Last(),uint64(mem.PeakUsedPhysical>>20),MaxFoes,MaxShots,MaxZones));
        StopQA();
    }
}
void Tour()
{
    int i=(frame-1)/200, part=(frame-1)%200;
    if(i==5)
    {
        if(part==0)
        {
            Fight(1,false);
            r.reward=false;r.xp=0;r.need=10000;r.waveTime=6;r.spawn=9;
            r.nZones=0;r.nShots=0;r.nEnemies=1;
            auto& foe=r.enemies[0];
            foe.p={7,0};foe.dir={-1,0};foe.warn=.8f;foe.rush=.54f;
            foe.elite=2;foe.phase=1;foe.age=0;foe.hp=foe.maxHp=7000;
        }
        if(part==18) Shot(TEXT("telegraph"));
        if(part==87)
        {
            r.rest=4;r.waiting=0;r.waveTime=35;r.event=-1;
            r.nEnemies=r.nShots=r.nZones=0;
        }
        if(part==131) Shot(TEXT("crossing"));
        if(part==183) StopQA();
        return;
    }
    if(i>5) { StopQA();return; }
    if(part==0)
    {
        ui.page=Page::Pilots;ui.pilot=i;InFlight=false;Stage.streaks.Reset();
    }
    if(part==60) Shot(*FString::Printf(TEXT("hero%d"),i));
    if(part==66) ui.page=Page::Guide;
    if(part==73) Shot(*FString::Printf(TEXT("guide%d"),i));
    if(part==80) Fight(i,false);
    if(part==116) Shot(*FString::Printf(TEXT("boss%d"),i));
    if(part==181) Shot(*FString::Printf(TEXT("clash%d"),i));
}
void Journey()
{
    // Menu navigation, text input, actual reward screen, death, purchase and restart.
    if(frame==1)
    {
        d=FVoyage{};
        ui=sail::UI{};
    }
    if(frame==46 || frame==48 || frame==50 || frame==53 || frame==56 || frame==59) Key(EKeys::Down);
    if(frame==63 || frame==78 || frame==109 || frame==139) Key(EKeys::Enter);
    if(frame==69 || frame==71) Key(EKeys::Left);
    if(frame==70) Key(EKeys::Down);
    if(frame==73) Key(EKeys::Tab);
    if(frame==83) Key(EKeys::Z);
    if(frame==88) {Check(ui.page==Page::Keys && ui.pendingPrefs.options.master==90 && ui.pendingPrefs.options.music==55 && ui.pendingPrefs.options.key(0)==EKeys::Z,TEXT("options remap"));Shot(TEXT("keys"));}
    if(frame==99) Key(EKeys::F5);
    if(frame==96 || frame==103) Key(EKeys::Escape);
    if(frame==117)Key(EKeys::Four);
    if(frame==121)Key(EKeys::Six);
    if(frame==125)Key(EKeys::Two);
    if(frame==129)Key(EKeys::Seven);
    if(frame==130)Key(EKeys::H);
    if(frame==132){Check(ui.showDifficulty,TEXT("difficulty opened"));Shot(TEXT("challenge192"));}
    if(frame==134)Key(EKeys::Two);
    if(frame==136)Check(ui.challenge==1&&!ui.showDifficulty,TEXT("Veteran selected"));
    if(frame==150)Check(InFlight && r.rules.challenge==1&&r.seed==4627,TEXT("menu to seeded game"));
    if(frame==166) Key(EKeys::Escape);
    if(frame==170) Check(ui.page==Page::Pause,TEXT("pause"));
    if(frame==173) Key(EKeys::Escape);
    if(frame==180) Check(ui.page==Page::Play,TEXT("resume"));
    if(frame==190) {r.xp=r.need;acc=flight::Dt;}
    if(frame==213) {Check(ui.page==Page::Draft,TEXT("reward"));Shot(TEXT("choice"));}
    if(frame==216)Key(EKeys::Two);
    if(frame==218){Check(ui.previewCard==1&&r.reward,TEXT("card preview only"));Key(EKeys::Two);}
    if(frame==220){Check(ui.previewCard==-1&&r.reward,TEXT("card deselect"));Key(EKeys::Three);}
    if(frame==222) Key(EKeys::One);
    if(frame==224){Check(ui.previewCard==0&&r.reward,TEXT("card changed before confirmation"));Shot(TEXT("preview192"));}
    if(frame==226)Key(EKeys::Enter);
    if(frame==230)
    {
        Check(ui.page==Page::Play && r.stack(r.choice[0])!=0,TEXT("choose"));
        r.coins=30;r.hp=1;r.invuln=0;r.shield=0;
        auto& z=r.zones[r.nZones++];z.a=r.p;z.r=4;z.kind=flight::Blast;z.time=.002f;z.total=1;
        acc=flight::Dt;
    }
    if(frame==333)
    {
        Check(ui.page==Page::Dead && !d.Active && d.Profile.runs==1,TEXT("death & reward"));
        Shot(TEXT("death"));
    }
    if(frame==342 || frame==345) Key(EKeys::Down);
    if(frame==351 || frame==365) Key(EKeys::Enter);
    if(frame==387)
    {
        Check(ui.page==Page::Workshop && d.Profile.meta[0],TEXT("purchase"));
        Shot(TEXT("shop"));
    }
    if(frame==397) Key(EKeys::Escape);
    if(frame==490)Key(EKeys::R);
    if(frame==532)
    {
        Check(InFlight && r.maxHp>=110,TEXT("restart with bonus"));
        Handle(Action::Suspend);
        Save();
        Log(FString::Printf(TEXT("WRITTEN %u %d %d"),r.seed,r.seconds,r.tick));
        StopQA();
    }
}
void SilenceControls()
{
    // Seed 42 produces a natural Silence on wave two for the Ironbreaker.
    if(frame==1)
    {
        auto empty=MakeUnique<FVoyage>();d=*empty;ui=sail::UI{};
        ui.page=Page::Play;ui.pilot=1;InFlight=true;
        flight::start(r,d.Profile,42,1);
        r.wave=2;r.invuln=80;r.need=100000;
        for(int n=0;n<765;++n)flight::step(r,{});
        Check(r.event==-1 && r.nEnemies>0,TEXT("before silence"));
    }
    if(frame==40)
    {
        Check(r.event==flight::SilenceEvent && r.eventTime>11,TEXT("natural silence active"));
        Shot(TEXT("silenceStart"));
    }
    if(frame==61)Key(EKeys::RightMouseButton);
    if(frame==86)
    {
        Check(r.casts==1 && r.power.cooldown>0,TEXT("power during silence"));
        Shot(TEXT("silencePower"));
    }
    if(frame==153){d.Options.french=1;d.Options.hints=false;d.Options.intensity=0;}
    if(frame==270)
    {
        Check(r.event==flight::SilenceEvent && r.eventTime>7 && !d.Options.intensity,TEXT("silence with reduced effects"));
        Shot(TEXT("silenceFrench"));
    }
    if(frame==360){d.Options.french=0;d.Options.intensity=100;}
    if(frame==708)
    {
        Check(r.event==flight::SilenceEvent && r.eventTime<1,TEXT("last second"));
        Shot(TEXT("silenceLast"));
    }
    if(frame==763)
    {
        Check(r.event==-1 && ui.silenceLifted>0 && r.fire>0,TEXT("fire resumed and end cue"));
        Shot(TEXT("silenceLifted"));
    }
    if(frame==840)
    {
        Check(ui.silenceLifted==0 && flight::valid(r),TEXT("end cue cleared"));
        Shot(TEXT("silenceOver"));
    }
    if(frame==865)
    {
        Fight(1,false);
        r.wave=3;r.event=flight::SilenceEvent;r.stage=2;r.eventTime=8;r.need=100000;
        r.enemies[0].type=15;
        d.Options.french=1;
        FCStringAnsi::Strcpy(d.Options.keys[sail::Power],"F");
    }
    if(frame==884)Shot(TEXT("silenceCaptain"));
    if(frame==904)StopQA();
}
void WaveControls()
{
    if(frame==1)
    {
        auto empty=MakeUnique<FVoyage>();d=*empty;ui=sail::UI{};
        ui.seed=99;Handle(Action::Start);
        r.invuln=100;r.fire=100;r.need=100000;
        Check(!d.Options.french && sail::translationReady(),TEXT("default English and packaged translations"));
    }
    if(frame==7) ui.page=Page::Options;
    if(frame==16) Shot(TEXT("enOptions"));
    if(frame==20||frame==22) Key(EKeys::E);
    if(frame==36||frame==74) Key(EKeys::F5);
    if(frame==33) Key(EKeys::Right);
    if(frame==40)
    {
        Check(d.Options.french==1 && r.nEnemies+r.waiting==flight::waveSize(r),TEXT("settings French during run"));
        Shot(TEXT("frOptions"));
    }
    if(frame==46) ui.page=Page::Play;
    if(frame==55) Shot(TEXT("frWave"));
    if(frame==62) ui.page=Page::Options;
    if(frame==66||frame==68) Key(EKeys::E);
    if(frame==71) Key(EKeys::Left);
    if(frame==78)
    {
        Check(!d.Options.french && r.kills==0 && r.nEnemies+r.waiting==flight::waveSize(r),TEXT("back to English"));
        ui.page=Page::Play;
        r.waveTime=34.99f;r.stage=2;
    }
    if(frame==85)
    {
        Check(r.waveTime>35 && !r.rest && r.waiting+r.nEnemies==flight::waveSize(r),TEXT("survived old cutoff"));
        for(int j=0;j<4000 && r.waiting;++j) flight::step(r,{});
        Check(!r.waiting && r.nEnemies==flight::waveSize(r),TEXT("finite roster"));
        for(int j=1;j<r.nEnemies;++j) r.enemies[j].hp=0;
    }
    if(frame==105)
    {
        Check(r.wave==1 && !r.rest && r.nEnemies==1 && r.kills+1==flight::waveSize(r),TEXT("last enemy holds wave"));
        Shot(TEXT("lastEnemy"));
    }
    if(frame==123) r.enemies[0].hp=0;
    if(frame==136)
    {
        Check(r.rest>0 && !r.nEnemies && r.kills==flight::waveSize(r),TEXT("only last kill ends wave"));
        Shot(TEXT("cleared"));
        r.rest=.05f;
    }
    if(frame==153)
    {
        Check(r.wave==2 && r.nEnemies>0 && r.nEnemies+r.waiting==flight::waveSize(r),TEXT("next roster"));
        Shot(TEXT("nextWave"));
    }
    if(frame==163)StopQA();
}
void PowerControls()
{
    int i=(frame-1)/84, part=(frame-1)%84;
    if(i>=flight::NPilots){StopQA();return;}
    if(part==0)
    {
        if(!i){auto empty=MakeUnique<FVoyage>();d=*empty;ui=sail::UI{};}
        Fight(i,false);
        r.need=100000; r.xp=0; r.fire=5;
        for(int j=0;j<r.nEnemies;++j) r.enemies[j].hp=r.enemies[j].maxHp=3000;
        r.enemies[1].p={3,0};
    }
    if(part==9 || part==26) Key(EKeys::RightMouseButton);
    if(part==18)
    {
        Check(r.casts==1 && r.power.ticks && r.dashCD==0 && (i==8?r.skill.minions[0].life>0:r.power.hits>0),TEXT("cast without dodge, power struck"));
        auto test=MakeUnique<FVoyage>();
        test->Run=r;test->Active=1;test->Serial=9;test->Checksum=test->Hash();
        Check(test->Decode() && test->Run.power.ticks==r.power.ticks && test->Run.power.hits==r.power.hits &&
            test->Run.power.cooldown==r.power.cooldown,TEXT("active power saved"));
    }
    if(part==23) Shot(*FString::Printf(TEXT("power%d"),i));
    if(part==47)
    {
        Check(r.casts==1 && r.power.cooldown>0 && flight::valid(r),TEXT("repeat during cooldown rejected"));
        Shot(*FString::Printf(TEXT("powerLate%d"),i));
    }
}
void SendTestKey(FKey key,bool down=true)
{
    FInputKeyEventArgs event(nullptr,FInputDeviceId::CreateFromInternalId(0),key,down?IE_Pressed:IE_Released,
        down?1.0f:0.0f,false,FPlatformTime::Cycles64());
    Simulating=true;
    Controller->InputKey(event);
    Simulating=false;
}
void Legends()
{
    if(frame==1){
        auto clean=MakeUnique<FVoyage>(); d=*clean;ui=sail::UI{};ui.seed=58859;
        d.Profile.pilots=31;d.Profile.mastery[4]=3000;
        d.Profile.seenEnemies=(1u<<25)-1;d.Profile.slain[21]=4;
        ui.page=Page::Pilots;ui.pilot=4;
    }
    if(frame==15)Shot(TEXT("legendHero"));
    if(frame==17)Key(EKeys::T);
    if(frame==23 || frame==31)Key(EKeys::Enter);
    if(frame==26)Key(EKeys::Down);
    if(frame==36){
        Check(ui.page==Page::Tree&&d.Profile.talents[4]==9&&flight::points(d.Profile,4)==2,TEXT("branch learned"));
        Shot(TEXT("legendTree"));
    }
    if(frame==39 || frame==46)Key(EKeys::Escape);
    if(frame==42)Key(EKeys::P);
    if(frame==45){
        Check(ui.page==Page::Sheet&&ui.panel==1,TEXT("sheet before play"));
        Shot(TEXT("legendPreview"));
    }
    if(frame==50)Key(EKeys::Enter);
    if(frame==61){
        Check(InFlight&&r.pilot==4&&r.talents==9,TEXT("talents carried into run"));
        r.wave=2;r.waveTime=1;r.waiting=0;r.nEnemies=0;r.event=-1;
    }
    if(frame==79){
        Check(ui.page==Page::Draft && r.gift==flight::Evolution,TEXT("evolution draft"));
        Shot(TEXT("legendEvolution"));
    }
    if(frame==83)Key(EKeys::Two);
    if(frame==85)Key(EKeys::Enter);
    if(frame==89){
        Check(!r.reward && r.path==2 && flight::powerStats(r).heal==6,TEXT("evolution selected"));
        r.wave=3;r.waveTime=1;r.rest=0;r.waiting=0;r.nEnemies=0;
    }
    if(frame==107){
        Check(ui.page==Page::Draft && r.gift==flight::Legendary,TEXT("legendary draft"));
        Shot(TEXT("legendGear"));
        auto copy=MakeUnique<FVoyage>();d.Serial=42;d.Checksum=d.Hash();
        TArray<uint8> data;
        data.Append(reinterpret_cast<const uint8*>(&d),sizeof(FVoyage));
        Check(copy->ReadBytes(data)&&copy->Run.gift==flight::Legendary&&copy->Run.choice[0]==r.choice[0]&&
            copy->Run.path==2&&copy->Profile.talents[4]==9,TEXT("restored progression and draft"));
        data[999]^=1;
        Check(!copy->ReadBytes(data),TEXT("v5 checksum rejected"));
    }
    if(frame==111)Key(EKeys::One);
    if(frame==113)Key(EKeys::Enter);
    if(frame==117){
        Check(ui.page==Page::Play && r.weapon==r.choice[0],TEXT("weapon equipped"));
        r.armour=flight::Frostmail;r.level=9;Key(EKeys::Tab);
    }
    if(frame==122){
        Check(ui.page==Page::Sheet && !ui.panel,TEXT("tab pauses"));
        Shot(TEXT("legendStats"));
    }
    if(frame==127)Key(EKeys::P);
    if(frame==134){Check(ui.panel==1,TEXT("live power sheet"));Shot(TEXT("legendLive"));}
    if(frame==136)Key(EKeys::Tab);
    if(frame==140){Check(ui.page==Page::Play,TEXT("tab resumes"));Key(EKeys::Escape);}
    if(frame==142)Shot(TEXT("legendPause"));
    if(frame==143)Key(EKeys::P);
    if(frame==148){
        Check(ui.page==Page::Sheet && ui.back==Page::Pause,TEXT("sheet from pause"));
        d.Options.french=1;Shot(TEXT("legendFrench"));
    }
    if(frame==151)Key(EKeys::Escape);
    if(frame==156){
        Check(ui.page==Page::Pause,TEXT("back to pause"));
        Handle(Action::Abandon);ui.page=Page::Log;ui.back=Page::Home;
    }
    if(frame==160||frame==163)Key(EKeys::Tab);
    if(frame==166)ui.focus=21;
    if(frame==170){Shot(TEXT("legendLog"));Key(EKeys::Enter);}
    if(frame==178){
        Check(ui.page==Page::Beast && ui.beast==21,TEXT("bestiary creature"));
        Shot(TEXT("legendBeast"));
    }
    if(frame==181)Key(EKeys::Right);
    if(frame==185)Key(EKeys::Escape);
    if(frame==190)Check(ui.page==Page::Log && ui.section==2&&ui.focus==22,TEXT("bestiary returns to selection"));
    if(frame>=193 && frame<293){
        const int i=(frame-193)/20,part=(frame-193)%20;
        if(!part){ui.pilot=i;ui.page=Page::Sheet;ui.panel=1;ui.back=Page::Pilots;d.Options.french=i%2;}
        if(part==9)Shot(*FString::Printf(TEXT("legendInfo%d"),i));
    }
    if(frame==295){
        d.Options.french=0;
        Fight(3,false);r.fire=10;
        auto& boss=r.enemies[0];boss.hp=boss.maxHp*.42f;
    }
    if(frame==343){
        Check(r.enemies[0].phase==1 && r.enemies[0].action==0,TEXT("guardian windup"));
        Shot(TEXT("legendPhase"));
    }
    if(frame==414){
        Check(r.enemies[0].action==1 && r.nZones>=4,TEXT("guardian signature"));
        Shot(TEXT("legendSignature"));
    }
    if(frame==420){
        Fight(0,false);r.need=100000;r.weapon=flight::Comet;r.armour=flight::Briars;
        r.p=flight::fields(0)[0].point;
    }
    if(frame==464)Shot(TEXT("legendSite"));
    if(frame==468)StopQA();
}
void CursorControls()
{
    if(frame==1)
    {
        auto empty=MakeUnique<FVoyage>(); d=*empty;
        Fight(1,true);
        r.need=100000;
    }
    // Viewport pixels, injected without moving the desktop pointer.
    const auto size=ui.output;
    if(frame>=98) ui.mouse=FVector2D(size.X-1,1);
    else if(frame>=90) ui.mouse=FVector2D(size.X*.55,size.Y*.46);
    else if(frame>=77 && frame<=82) ui.mouse=FVector2D(-1,-1);
    else if(frame>=32) ui.mouse=FVector2D(size.X*.65,size.Y*.58);
    else ui.mouse=FVector2D(size.X*.42,size.Y*.47);
    if(frame==24)
    {
        Log(FString::Printf(TEXT("CURSOR %dx%d"),size.X,size.Y));
        Check(ui.combatCursor() && ui.hasCursor && !ui.aiming && ui.cursorFlare==0 &&
              Controller->CurrentMouseCursor==EMouseCursor::Crosshairs,TEXT("stationary reticle in auto aim"));
        Shot(TEXT("cursorIdle"));
    }
    if(frame==33)
    {
        Check(ui.cursorFlare>.9f && ui.hasCursor,TEXT("fast sweep expands reticle"));
        Shot(TEXT("cursorSweep"));
    }
    if(frame==37) SendTestKey(d.Options.key(sail::Aim));
    if(frame==60)
    {
        Check(ui.aiming && ui.hasCursor && ui.cursorFlare==0,TEXT("manual aim after sweep"));
        Shot(TEXT("cursorAim"));
    }
    if(frame==62) SendTestKey(d.Options.key(sail::Aim),false);
    if(frame==66) Key(EKeys::Escape);
    if(frame==69)
    {
        Check(ui.page==Page::Pause && !ui.combatCursor() && Controller->CurrentMouseCursor==EMouseCursor::Default,
              TEXT("normal pointer in pause"));
        Shot(TEXT("cursorPause"));
    }
    if(frame==73) Key(EKeys::Escape);
    if(frame==81) Check(ui.page==Page::Play && !ui.combatCursor() && !ui.hasCursor,TEXT("no stale cursor outside viewport"));
    if(frame==85)
    {
        d.Options.intensity=0;
        d.Options.hints=false;
        Fight(2,false);
        r.need=100000;
    }
    if(frame==91)
    {
        Check(ui.combatCursor() && ui.hasCursor && !ui.aiming && ui.cursorFlare==0,TEXT("steady reticle with effects off"));
        Shot(TEXT("cursorPower"));
    }
    if(frame==99) Shot(TEXT("cursorEdge"));
    if(frame==103)
    {
        Check(ui.combatCursor() && ui.previous.X==size.X-1 && ui.previous.Y==1,TEXT("cursor reaches viewport edge"));
        StopQA();
    }
}
void Controls()
{
    if(frame==2)
    {
        d=FVoyage{}; ui=sail::UI{}; ui.seed=4641;
        Handle(Action::Start);
    }
    if(frame==12) SendTestKey(EKeys::W);
    if(frame==34)
    {
        Check(r.p.x>1 && FMath::Abs(r.p.y)<.1f,TEXT("controller movement"));
        SendTestKey(EKeys::SpaceBar);
        SendTestKey(EKeys::LeftMouseButton);
    }
    if(frame==42)
    {
        Check(Controller->IsInputKeyDown(EKeys::LeftMouseButton),TEXT("hold aim"));
        SendTestKey(EKeys::LeftMouseButton,false);
        SendTestKey(EKeys::SpaceBar,false);
        SendTestKey(EKeys::W,false);SendTestKey(EKeys::D);
    }
    if(frame==46) Check(r.casts==0 && r.p.x>6,TEXT("dash"));
    if(frame==92) SendTestKey(EKeys::D,false);
    if(frame==140) SendTestKey(EKeys::SpaceBar);
    if(frame==149) SendTestKey(EKeys::SpaceBar,false);
    if(frame==156)
    {
        Check(r.casts==0 && r.power.cooldown==0,TEXT("dash independent"));
        Shot(TEXT("controls"));
    }
    if(frame==166) SendTestKey(EKeys::RightMouseButton);
    if(frame==171) SendTestKey(EKeys::RightMouseButton,false);
    if(frame==179)
    {
        Check(r.casts==1 && r.power.cooldown>0,TEXT("mouse power"));
        SendTestKey(EKeys::Escape);
    }
    if(frame==188)Check(ui.page==Page::Pause,TEXT("controller escape"));
    if(frame==200) StopQA();
}
void Pending()
{
    if(PendingSave)
    {
        if(frame==1)
        {
            // A new isolated profile. Serialize twice so neither slot retains a previous trial.
            auto empty=MakeUnique<FVoyage>();
            d=*empty;ui=sail::UI{};ui.seed=5849;d.Options.french=1;
            d.Profile.mastery[0]=401;d.Profile.talents[0]=9;d.Profile.slain[0]=30;
            Handle(Action::Start);
            r.path=2;r.weapon=flight::Comet;r.armour=flight::Wings;
            r.xp=r.need;
            flight::Input use;
            use.cast=true;
            flight::step(r,use);
        }
        if(frame==7) Check(ui.page==Page::Draft && r.reward && r.power.ticks>0,TEXT("pending offer with active power"));
        if(frame==9) Key(EKeys::Escape);
        if(frame==14 || frame==17 || frame==20 || frame==23) Key(EKeys::Down);
        if(frame==26) Key(EKeys::Enter);
        if(frame==34)
        {
            Check(ui.page==Page::Home && !InFlight && d.Active && r.reward,TEXT("suspend draft"));
            Log(FString::Printf(TEXT("OFFER seed=%u tick=%d cards=%d,%d,%d power=%d cooldown=%.3f waiting=%d french=%d"),r.seed,r.tick,r.choice[0],r.choice[1],r.choice[2],int(r.power.ticks),r.power.cooldown,int(r.waiting),int(d.Options.french)));
            StopQA();
        }
        return;
    }
    if(frame==4)
    {
        Check(d.Profile.slain[0]==30 && d.Profile.mastery[0]==401 && r.talents==9 && r.weapon==flight::Comet &&
              r.armour==flight::Wings && r.path==2,TEXT("saved talents equipment bestiary path"));
        Check(d.Options.french==1 && r.waiting>0 && r.waiting+r.nEnemies==flight::waveSize(r),TEXT("saved language and roster"));
        Check(d.Active && r.reward && r.seed==5849 && r.casts==1 && r.power.ticks>0 && r.power.cooldown>0,TEXT("restored pending offer"));
        Log(FString::Printf(TEXT("OFFER seed=%u tick=%d cards=%d,%d,%d power=%d cooldown=%.3f waiting=%d french=%d"),r.seed,r.tick,r.choice[0],r.choice[1],r.choice[2],int(r.power.ticks),r.power.cooldown,int(r.waiting),int(d.Options.french)));
        Key(EKeys::Enter);
    }
    if(frame==13)
    {
        Check(ui.page==Page::Draft && InFlight && r.reward,TEXT("resume to draft"));
        Shot(TEXT("restored"));
    }
    if(frame==19) Key(EKeys::Two);
    if(frame==20)Key(EKeys::Enter);
    if(frame==26)
    {
        Check(ui.page==Page::Play && r.stack(r.choice[1])==1 && !r.reward,TEXT("accept restored card"));
        Key(EKeys::Escape);
    }
    if(frame==30 || frame==33 || frame==36 || frame==39 || frame==42) Key(EKeys::Down);
    if(frame==45) Key(EKeys::Enter);
    if(frame==51) {Check(ui.page==Page::Abandon && d.Active,TEXT("abandon confirmation"));Key(EKeys::Right);}
    if(frame==56) Key(EKeys::Enter);
    if(frame==65)
    {
        Check(ui.page==Page::Dead && !d.Active && d.Profile.runs==1 && d.Profile.goals==1,TEXT("end once"));
        StopQA();
    }
}
void Display()
{
    auto& opt=d.Options;
    if(frame==1)
    {
        ui.page=Page::Options;
        auto old=MakeUnique<FVoyage>();
        old->Version=1;old->Serial=3;old->Options.master=217;old->Options.resolution=2;
        old->Profile.coins=41;old->Options.music=23;old->Options.effects=77;
        flight::start(old->Run,old->Profile,2047,0);old->Active=1;
        old->Checksum=old->Hash();
        old->Profile.coins++;
        Check(!old->Decode(),TEXT("legacy bad CRC rejected"));
        old->Profile.coins--;
        Check(old->Decode() && old->Version==FVoyage::CurrentVersion && old->Profile.coins==41 && old->Options.master==100 &&
            old->Options.music==23 && old->Options.effects==77 && old->Options.resolution==2 &&
            old->Active && old->Run.seed==2047,TEXT("legacy settings and run migrated"));
        old->Version=2;old->Options.master=63;old->Run.casts=9;
        old->Run.power.ticks=999;old->Run.perks[25]=1;old->Checksum=old->Hash();
        Check(old->Decode() && old->Run.power.ticks==0 && old->Run.power.cooldown==0 &&
            old->Options.master==63 && old->Run.casts==9 && old->Run.perks[25] && old->Run.seed==2047,
            TEXT("v2 suspended run, progression and volume migrated"));
        old->Version=3;old->Options.french=192;old->Run.power.ticks=34;
        old->Run.waveTime=16;old->Run.waiting=0;old->Run.nEnemies=1;
        old->Run.enemies[0].hp=old->Run.enemies[0].maxHp=4;old->Checksum=old->Hash();
        Check(old->Decode() && !old->Options.french && old->Run.power.ticks==34 && old->Run.nEnemies==1 &&
            old->Run.waiting>0 && old->Run.waiting<flight::waveSize(old->Run) && old->Options.master==63,
            TEXT("v3 active power, living enemy, remaining spawns and English default"));
        TArray<uint8> legacy;
        legacy.SetNumZeroed(FVoyage::LegacySize);
        uint8* raw=legacy.GetData();
        old->Version=4;old->Options.french=1;old->Run.reward=true;old->Run.choice[2]=45;
        FMemory::Memcpy(raw,old.Get(),16);
        FMemory::Memcpy(raw+16,&old->Profile,144);
        FMemory::Memcpy(raw+160,&old->Options,252);
        FMemory::Memcpy(raw+412,&old->Run,56196);
        FMemory::Memcpy(raw+56608,&old->Active,4);
        const uint32 crc=FCrc::MemCrc32(raw,56616);
        FMemory::Memcpy(raw+56616,&crc,4);
        auto imported=MakeUnique<FVoyage>();
        // Decode still upgrades an in-memory v4 snapshot. Carnet6 deliberately
        // accepts only v21+ files via ReadBytes (v20 has a separate importer).
        Check(!imported->ReadBytes(legacy),TEXT("Pre-Carnet binary layout refused"));
        *imported=*old;imported->Checksum=imported->Hash();
        Check(imported->Decode()&&imported->Options.french&&imported->Options.master==63&&imported->Run.reward&&
            imported->Run.choice[2]==45&&imported->Run.power.ticks==34&&imported->Profile.coins==41&&
            imported->Run.waiting==old->Run.waiting&&!imported->Run.path&&!imported->Profile.mastery[0],TEXT("v4 in-memory upgrade preserves pending draft and power"));
        raw[900]^=1;
        Check(!imported->ReadBytes(legacy),TEXT("damaged v4 bytes rejected"));
        TArray<uint8> current;
        for(int mode=0;mode<=3;++mode){
            imported->Options.displayMode=uint8(mode);
            imported->Checksum=imported->Hash();current.Reset();
            current.Append(reinterpret_cast<const uint8*>(imported.Get()),sizeof(FVoyage));
            auto roundTrip=MakeUnique<FVoyage>();
            const bool loaded=roundTrip->ReadBytes(current);
            Check(mode<3?loaded&&roundTrip->Options.displayMode==mode&&roundTrip->Run.choice[2]==45:
                !loaded,TEXT("Display preference validated from current save"));
            current[900]^=1;
            Check(!roundTrip->ReadBytes(current),TEXT("Current file with damaged bytes rejected"));
        }
        Check(FOrchestre::OutputSample(-13000,0)==0 && FOrchestre::OutputSample(13000,0)==0 &&
            FOrchestre::OutputSample(-13000,.5f)==-6500 && FOrchestre::OutputSample(13000,1)==13000,TEXT("master stereo scaling"));
    }
    if(frame>=9 && frame<=18) Key(EKeys::Left);
    if(frame==54)
    {
        Check(opt.master==0 && opt.music==65 && opt.effects==80 && Music.MasterGain==0,TEXT("mute all"));
        Shot(TEXT("masterZero"));
    }
    if(frame>=60 && frame<67) Key(EKeys::Right);
    if(frame==101) Check(opt.master==70 && FMath::IsNearlyEqual(Music.MasterGain,.7f),TEXT("unmute"));
    if(frame==102) Key(EKeys::E);
    if(frame==103) Key(EKeys::Down);
    auto inspect=[&](int preset,int mode)
    {
        auto* var=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
        float pct=var?var->GetFloat():0;
        int y=ui.output.Y;
        auto actual=GEngine->GameViewport->Viewport->GetWindowMode();
        int target=preset==sail::NativeSize?y:sail::RenderSizes[preset].Y;
        Log(FString::Printf(TEXT("VIDEO preset=%d mode=%d engine=%d output=%dx%d render=%.2f%% target=%d"),
            opt.resolution,mode,int(actual),ui.output.X,y,pct,target));
        Check(y>0 && opt.resolution==preset && opt.displayMode==mode &&
            actual==(mode==1?EWindowMode::Windowed:mode==2?EWindowMode::Fullscreen:EWindowMode::WindowedFullscreen) &&
            FMath::IsNearlyEqual(pct,FMath::Clamp(100.f*target/y,25.f,200.f),.01f),TEXT("display mode and scale"));
    };
    if(frame==115) inspect(4,0);
    if(frame==120 || frame==138 || frame==155 || frame==173) Key(EKeys::Right);
    if(frame==133) inspect(0,false);
    if(frame==149) inspect(1,false);
    if(frame==168) inspect(2,false);
    if(frame==190) {inspect(3,false);Shot(TEXT("display4K"));}
    if(frame==200 || frame==202) Key(EKeys::Right);
    if(frame==208) Key(EKeys::Up);
    if(frame==212 || frame==235 || frame==258 || frame==280) Key(EKeys::Right);
    if(frame==230) {inspect(0,true);Check(ui.output==FIntPoint(1280,720),TEXT("real window 720p"));Key(EKeys::Down);}
    if(frame==250) {inspect(1,true);Check(ui.output.X>1280,TEXT("real window resized"));Shot(TEXT("displayWindow"));}
    if(frame==273) inspect(2,true);
    if(frame==294) {inspect(3,true);Key(EKeys::Up);}
    if(frame==299) Key(EKeys::Right);
    if(frame==311) {inspect(3,2);Key(EKeys::Right);}
    if(frame==315) Key(EKeys::Down);
    if(frame>=318 && frame<338) Key(EKeys::Right);
    if(frame==20||frame==68||frame==121||frame==139||frame==156||frame==174||frame==213||frame==236||frame==259||frame==281||frame==300||frame==312||frame==338||frame==352)Key(EKeys::F5);
    if(frame==351) {inspect(3,false);Key(EKeys::Right);}
    if(frame==366) {inspect(4,false);Key(EKeys::Escape);}
    if(frame==378) {Check(ui.page==Page::Home,TEXT("returned after resizes"));StopQA();}
}
#include "MenuTour.inl"
void Test()
{
    if(FParse::Param(FCommandLine::Get(),TEXT("MenuTour"))){MenuTour();return;}
    if(frame==1) Check(Stage.loaded==int(FWindStage::Count) && Music.Files==FOrchestre::FileCount,TEXT("all assets"));
    if(DisplayTest){Display();return;}
    if(PendingSave || PendingLoad){Pending();return;}
    if(Marathon)
    {
        if(frame==1)
        {
            if(auto* cap=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))) cap->Set(0.f,ECVF_SetByCode);
            auto fresh=MakeUnique<FVoyage>();
            d=*fresh;ui=sail::UI{};ui.seed=16801;
            Handle(Action::Start);
        }
        if(r.reward){ui.index=r.level%3;Handle(Action::Choose);}
        if(frame%3000==0 || r.seconds>=1800 || r.dead)
        {
            auto mem=FPlatformMemory::GetStats();
            Log(FString::Printf(TEXT("SOAK frame=%d sec=%d wave=%d level=%d kills=%d bosses=%d memory=%llu"),
                frame,r.seconds,r.wave,r.level,r.kills,r.bosses,uint64(mem.UsedPhysical>>20)));
            Check(flight::valid(r) && !r.dead,TEXT("state"));
        }
        if(frame==1800 || frame==12000)Shot(frame==1800?TEXT("natural"):TEXT("late"));
        if(r.seconds>=1800 || frame>=21000 || r.dead)
        {
            Check(r.seconds>=1800 && r.bosses>=5 && r.regions==31,TEXT("thirty simulated minutes"));
            StopQA();
        }
        return;
    }
    if(LegendTest){Legends();return;}
    if(CursorTest){CursorControls();return;}
    if(SilenceTest){SilenceControls();return;}
    if(WaveTest){WaveControls();return;}
    if(PowerTest){PowerControls();return;}
    if(KeyTest){Controls();return;}
    if(Benchmark){LoadTest();return;}
    if(Gallery){Tour();return;}
    if(Verify){Journey();return;}
    if(frame==5 && d.Serial && d.Profile.runs>0)
        Check(d.Active && d.Profile.meta[0] && ui.pendingPrefs.options.master==90 && ui.pendingPrefs.options.music==55 && ui.pendingPrefs.options.key(0)==EKeys::Z,TEXT("persistence"));
    if(frame==125) Shot(TEXT("home"));
    if(frame==137) ui.page=Page::Pilots;
    if(frame==193) Shot(TEXT("pilots"));
    if(frame==200) ui.page=Page::Workshop;
    if(frame==236) Shot(TEXT("workshop"));
    if(frame==240) ui.page=Page::Options;
    if(frame==280) Shot(TEXT("options"));
    if(frame==290) {ui.seed=4627;Handle(d.Active?Action::Resume:Action::Start);}
    if(frame==385) Shot(TEXT("flight"));
    if(frame==397) ui.page=Page::Pause;
    if(frame==430) Shot(TEXT("pause"));
    if(frame==440) ui.page=Page::Guide;
    if(frame==474) Shot(TEXT("guide"));
    if(frame==480) ui.page=Page::Log;
    if(frame==513) Shot(TEXT("log"));
    if(frame==520) {Handle(Action::Suspend);InFlight=true;ui.page=Page::Draft;r.choice[0]=1;r.choice[1]=14;r.choice[2]=29;}
    if(frame==561) Shot(TEXT("draft"));
    if(frame==571) { InFlight=false;StopQA(); }
}
