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
// -SkyTest -ActReel -CrossingTour. Same starting point, hero, seed, clock,
// camera and controls for the historic reference and the three layouts.
void CrossingTour(){
    if(frame==10){ui.lobby.study=flight::RandomCrossing;Shot(TEXT("selector"));}
    if(frame==13)Key(EKeys::Two);
    if(frame==16)Key(EKeys::Three);
    if(frame==19)Check(ui.lobby.study==flight::RandomCrossing,TEXT("No manual terrain override"));
    const int index=frame-25;
    if(index<0)return;
    if(index>=4*180){
        const int shot=index-4*180,who=shot/30;
        if(who>=4){StopQA();return;}
        InFlight=false;ui.page=Page::Armory;ui.atelierEntry=0;
        ui.vaultTab=who==3?1:2;ui.trader=who%3;ui.shopPos=5;ui.smithOp=0;
        if(shot%30==0)ui.lastLine.Reset();
        if(shot%30==6||shot%30==19||shot%30==27)
            Shot(*FString::Printf(TEXT("vendor%d-%02d"),who,shot%30));
        return;
    }
    const int sample=index/180,tick=index%180;
    if(!tick){
        flight::start(r,{},2,7);flight::beginAct(r,0,sample);
        r.act.patrol=60;ui.actChart=false;
        InFlight=true;ui.page=Page::Play;ui.quality=2;d.Options.shake=0;
        Stage.Focus=FVector2D(r.p.x,r.p.y);
        Check(flight::crossing(r.act)==sample,TEXT("Terrain selected"));
    }
    if(tick==110){
        const flight::V point{-139,12};
        r.p=flight::constrainRoom(r,point,.4f);r.velocity={};
        Stage.Focus=FVector2D(r.p.x,r.p.y);
    }
    if(tick==112&&sample){
        ui.trialPanel=true;
        for(int k=0;k<5;++k)Check(r.survey.factor[k]==flight::ExpeditionFactors[k],TEXT("Act I default"));
    }
    if(tick==120&&sample)Shot(*FString::Printf(TEXT("settings%d"),sample));
    if(tick==131)ui.trialPanel=false;
    if(tick==153)ui.actChart=true;
    if(tick==169)ui.actChart=false;
    if(tick==89||tick==144||tick==161||tick==174)
        Shot(*FString::Printf(TEXT("map%d-%03d"),sample,tick));
    if(tick<108&&tick%2==0&&FParse::Param(FCommandLine::Get(),TEXT("CrossingVideo")))
        Shot(*FString::Printf(TEXT("walk%d-%03d"),sample,tick/2));
}
void ActReel(){
    if(FParse::Param(FCommandLine::Get(),TEXT("CrossingTour"))){CrossingTour();return;}
    if(frame==25){
        views=FParse::Param(FCommandLine::Get(),TEXT("VistaStudy"));
        flight::start(r,{},603711,Stage.closeup?8:views?6:5);
        flight::beginAct(r);
        r.p={flight::land(r.act).sites[1].p.x-14,flight::land(r.act).sites[1].p.y-4};
        if(Stage.closeup){r.p=flight::land(r.act).sites[1].p;r.act.started=r.act.done=2;}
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
        Check(Music.Files==FOrchestre::FileCount&&Music.loadedThemes==FActMusic::Tracks&&
            Music.loadedSurges==FActMusic::Finale&&Music.Files+Music.loadedThemes+Music.loadedSurges==310,
            TEXT("All 310 PCM loaded including regional themes and combat stems"));
        Check(Music.recording.Num()==8*32000*4&&FFileHelper::SaveArrayToFile(Music.recording,*(Book.Folder/TEXT("scene.pcm"))),TEXT("Reel audio"));
    }
    // Exercise the shipping mixer separately from the unmodified traversal.
    // Recorded offline, three simultaneous heroes and a burst of 12 kills.
    if(frame==508&&FParse::Param(FCommandLine::Get(),TEXT("MeasureRun"))){
        // Same class, two seats. Test both orders before mixing, then an
        // already audible partner four ticks ahead. No samples are consumed.
        bool foreground=true;
        const auto savedPilot=r.pilot;
        for(int hero=0;hero<9;++hero)for(int order=0;order<3;++order){
            FOrchestre test;
            test.capture=true;test.Files=FOrchestre::FileCount;
            r.pilot=hero;
            flight::Fx mine{flight::Fire,r.p,{},{},float(hero)};
            mine.owner=1;
            auto ally=mine;ally.p.y+=6;ally.owner=0;
            test.Effect(order==0?mine:ally,r,1);
            if(test.Voices.Num()!=1){foreground=false;continue;}
            if(order==2){
                test.Voices[0].cursor=1;
                test.Cool[89+hero]-=4*flight::Dt;
            }
            test.Effect(order==0?ally:mine,r,1);
            test.Effect(mine,r,1);
            foreground&=test.Voices.Num()==(order==2?2:1)&&test.Voices.Last().pan==0
                &&test.Voices.Last().id==89+hero&&test.Voices.Last().gain>.2f;
            test.Fire(86);
            foreground&=test.Voices.Last().id==86;
        }
        r.pilot=savedPilot;
        Check(foreground,TEXT("Nine local attacks, both orders, audible partner, repeats and alarm"));
        // Verify the actual Fire/Effect path, including shared budgets and
        // the IDs a guest receives after the boss has already been removed.
        bool distinct=true;
        TSet<int> heard;
        auto expectVoice=[&](int cue,int sample,int kind=-1,int marker=0,int variant=0){
            FOrchestre test;
            test.capture=true;test.Files=FOrchestre::FileCount;
            if(kind<0)test.Fire(cue);
            else{
                flight::Fx event{kind,r.p,{},{float(marker),0},1};
                event.attack=variant;
                test.Effect(event,r);
            }
            if(test.Voices.Num()!=1||test.Voices[0].sample!=sample||Music.Samples[sample].Num()<4)
                distinct=false;
            else heard.Add(sample);
        };
        for(int i=0;i<15;++i){
            expectVoice(sillage::bestiary::warning(i,0),225+i);
            expectVoice(0,240+i,flight::Kill,i+1);
        }
        for(int i=0;i<8;++i){
            expectVoice(sillage::bestiary::warning(0,i+1),53+i);
            expectVoice(0,61+i,flight::Kill,26+i);
        }
        constexpr int bossTypes[]={15,16,17,18,20,16,16,17,17,18,18,19,21,22,23,24};
        for(int i=0;i<16;++i){
            const int variant=i>=5&&i<=10?1+(i-5)%2:0;
            const int cue=sillage::bestiary::warning(bossTypes[i],variant?8+variant:0);
            expectVoice(cue,i<4?190+i:i==4?217:250+i);
            expectVoice(0,266+i,flight::Major,bossTypes[i]+1,variant);
        }
        expectVoice(187,187);
        Check(distinct&&heard.Num()==79,TEXT("Bestiary 79 distinct calls, falls and phase change"));
        expectVoice(45,216);
        expectVoice(0,215,flight::Pulse,15);
        Check(distinct,TEXT("Heavy steps and area pulses retain their shared sounds"));
        // Foot contacts are redirected to the accent bank, not the legacy IDs.
        heard.Reset();
        expectVoice(36,219);expectVoice(37,220);expectVoice(38,221);expectVoice(116,222);
        expectVoice(35,218);expectVoice(46,223);expectVoice(82,224);expectVoice(45,216);
        expectVoice(0,43,flight::FrostBreak);
        expectVoice(0,50,flight::SteamBurst);
        expectVoice(0,51,flight::StarPrison);
        expectVoice(0,52,flight::SoulFire);
        expectVoice(0,213,flight::Alarm);
        expectVoice(48,48);
        Check(distinct&&heard.Num()==14,TEXT("Eight foot contacts, frost, three fusions, warning and guardian entrance"));
        // Check actual sample selection, not just logical voice IDs.
        bool feedback=true;
        auto checkSound=[&](flight::Fx fx,int first,int count=1){
            FOrchestre test;
            test.capture=true;test.Files=FOrchestre::FileCount;
            test.Effect(fx,r);
            if(test.Voices.Num()!=1){feedback=false;return;}
            const int sample=test.Voices[0].sample;
            feedback&=sample>=first&&sample<first+count&&Music.Samples[sample].Num()>=4;
        };
        checkSound({flight::Impact,r.p},282);
        checkSound({flight::Critical,r.p},163,4);
        checkSound({flight::Hurt,r.p,{0,4},{},4},283);
        flight::Fx broken{flight::Hurt,r.p,{0,4},{},4};
        broken.broken=true;
        checkSound(broken,284);
        checkSound({flight::Hurt,r.p,{4,0},{},4},175,4);
        checkSound({flight::Heal,r.p,{},{},4},183,4);
        checkSound({flight::Dash,r.p},285);
        checkSound({flight::ShardGain,r.p,r.p,{},1},171,4);
        checkSound({flight::FrostBreak,r.p},43);
        checkSound({flight::PetStrike,r.p},155,4);
        checkSound({flight::Heal,r.p,{},{0,-11},4},188);
        checkSound({flight::Alarm,r.p,{},{},30},214);
        Check(feedback,TEXT("Revival and reinforcements keep their dedicated sounds"));
        FOrchestre guard;
        guard.capture=true;guard.Files=FOrchestre::FileCount;
        guard.Fire(47);
        feedback&=guard.Voices.Num()==1&&guard.Voices.Last().sample>=179&&guard.Voices.Last().sample<183;
        guard.Effect({flight::Critical,r.p},r);
        guard.Effect({flight::Hurt,r.p,{0,4},{},4},r);
        feedback&=guard.Voices.Num()==3&&guard.Voices.Last().sample==283;
        guard.Voices.Reset();
        broken.b={2,2};
        guard.Effect(broken,r);
        feedback&=guard.Voices.Num()==2&&guard.Voices[0].sample==284&&
            guard.Voices[1].sample>=175&&guard.Voices[1].sample<179;
        Check(feedback,TEXT("Eight combat sounds, shield overlap, pets, frost, rest and weapon preparation"));
        checkSound({flight::PetEnd,r.p},290);
        checkSound({flight::BoneBurst,r.p},290);
        checkSound({flight::BoneBurst,r.p,{},{2,1}},211);
        checkSound({flight::Kill,r.p},159,4);
        checkSound({flight::Pulse,r.p,{},{15,0}},215);
        checkSound({flight::Pulse,r.p},167,4);
        checkSound({flight::Spark,r.p},287);
        checkSound({flight::Chain,r.p},288);
        checkSound({flight::Secret,r.p,{},{},11},212);
        checkSound({flight::Secret,r.p,{},{},3},289);
        Check(feedback,TEXT("Summons, magic, glade and discovery preserve neighbouring sounds"));
        FOrchestre nearest;
        nearest.capture=true;nearest.Files=FOrchestre::FileCount;
        nearest.Fire(flight::Spark,1,.3f);
        nearest.Fire(flight::Chain,1,.6f);
        feedback&=nearest.Voices.Num()==1&&nearest.Voices[0].sample==288;
        nearest.Fire(flight::Pulse);
        feedback&=nearest.Voices.Num()==1&&nearest.Voices[0].sample>=167&&nearest.Voices[0].sample<171;
        nearest.Fire(85,1,.3f);
        nearest.Fire(FOrchestre::FoeFall,1,.6f);
        feedback&=nearest.Voices.Num()==2&&nearest.Voices.Last().sample==FOrchestre::FoeFall;
        nearest.Fire(85);
        feedback&=nearest.Voices.Num()==2&&nearest.Voices.Last().sample==290;
        Check(feedback,TEXT("Nearest magic and summon replace only unmixed voices"));
        Music.recordTick=0;Music.recording.Reset();Music.Voices.Reset();
        int peakVoices=0;
        auto mixOptions=d.Options;
        for(int tick=0;tick<360;++tick){
            auto sound=[&](int kind,float distance,float value,float flag=0.f){
                Music.Effect({kind,{r.p.x,r.p.y+distance},{},{0,flag},value},r);
            };
            if(tick%16==0)sound(flight::Fire,0,5);
            if(tick%19==0)sound(flight::Fire,-7,2);
            if(tick%24==0)sound(flight::Fire,5,0);
            if(tick%9==0)sound(flight::Impact,4,9);
            if(tick%47==0)for(int n=0;n<12;++n)sound(flight::Kill,14.f-n,1);
            if(tick==104)sound(flight::Alarm,3,30);
            if(tick==136)sound(flight::ShardGain,0,8);
            if(tick==204)sound(flight::Heal,-2,22,-11);
            if(tick==279)Music.Fire(187);
            if(tick==353)mixOptions.master=0;
            peakVoices=FMath::Max(peakVoices,Music.Voices.Num());
            Music.Step(r,mixOptions,true,false,flight::Dt);
        }
        bool muted=Music.recording.Num()==6*32000*4;
        for(int i=Music.recording.Num()-3200;muted&&i<Music.recording.Num();++i)
            muted=Music.recording[i]==0;
        Check(peakVoices>2&&peakVoices<=26&&muted&&
            FFileHelper::SaveArrayToFile(Music.recording,*(Book.Folder/TEXT("party.pcm"))),TEXT("Mix stress and master mute"));
        auto sketch=MakeUnique<flight::Run>();
        flight::start(*sketch,{},603711,5);flight::beginAct(*sketch);
        sketch->p=flight::land(sketch->act).sites[1].p;
        Music.recording.Reset();Music.recordTick=0;
        mixOptions.master=84;mixOptions.effects=0;mixOptions.music=65;
        // The stress take can end in a crowd. Let the real 2.1 s hold and
        // its release decay before starting the separate nine-second take.
        // Keep both the tail and the independent calm / surge / calm gates.
        const float reelStart6=Music.fenLevel[2],reelHold6=Music.releaseHold;
        float reelTail6=0;
        sketch->nEnemies=0;
        for(int reelGap6=0;reelGap6<240;++reelGap6){
            Music.Step(*sketch,mixOptions,true,false,flight::Dt);
            if(reelGap6==119)reelTail6=Music.fenLevel[2];
        }
        Log(FString::Printf(TEXT("SCORE_RELEASE initial=%.6f hold=%.6f t2=%.6f t4=%.6f"),
            reelStart6,reelHold6,reelTail6,Music.fenLevel[2]));
        Check(Music.releaseHold==0&&Music.fenLevel[2]<.02f,TEXT("Stress tail releases in four seconds"));
        Music.recording.Reset();Music.recordTick=0;
        bool calm=false,surgeHeard=false;
        for(int beatTick=0;beatTick<540;++beatTick){
            sketch->nEnemies=beatTick>=120&&beatTick<300?9:0;
            for(int n=0;n<sketch->nEnemies;++n)sketch->enemies[n].p=sketch->p;
            Music.Step(*sketch,mixOptions,true,false,flight::Dt);
            if(beatTick==119||beatTick==281||beatTick==539)
                Log(FString::Printf(TEXT("SCORE_STEP tick=%d layer=%.6f bytes=%d"),
                    beatTick,Music.fenLevel[2],Music.recording.Num()));
            if(beatTick==119)calm=Music.fenLevel[2]<.02f;
            if(beatTick==281)surgeHeard=Music.fenLevel[2]>.72f;
        }
        Check(calm&&surgeHeard&&Music.fenLevel[2]<.02f&&Music.recording.Num()==9*32000*4&&
            FFileHelper::SaveArrayToFile(Music.recording,*(Book.Folder/TEXT("score.pcm"))),TEXT("Calm, nine enemies and release"));
        // Selection after all indirection, including the old combat cue slots.
        FOrchestre menu;
        menu.capture=true;menu.Files=FOrchestre::FileCount;
        bool places=Music.Samples[24].Num()==17*32000*4&&Music.Samples[79].Num()==8*32000*4&&
            Music.Samples[80].Num()==9*32000*4;
        for(int cue:{69,39,40,41,42,70,71,72,73,75,76,77,78,16,17,18,44,49,19,13}){
            menu.Voices.Reset();menu.Fire(cue);
            places&=menu.Voices.Num()==1&&menu.Voices[0].sample==cue&&Music.Samples[cue].Num()>=4;
        }
        // Cross all three loop seams and the menu score boundary in one block.
        Music.Voices.Reset();Music.recording.Reset();Music.recordTick=0;
        Music.Beat=Music.Samples[20].Num()/4-13;
        Music.windCursor=17*32000-8;
        Music.fenCursor[0]=8*32000-9;Music.fenCursor[1]=9*32000-10;
        Music.fenLevel[0]=.28f;Music.fenLevel[1]=.18f;
        mixOptions.music=0;mixOptions.effects=75;
        Music.Step(*sketch,mixOptions,false,false,flight::Dt);
        places&=Music.windCursor==525&&Music.fenCursor[0]==524&&Music.fenCursor[1]==523;
        for(int tick=1;tick<240;++tick){
            if(tick==24)Music.Fire(16);
            if(tick==43)Music.Fire(17);
            if(tick==79)Music.Fire(18);
            if(tick==106)Music.Fire(44);
            if(tick==172)Music.Fire(75);
            if(tick==226)mixOptions.effects=0;
            Music.Step(*sketch,mixOptions,false,false,flight::Dt);
        }
        places&=Music.recording.Num()==4*32000*4;
        for(int k=Music.recording.Num()-3200;places&&k<Music.recording.Num();++k)places&=Music.recording[k]==0;
        Check(places&&FFileHelper::SaveArrayToFile(Music.recording,*(Book.Folder/TEXT("places.pcm"))),
            TEXT("24 ambience and menu routes, independent loop wraps and effects mute"));
        // Moving during a draft must silence footfalls without cutting a warning.
        Music.recording.Reset();Music.recordTick=0;Music.Voices.Reset();
        mixOptions.effects=75;
        bool stepsOk=true;
        constexpr int steps[]={36,37,38,116,35,46,82,45};
        for(int tick=0;tick<360;++tick){
            if(tick<144&&tick%18==0)Music.Fire(steps[tick/18]);
            if(tick==144){Music.Fire(36);Music.Fire(11);}
            if(tick==172)Music.Fire(50);
            if(tick==204)Music.Fire(51);
            if(tick==236)Music.Fire(52);
            if(tick==268)Music.Fire(86);
            if(tick==300)Music.Fire(188);
            Music.Step(*sketch,mixOptions,false,tick>=144&&tick<160,flight::Dt);
            if(tick==144){
                bool warning=false;
                for(const auto& v:Music.Voices){
                    stepsOk&=!FOrchestre::Footfall(v.id);
                    warning|=v.sample==213;
                }
                stepsOk&=warning;
            }
        }
        Check(stepsOk&&Music.recording.Num()==6*32000*4&&
            FFileHelper::SaveArrayToFile(Music.recording,*(Book.Folder/TEXT("contacts.pcm"))),
            TEXT("Footsteps mute during draft, alarm survives"));
        Music.recording.Reset();Music.recordTick=0;Music.Voices.Reset();
        for(int tick=0;tick<420;++tick){
            if(tick==0)Music.Fire(47);
            if(tick==26)Music.Effect({flight::PetStrike,sketch->p},*sketch);
            if(tick==53)Music.Effect({flight::PetEnd,sketch->p},*sketch);
            if(tick==89)Music.Effect({flight::Pulse,sketch->p,{},{15,0}},*sketch);
            if(tick==159)Music.Effect({flight::Spark,sketch->p},*sketch);
            if(tick==182)Music.Effect({flight::Chain,sketch->p},*sketch);
            if(tick==222)Music.Effect({flight::Secret,sketch->p,{},{},11},*sketch);
            if(tick==310)Music.Effect({flight::Secret,sketch->p,{},{},3},*sketch);
            Music.Step(*sketch,mixOptions,false,false,flight::Dt);
        }
        Check(Music.recording.Num()==7*32000*4&&
            FFileHelper::SaveArrayToFile(Music.recording,*(Book.Folder/TEXT("echoes.pcm"))),
            TEXT("Eight echoes in the stereo mixer"));
        // Exercise the actual PCM cursors. No live profile, networking or device.
        if(FParse::Param(FCommandLine::Get(),TEXT("ScoreStudy"))){
            sketch->act.done|=8;sketch->act.next[3]=0;
            mixOptions.master=84;mixOptions.music=31;mixOptions.effects=85;
            bool musicOK=Music.loadedThemes==FActMusic::Tracks&&Music.loadedSurges==FActMusic::Finale;
            for(int site=0;musicOK&&site<FActMusic::Finale;++site){
                sketch->p=flight::land(sketch->act).sites[site].p;
                sketch->nEnemies=0;
                Music.score=FActMusic{};
                Music.score.cursor[site]=Music.themes[site].Num()/4-32;
                Music.recordTick=0;Music.recording.Reset();
                Music.fenLevel[2]=.8f;
                Music.Step(*sketch,mixOptions,true,false,flight::Dt);
                musicOK&=Music.score.site==site&&Music.score.cursor[site]==501;
            }
            Check(musicOK,TEXT("Nine location loops cross the seam with combat accompaniment"));
            // Fixed ten-second scenes for matched comparisons of two banks.
            Music.recordTick=0;Music.recording.Reset();Music.Voices.Reset();
            Music.score=FActMusic{};Music.Beat=0;Music.windCursor=0;
            Music.fenLevel[0]=Music.fenLevel[1]=Music.fenLevel[2]=0;
            Music.releaseHold=0;Music.wildlifeDelay=3;
            for(int k=0;k<4;++k)Music.Weights[k]=k==0?1.f:0.f;
            sketch->p=flight::land(sketch->act).sites[0].p;
            for(int t=0;t<2400;++t){
                if(t==86||t==142)Music.Fire(16);
                if(t==198)Music.Fire(17);
                if(t==380)Music.Fire(44);
                if(t>=600&&t<1200&&t%24==0)Music.Fire(t<900?36:116);
                if(t==742)Music.Fire(39);
                if(t==929)Music.Effect({flight::Secret,sketch->p,{},{},11},*sketch);
                if(t==1200)sketch->p=flight::land(sketch->act).sites[1].p;
                if(t==1290){
                    sketch->nEnemies=9;
                    for(int j=0;j<9;++j){
                        sketch->enemies[j].type=0;
                        sketch->enemies[j].p=sketch->p;
                    }
                }
                if(t>=1290&&t<1700){
                    if(t%39==0)Music.Effect({flight::Fire,sketch->p,{},{},4},*sketch);
                    if(t%39==9)Music.Effect({flight::Impact,sketch->p},*sketch);
                    if(t%97==0)Music.Fire(35);
                    if(t==1400)Music.Fire(11);
                    if(t==1510)Music.Fire(50);
                    if(t==1620)Music.Fire(52);
                }
                if(t==1700)sketch->nEnemies=0;
                if(t==1800){
                    sketch->p=flight::land(sketch->act).sites[4].p;
                    sketch->nEnemies=1;sketch->enemies[0].type=20;
                    sketch->enemies[0].phase=1;sketch->enemies[0].p=sketch->p;
                }
                if(t==2010){sketch->nEnemies=0;Music.Fire(49);}
                Music.Step(*sketch,mixOptions,t>=600&&t<2010,false,flight::Dt,t>=2010);
                if(t==690)musicOK&=Music.score.site==0;
                if(t==1410)musicOK&=Music.score.site==1&&Music.fenLevel[2]>.72f;
                if(t==1930)musicOK&=Music.score.site==4&&Music.DarkLevel>.99f;
                if(t==2010)musicOK&=Music.score.cursor[FActMusic::Finale]==533;
            }
            Check(musicOK&&Music.DarkLevel==0&&Music.score.cursor[FActMusic::Finale]==6*32000&&
                Music.recording.Num()==40*32000*4&&
                FFileHelper::SaveArrayToFile(Music.recording,*(Book.Folder/TEXT("journey.pcm"))),
                TEXT("Menu, traversal, horde, second phase and one-shot victory"));
        }
    }
    if(frame==510){
        Check(ui.page==Page::Play&&r.act.started&&(Stage.closeup||flight::valid(r)),TEXT("Act I reel"));
        if(Stage.closeup)Check(Stage.hostile.samples>150&&Stage.allied.samples>150&&
            Stage.hostile.peak<.001&&Stage.allied.peak<.001,TEXT("Foot contact under 1 mm/s"));
        StopQA();
    }
}
// Fixed-menu clicks are in the centered 1600 x 900 HUD artboard. The
// minimap is pinned to the viewport and uses viewport coordinates instead.
FVector2D TourPoint(double x,double y)const{
    const double unit=FMath::Min(ui.output.X/1600.,ui.output.Y/900.);
    return FVector2D(ui.output.X*.5+(x-800.)*unit,ui.output.Y*.5+(y-450.)*unit);
}
TUniquePtr<FVoyage> beforeArmoryTour;
void ArmoryTour(int tick){
    auto press=[&](double x,double y){
        ui.mouse=TourPoint(x,y);
        Key(EKeys::LeftMouseButton);
    };
    constexpr int dawn=1|flight::schoolBits(0,1);
    constexpr int dusk=1|flight::schoolBits(0,2);
    auto& bag=d.collection.rack;
    if(tick==0){
        beforeArmoryTour=MakeUnique<FVoyage>(d);
        InFlight=false;ui.page=Page::Home;ui.noticeUntil=0;ui.pilot=d.Pilot=8;
        d.Profile={};d.Profile.pilots=511;d.Profile.mastery[8]=6000;d.Profile.coins=50;
        d.Profile.goals=1;d.collection={};
        flight::start(r,d.Profile,170017,8);flight::beginAct(r);
        d.Active=1;d.otherActive=0;d.soloGranted=0;
        d.Profile.talents[8]=dawn;
        bag.pages=2;
        bag.deposit(0,uint16(1|(3<<6)));bag.move(0,160);
        bag.deposit(1,uint16(2|(3<<6)));
        bag.deposit(2,uint16(3|(7<<6)|(1<<4)));bag.move(1,16);
        bag.deposit(3,uint16(1|(3<<6)));bag.prepare();bag.last=0;
        ui.collection=d.collection;ui.builds=Book.Builds={};
        Check(QA&&Book.Folder.EndsWith(TEXT("ActTour"))&&Save(),TEXT("Armory isolated suspended run"));
    }
    if(tick==2)press(321,654);
    if(tick==5){
        Check(ui.page==Page::Achievements&&d.Profile.goals==1,TEXT("Achievements under talents"));
        Shot(TEXT("achievements"));
    }
    if(tick==6)Key(EKeys::Escape);
    if(tick==8){Check(ui.page==Page::Home,TEXT("Achievements return home"));Key(EKeys::T);}
    if(tick==10){Check(ui.page==Page::Tree&&ui.treeHero==8,TEXT("Home talents for selected hero"));press(514,834);}
    if(tick==12){Check(ui.builds.mask[8][0]==dawn,TEXT("Stored Dawn preset"));Key(EKeys::R);}
    if(tick==14){Check(!d.Profile.talents[8],TEXT("Free reset before second preset"));press(930,321);}
    if(tick==16)Key(EKeys::Enter);
    if(tick==18){Check(d.Profile.talents[8]==dusk,TEXT("Dusk learned independently"));press(783,834);}
    if(tick==20){
        auto disk=MakeUnique<FLedger>();
        Check(disk->Open(true)&&disk->Builds.mask[8][0]==dawn&&disk->Builds.mask[8][1]==dusk&&
            !disk->Builds.mask[7][0],TEXT("Two class presets survive disk reload"));
        ui.builds=Book.Builds=disk->Builds;
        press(386,834);
    }
    if(tick==23){
        Check(d.Profile.talents[8]==dawn&&ui.studyBook==1&&r.talents==0&&r.seed==170017,
            TEXT("One click restores school without changing suspended tree"));
        Shot(TEXT("talent-builds"));
    }
    if(tick==24)Key(EKeys::Escape);
    if(tick==26){Check(ui.page==Page::Home,TEXT("Talents return home"));Key(EKeys::I);}
    if(tick==28){Check(ui.page==Page::Armory,TEXT("Vault opens from home"));Key(EKeys::B);}
    if(tick==29)Key(EKeys::PageUp);
    if(tick==30)press(316,306);
    // The isolated controller clears its pointer each frame. Hold it until button-up.
    if(tick==31)ui.mouse=TourPoint(316,306);
    if(tick==33)ui.mouse=TourPoint(106,305);
    if(tick==37)ui.mouse=TourPoint(109,305);
    if(tick==32){Check(!ui.batch.count(),TEXT("Equipped piece cannot be marked"));press(106,305);}
    if(tick==34){Check(ui.batch.count()==1,TEXT("One selected before page turn"));Key(EKeys::PageDown);}
    if(tick==35)Check(!ui.batch.count(),TEXT("Turning pages clears invisible dismantles"));
    if(tick==36)press(109,305);
    if(tick==38){
        Check(ui.batch.count()==1&&ui.batch.quote(bag,d.Profile.coins)==10&&d.Profile.coins==50&&bag.at(0).piece&&bag.at(16).piece,
            TEXT("Only the current page contributes to the quote"));
        Shot(TEXT("multi-dismantle"));
        Key(EKeys::Enter);
    }
    if(tick==40){Check(ui.pendingShop==5&&d.Profile.coins==50,TEXT("Quote without debit"));Key(EKeys::Enter);}
    if(tick==42){
        auto disk=MakeUnique<FLedger>();
        Check(disk->Open(true)&&!ui.batch.count()&&bag.at(0).piece&&!bag.at(16).piece&&
            bag.at(1).piece&&bag.equipped(8,0)==2&&d.Profile.coins==60&&disk->Data.Profile.coins==60&&
            !disk->Data.collection.rack.at(16).piece&&disk->Data.Profile.talents[8]==dawn&&
            disk->Data.Active&&!disk->Data.Run.talents&&disk->Data.Run.seed==170017,
            TEXT("One confirmation credits current page and preserves checkpoint"));
        Key(EKeys::Escape);
    }
    if(tick==44){
        Check(ui.page==Page::Home,TEXT("Armory returns home"));
        const auto serial=d.Serial;
        d=*beforeArmoryTour;d.Serial=serial;beforeArmoryTour.Reset();
        Check(Save(),TEXT("Restore isolated ActTour record"));
    }
}
void AccessTour(int tick){
    if(tick==0){ui.page=Page::Home;ui.access={};ui.accessOpen=false;ui.noticeUntil=0;Key(EKeys::Gamepad_Special_Right);}
    if(tick==1){
        Check(ui.page==Page::Options&&ui.back==Page::Home,TEXT("Controller Menu opens settings from home"));
        Shot(TEXT("settings-access"));Key(EKeys::I);
    }
    if(tick==2){
        Check(ui.page==Page::Options&&ui.accessOpen&&ui.focus==0,TEXT("Readability opens at profile"));
        Key(EKeys::Gamepad_DPad_Right);
    }
    if(tick==3){
        Check(ui.pendingPrefs.access.profile()==2&&ui.access.profile()==1,TEXT("Detailed preset remains a preview until Apply"));
        // Shot captures this frame's DrawHUD. Change section before the shot,
        // never alter the active setting while capturing its displayed value.
        ui.pendingPrefs.access.contrast=1;ui.pendingPrefs.access.cursor=3;ui.pendingPrefs.access.palette=1;ui.pendingPrefs.access.text=2;
        Shot(TEXT("settings-text"));Key(EKeys::Gamepad_RightShoulder);
    }
    if(tick==4){ui.pendingPrefs.access.text=1;Key(EKeys::Right);}
    if(tick==5){
        Check(ui.pendingPrefs.access.text==2&&ui.pendingPrefs.access.palette==1,TEXT("Keyboard changes text and retains high contrast"));
        Shot(TEXT("settings-effects"));Key(EKeys::Tab);
    }
    if(tick==6){
        Check(ui.accessTab==2,TEXT("Display effects tab accessible"));
        ui.pendingPrefs.access.guideSeen=7;ui.focus=6;Key(EKeys::Gamepad_FaceButton_Bottom);
    }
    if(tick==7){
        Check(ui.pendingPrefs.access.guideSeen==0&&ui.pendingPrefs.access.guide,TEXT("Reset tips only"));
        Key(EKeys::Escape);
    }
    if(tick==8){
        Check(!ui.accessOpen&&ui.page==Page::Options,TEXT("Esc returns to options"));
        Key(EKeys::F5);
    }
    if(tick==9){
        auto disk=Book.LoadAccess();
        Check(ui.access.text==2&&disk.text==2&&disk.palette==1&&!disk.guideSeen,TEXT("Applied readability persists on the next tick"));
        Key(EKeys::Escape);
    }
}
int bonusTick=-1;
#include "OfferTrial.inl"
void ActTour(){
    auto clickCard=[&](double x,double y){
        ui.mouse=TourPoint(x,y);Key(EKeys::LeftMouseButton);
    };
    if(frame==3){
        d.Active=d.otherActive=0;d.Profile.pilots=511;
        Check(FCompanyNet::TrialLoot(Book.Folder),TEXT("Personal bag host v2013, guest restore, v2012 migration and corruption"));
        // Synthetic old record, never access a personal save during tests.
        auto sample=MakeUnique<FVoyage>();
        sample->Version=20;sample->Serial=31;sample->Profile.pilots=511;
        sample->Profile.mastery[7]=3000;sample->Profile.talents[7]=73;
        sample->Options.master=33;sample->Profile.coins=256;sample->collection.rack.buildings=3;
        int drop=0;const auto testPiece=flight::actPiece(45,4,0,drop,0,3,true);
        sample->collection.rack.receive(drop,testPiece);sample->collection.rack.worn[flight::gearSlotOf(drop)]=uint8(flight::gearHouseOf(drop));
        sample->trophies=7;sample->soloGranted=6;sample->records[1][2]=8;
        flight::start(sample->Run,sample->Profile,45,7);flight::beginAct(sample->Run);sample->Run.act.terrain=0x6fea;sample->Run.act.quality[0]=0;sample->Active=1;
        sample->other=sample->Run;sample->otherActive=1;sample->other.seed=79;
        TArray<uint8> raw;
        auto append=[&](int32 start,int32 end){raw.Append(reinterpret_cast<uint8*>(sample.Get())+start,end-start);};
        constexpr int32 a=STRUCT_OFFSET(FVoyage,Active),b=STRUCT_OFFSET(FVoyage,granted),c=STRUCT_OFFSET(FVoyage,otherActive);
        append(0,a-FVoyage::RunDelta);append(a,b-FVoyage::RackDelta);append(b,c-FVoyage::RunDelta);
        append(c,STRUCT_OFFSET(FVoyage,ReceiptCount));
        uint32 hash20=FCrc::MemCrc32(raw.GetData(),raw.Num());
        raw.Append(reinterpret_cast<uint8*>(&hash20),4);while(raw.Num()%8)raw.Add(0);
        auto test=MakeUnique<FVoyage>();
        Check(test->Import20(raw)&&test->Active&&test->otherActive&&test->Run.seed==45&&test->other.seed==79&&
            test->Profile.mastery[7]==3000&&test->Profile.talents[7]==73&&test->Options.master==33&&test->trophies==7&&
            test->soloGranted==6&&test->records[1][2]==8&&!test->collection.rack.piece(drop)&&!test->collection.rack.worn[flight::gearSlotOf(drop)]&&
            test->collection.rack.buildings==3&&test->Profile.coins==256,TEXT("v20 profile migration and isolated gear reset"));
        raw[24]^=1;Check(!test->Import20(raw),TEXT("v20 damaged profile rejected"));
        auto oldSurvey=[&](){
            int extra=sizeof(flight::Campaign)+(sample->Version<28?sizeof(flight::PersonalLoot):0)+(sample->Version<27?sizeof(flight::Imprint)+4:0)+(sample->Version<26?sizeof(flight::ShardPouch):0)+(sample->Version<24?sizeof(flight::Survey):0);
            raw.Reset();append(0,a-extra);append(a,b-(sample->Version<27?sizeof(flight::Wardrobe):0)-(sample->Version<25?FVoyage::ChestDelta:0));append(b,c-extra);append(c,STRUCT_OFFSET(FVoyage,ReceiptCount));
            uint32 oldCRC=FCrc::MemCrc32(raw.GetData(),raw.Num());
            raw.Append(reinterpret_cast<uint8*>(&oldCRC),4);while(raw.Num()%8)raw.Add(0);
        };
        sample->Version=21;
        sample->collection.rack.pages=3;
        sample->collection.rack.store(0,uint16(1|(3<<6)));
        sample->collection.rack.store(0,uint16(1|(3<<6)));
        sample->Checksum=sample->Hash();
        oldSurvey();
        Check(test->ReadBytes(raw)&&test->Version==FVoyage::CurrentVersion&&test->Run.act.legacyLoot()&&test->other.act.legacyLoot()&&test->Options.master==33&&
            test->collection.rack.pages==3&&test->collection.rack.reserve[0].piece&&
            test->collection.worn().pieces[flight::gearSlotOf(drop)]&&test->Active&&test->otherActive,
            TEXT("v21 preserves equipment, vault, preferences and both slots"));
        raw[24]^=1;Check(!test->ReadBytes(raw),TEXT("v21 rejects damaged record"));
        sample->Version=22;sample->Run.act.quality[0]=1;
        sample->Run.rules.reserved[1]=3;
        sample->collection.rack.reliquary=uint16(4|(11<<6)|(2<<4));
        sample->Checksum=sample->Hash();oldSurvey();
        Check(test->ReadBytes(raw)&&test->Version==FVoyage::CurrentVersion&&test->Run.shieldCap()==70&&
              test->collection.rack.at(2).index==flight::Reliquary&&test->Run.act.terrain==0x6fea&&!flight::wideFen(test->Run.act)&&
              test->Active&&test->otherActive,TEXT("v22 keeps both save slots, tools, fourth amulet and previous banks"));
        raw[24]^=1;Check(!test->ReadBytes(raw),TEXT("v22 rejects damaged record"));
        sample->Version=23;
        auto& marsh=sample->Run.act;
        marsh.terrain=0x6feb;
        marsh.beat[0]=flight::encounterFlag(0);
        marsh.beat[5]=(6<<14)|(1<<17);
        flight::encounterClock(marsh,1)=.75f;
        sample->Run.p=flight::encounterPoint(marsh,1);
        sample->Checksum=sample->Hash();oldSurvey();
        Check(test->ReadBytes(raw)&&test->Run.act.beat[0]==marsh.beat[0]&&
              flight::encounterStage(test->Run.act,0)==6&&flight::encounterStage(test->Run.act,1)==1&&
              flight::encounterDelay(test->Run.act,1)==.75f&&!flight::wideFen(test->other.act),
              TEXT("v23 pending objective, own receipt and old second slot"));
        raw[24]^=1;Check(!test->ReadBytes(raw),TEXT("v23 rejects damaged record"));
        sample->Version=24;sample->Run.survey.reveal({55,4});sample->Checksum=sample->Hash();
        oldSurvey();
        Check(test->ReadBytes(raw)&&test->Run.survey.knows({55,4}),TEXT("v24 personal map survives a save"));
        sample->Version=25;sample->collection.rack.pages=4;
        sample->Run.coins=79;oldSurvey();
        Check(test->ReadBytes(raw)&&test->Version==FVoyage::CurrentVersion&&test->Run.coins==79&&
              !test->Run.shards.size&&!test->other.shards.size&&test->collection.rack.pages==4&&test->Run.survey.knows({55,4}),
              TEXT("v25 imports both slots with no retroactive drops"));
        raw[24]^=1;Check(!test->ReadBytes(raw),TEXT("v25 rejects damaged record"));
        sample->Version=26;sample->Run.shards.drop({2,3},7);oldSurvey();
        Check(test->ReadBytes(raw)&&test->Run.shards.size==1&&test->collection.rack.pages==4,TEXT("v26 preserved before wardrobe migration"));
        test->collection.rack.prepare();
        Check(test->collection.rack.sound()&&test->collection.rack.kit(0).pieces[flight::gearSlotOf(drop)],TEXT("v27 imported outfit"));
        sample->Version=27;sample->collection.rack.prepare();oldSurvey();
        test->Run.loot.dropped=2;test->other.loot.dropped=8;
        Check(test->ReadBytes(raw)&&test->Run.shards.size==1&&test->other.seed==79&&
            !test->Run.loot.dropped&&!test->other.loot.dropped&&test->collection.rack.kit(0).pieces[flight::gearSlotOf(drop)],
            TEXT("v27 both runs, wardrobe and shards intact, no phantom drops"));
        raw[24]^=1;Check(!test->ReadBytes(raw),TEXT("v27 damaged record rejected"));
        sample->Version=28;
        flight::start(sample->Run,sample->Profile,89,7);flight::beginAct(sample->Run);
        sample->Run.act.started=sample->Run.act.done=sample->Run.act.taken=6;
        Check(flight::moveLoot(sample->Run,sample->Run.act,sample->Run.loot.order(1,false)),TEXT("Solo drop before saving"));
        sample->Run.xp=sample->Run.need;flight::step(sample->Run,{});
        Check(flight::redraw(sample->Run,1),TEXT("Redraw before saving"));
        sample->Run.shards.drop({2,3},7);sample->other.shards.drop({-8,4},2);
        oldSurvey();
        Check(test->ReadBytes(raw)&&test->Run.shards.size==1&&test->Run.shards.piles[0].amount==7&&
              test->other.shards.size==1&&test->other.shards.piles[0].amount==2&&flight::redrawn(test->Run.act)&&!flight::canRedraw(test->Run)&&
              test->Run.loot.dropped==2&&test->Run.loot.held(test->Run.act)==4&&flight::canRetrieve(test->Run,test->Run.act,1)&&
              test->Run.reward&&test->Run.choice[0]==sample->Run.choice[0]&&
              test->Run.choice[1]==sample->Run.choice[1]&&test->Run.choice[2]==sample->Run.choice[2],
              TEXT("v28 personal bag, piles, redraw and three offers survive together"));
        FLedger::MigrateAdventure(test->Run,test->Profile);
        Check(test->Run.campaign.chapter==1&&test->Run.campaign.imported&&flight::valid(test->Run)&&
              test->Run.reward&&test->Run.loot.dropped==2&&!test->other.campaign.chapter,TEXT("v28 isolated migration to campaign"));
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
            held=held&&count(FWindStage::Weapon+hero)==2&&count(FWindStage::Guard+hero)==2;
        }
        Check(gestures,TEXT("9 distinct Shift and power weapon rotations"));
        Check(held&&!count(FWindStage::GreatBlade)&&!count(FWindStage::CrestHelm)&&
            !count(FWindStage::Pauldrons)&&!count(FWindStage::Sabatons)&&!count(FWindStage::Gem),
            TEXT("Nine class silhouettes, both hands and no gear overlays"));
        // Pose and batch probes use a detached stage. No synthetic hit, cue
        // or actor is sent to the active world or to a network peer.
        bool articulated=true;
        constexpr int captains[]={11,15,16,17,20};
        constexpr int bodies[]={FWindStage::Cast11_0,FWindStage::Cast15_0,FWindStage::Cast16_0,
            FWindStage::Cast17_0,FWindStage::Regent};
        for(int j=0;j<5;++j){
            flight::Enemy foe{};
            foe.type=captains[j];foe.hp=foe.maxHp=500;foe.age=4;
            for(float draw:{0.f,1.f})
                sample->Command(foe,FVector::ZeroVector,FQuat::Identity,1,
                    FLinearColor::White,FLinearColor::Black,draw,0,1);
            articulated&=count(bodies[j])==2;
            for(int side=1;side<=2;++side){
                const auto& arm=sample->batch[bodies[j]+side].Poses;
                articulated&=arm.Num()==2&&!arm[0].GetRotation().Equals(arm[1].GetRotation(),.04);
            }
        }
        Check(articulated,TEXT("Five champion bodies, ten independently animated arms"));
        sail::Avatar reaper{};
        reaper.pilot=7;
        FWindStage::Motion walking{};
        auto march=[&](float x,float y){
            reaper.p={x,y};
            sample->Mantle(reaper,walking,1.f/60.f,.46f,true);
        };
        march(0,0);march(.72f,0);march(.72f,.72f);
        const auto& wake=walking.balance;
        const bool bent=wake.samples>=6&&wake.wake[1].Y>.42&&wake.wake[5].X<.51&&FMath::Abs(wake.wake[5].Y)<.001;
        march(15,15);
        Check(bent&&wake.samples==1&&wake.fade==0,TEXT("Spectral trail follows a corner and resets on a remote correction"));
        // Only the sockets have this scale in the reduced-detail pass.
        auto sockets=[&](bool sentence,float tick,float radius){
            const auto& bolts=sample->batch[FWindStage::Bolt].Poses;
            const int first=bolts.Num();
            const FVector origin(11,-5,.085);
            sample->ReaperScythes(origin,radius,tick,sentence,.3f);
            int found=0;
            for(int j=first;j<bolts.Num();++j){
                const FVector delta=bolts[j].GetLocation()*.01-origin;
                if(delta.Size2D()>radius||delta.ContainsNaN())return -1;
                if(delta.Size2D()>radius*.5)++found;
            }
            return found;
        };
        Check(sockets(false,0,5.7f)==3&&sockets(false,27,5.7f)==3&&sockets(false,54,5.7f)==3&&
              sockets(false,81,5.7f)==0&&sockets(true,0,7)==2&&sockets(true,0,10)==2&&sockets(true,42,7)==0,
              TEXT("Harvest has three scythes until implosion and Sentence has two at either reach"));
        flight::Fx sentenceFx{flight::PowerWave,{3,5},{3,5},{8,-1},7};
        sentenceFx.owner=1;
        sample->Burst(sentenceFx);
        flight::Fx shieldFx{flight::Supplement,{3,5},{},{},5};
        shieldFx.family=flight::ShieldGain;shieldFx.owner=1;shieldFx.recipient=1;
        sample->Burst(shieldFx);
        shieldFx.recipient=0;
        sample->Burst(shieldFx);
        sentenceFx.c.y=1;
        sample->Burst(sentenceFx);
        Check(sample->streaks.Num()==1&&sample->streaks[0].shieldFacets==1,
              TEXT("Only credited self-shields decorate Sentence and no duplicate wave is queued"));
        FWavelet blizzard{};
        blizzard.fx.kind=flight::PowerWave;blizzard.fx.value=4;
        blizzard.fx.c={7,1};blizzard.life=.58f;blizzard.t=.17f;
        int spires=count(FWindStage::RimeSpire);
        bool growing=sample->Signature(blizzard,1)&&count(FWindStage::RimeSpire)>=spires+7;
        spires=count(FWindStage::RimeSpire);
        blizzard.t=.39f;
        bool scattering=sample->Signature(blizzard,1)&&count(FWindStage::RimeSpire)>spires;
        Check(growing&&scattering,TEXT("Oracle crystal crown grows then splinters"));
    }
    if(frame==14)Shot(TEXT("home"));
    if(frame==15){
        auto sandbox=MakeUnique<FLedger>();
        sandbox->Folder=Book.Folder / TEXT("ReadabilityQA");
        IFileManager::Get().MakeDirectory(*sandbox->Folder,true);
        sandbox->Data.networkPrefs=12;
        const auto main=Book.LoadAccess();
        auto original=main;
        original.apply(2);original.dps=0;original.hud=2;original.cursor=3;original.guideSeen=15;
        original.legacyVolume=0;original.palette=2;original.allyNumbers=1;
        Check(sandbox->SaveAccess(original),TEXT("Write interface settings to isolated folder"));
        auto loaded=sandbox->LoadAccess();
        Check(loaded.valid()&&loaded.numbers==3&&!loaded.dps&&loaded.hud==2&&loaded.cursor==3&&loaded.guideSeen==15&&
            loaded.palette==2&&loaded.allyNumbers&&!loaded.legacyVolume,TEXT("Interface reload is separate from old combined preference"));
        auto untouched=Book.LoadAccess();
        Check(FMemory::Memcmp(&untouched,&main,sizeof(main))==0,TEXT("Separate readability profiles"));
        auto invalid=original;invalid.hud=3;
        Check(!sandbox->SaveAccess(invalid)&&sandbox->LoadAccess().hud==2,TEXT("Reject invalid display preference without replacing last good file"));
        TArray<uint8> payload;
        const bool ok=FFileHelper::LoadFileToArray(payload,*sandbox->AccessPath())&&payload.Num()==int32(sizeof(FLedger::ReadabilityFile));
        if(ok)payload[11]^=1;
        Check(ok&&FFileHelper::SaveArrayToFile(payload,*sandbox->AccessPath())&&!sandbox->LoadAccess().numbers&&
            !sandbox->LoadAccess().dps,TEXT("Damaged sidecar falls back to legacy hidden preference"));
    }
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
        Check(Music.loadedSurges==flight::SiteCount,TEXT("Nine combat stems match their location scores"));
        Check(Music.loadedThemes==FActMusic::Tracks&&Music.Files==FOrchestre::FileCount,TEXT("Act I soundtrack loaded"));
        Check(r.act.active&&d.Active&&flight::valid(r),TEXT("Act I start from menu"));
        Check(Stage.loam&&Stage.loam->IsVisible()&&Stage.loam->GetNumSections()==1&&Stage.loam->GetMaterial(0)&&
            Stage.loam->GetMaterial(0)->GetName()==TEXT("M_Tidelands"),TEXT("Marsh terrain and material loaded"));
        Shot(TEXT("arrival"));
    }
    if(frame==45){
        Handle(Action::Suspend);
        auto backup=MakeUnique<FLedger>();
        Check(backup->Open(true)&&backup->Data.Active&&backup->Data.Run.seed==r.seed&&
            flight::wildFen(backup->Data.Run.act)&&backup->Data.Run.act.active&&backup->Data.Run.act.plan==r.act.plan&&r.act.plan!=0,TEXT("Act I isolated save and reload"));
        Handle(Action::Resume);
        r.p=flight::land(r.act).sites[1].p;
    }
    if(frame==49){r.p=flight::land(r.act).node[11];ui.quality=0;}
    if(frame==51)Shot(TEXT("fork-low"));
    if(frame==53){r.p=flight::land(r.act).node[11];ui.quality=2;}
    if(frame==55)Shot(TEXT("fork-return"));
    if(frame==57)r.p=flight::land(r.act).sites[1].p;
    if(frame==62)Shot(TEXT("relay"));
    if(frame==71)r.xp=r.need;
    if(frame==73||frame==74||frame==75)ui.mouse=TourPoint(336.,279.);
    if(frame==75){
        Check(ui.pickHover&&ui.previewCard<0&&ui.focus==0&&flight::timedHand(r),TEXT("Solo timed hand, hover without selecting"));
        Shot(TEXT("hover"));
    }
    if(frame==76){ui.offerAt=ui.time-.5f;clickCard(1240.,796.);}
    if(frame==77){Check(r.reward&&ui.previewCard<0,TEXT("Empty footer cannot confirm"));clickCard(336.,529.);}
    if(frame>=79&&frame<=82){
        // The centered comparison shows the selected card's glossary under the hand.
        ui.mouse=TourPoint(336.,414.);
    }
    if(frame==82)Shot(TEXT("shield-note"));
    if(frame==84){
        Check(ui.previewCard==0,TEXT("Single click selects card without confirming"));
        Check(ui.page==Page::Play&&r.reward&&ui.pickOpen,TEXT("Act I upgrade"));
        Shot(TEXT("choices"));
    }
    if(frame==85){clickCard(800.,529.);}
    if(frame==86){Check(ui.previewCard==1&&r.reward,TEXT("Card click changes pending selection"));clickCard(800.,529.);}
    if(frame==88){Check(ui.previewCard==-1,TEXT("Click selected caption again clears without confirming"));Key(EKeys::Escape);}
    if(frame==89){Check(!ui.pickOpen&&r.reward,TEXT("Fold and retain"));Key(EKeys::Tab);}
    if(frame==90){Check(ui.pickOpen,TEXT("Tab restores the full hand"));Key(EKeys::One);}
    if(frame==91)Shot(TEXT("compare"));
    if(frame==92)clickCard(1240.,796.);
    if(frame==94){Check(!r.reward&&!ui.pickOpen,TEXT("Single footer click confirms"));r.xp=r.need;}
    if(frame==101)Key(EKeys::Two);
    if(frame==106)Shot(TEXT("passives"));
    if(frame==114)Key(EKeys::Enter);
    if(frame==116){Check(!r.reward&&!ui.pickOpen,TEXT("Enter confirms passive"));r.p=flight::chamber(r.act,7,0);}
    if(frame==119)Shot(TEXT("gateway"));
    if(frame==121)r.p=flight::chamber(r.act,7,1);
    if(frame==125){
        Check(flight::hallStep(r.act,7)==2&&!(r.act.loot&128),TEXT("Both braziers, no premature dungeon chest"));
        Shot(TEXT("gallery"));
    }
    if(frame==126)r.p=flight::chamber(r.act,7,2);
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
    if(frame==151){
        r.fire=3;r.invuln=2;r.act.patrol=60;
        r.nEnemies=2;
        for(int j=0;j<2;++j){
            auto& unit=r.enemies[j];unit={};unit.type=5;unit.uid=++r.serial;
            unit.hp=unit.maxHp=450;unit.r=.7f;unit.age=3;unit.clock=2;
            unit.dir={-1,0};unit.p={r.p.x+2.68f,r.p.y+(j?3.8f:-1.5f)};
        }
        Key(EKeys::I);
    }
    if(frame==152){
        Check(ui.lootFocus==1,TEXT("Satchel keyboard selects first piece"));
        Key(EKeys::Escape);
    }
    if(frame==153){
        Check(ui.page==Page::Play&&!ui.lootFocus&&!r.loot.dropped,TEXT("Cancel satchel without pausing"));
        clickCard(701,846);Shot(TEXT("bag-select"));
    }
    if(frame==154){
        Check(ui.lootFocus==1&&!r.loot.dropped,TEXT("First bag click only selects"));clickCard(701,846);
    }
    if(frame==155){
        Check(r.loot.dropped==2&&r.loot.held(r.act)==4,TEXT("Second bag click deposits"));
        Shot(TEXT("brand-before"));
    }
    if(frame==156){r.enemies[0].mark=2.f;Shot(TEXT("brand-d3"));}
    if(frame==157){Key(EKeys::Gamepad_DPad_Down);}
    if(frame==158){
        Check(ui.lootFocus==1,TEXT("Pad selects own nearby loot"));Key(EKeys::Gamepad_DPad_Up);
    }
    if(frame==159){
        Check(r.loot.dropped==0&&r.loot.held(r.act)==6&&r.loot.revision==2,TEXT("Pad recovers original piece"));
        r.nEnemies=0;
    }
    if(frame==163){
        r.p=flight::chamber(r.act,7,2);r.act.done|=128;r.act.started|=128;r.act.loot|=128;
        r.act.beat[5]=12;r.act.cache[7]=r.p;r.act.cache[7].y+=r.p.y>0?9.15f:-9.15f;
        Shot(TEXT("quest"));
    }
    if(frame==166)Shot(TEXT("treasure"));
    if(frame==159){r.p=flight::land(r.act).node[27];Shot(TEXT("ford"));}
    if(frame==168){
        flight::start(r,d.Profile,91321,5);flight::beginAct(r);
        r.act.started=r.act.done=r.act.taken=494;
        r.p=flight::land(r.act).sites[4].p;
    }
    if(frame==259){
        Check(flight::valid(r)&&r.act.live[4]==1&&flight::guardianShot(r)>1&&r.nZones==0,TEXT("Act I guardian"));
        Shot(TEXT("guardian"));
    }
    // Isolated close-up to check the eye sockets against the same cinematic.
    if(frame==263||frame==271)for(int i=0;i<r.nEnemies;++i)if(r.enemies[i].type==20)
        r.enemies[i].hp=(frame==263?.25f:1.f)*r.enemies[i].maxHp;
    if(frame==267)Shot(TEXT("lich-eyes"));
    if(frame==370){
        Check(flight::guardianShot(r)<0&&r.nZones>=3,TEXT("Act I warnings follow the cinematic"));
        Shot(TEXT("lanes"));
    }
    if(frame==374){
        for(int i=0;i<r.nEnemies;++i)if(r.enemies[i].type==20)r.enemies[i].hp=.25f*r.enemies[i].maxHp;
    }
    if(frame==378){
        bool enraged=false;
        for(int i=0;i<r.nEnemies;++i)enraged|=flight::lichRage(r.enemies[i]);
        Check(enraged,TEXT("Lich enters rage at one quarter"));
        Shot(TEXT("lich-rage"));
    }
    if(frame==384)for(int i=0;i<r.nEnemies;++i)r.enemies[i].hp=0;
    if(frame==440){Check(ui.finale(),TEXT("Act I finale before tally"));Shot(TEXT("finale"));}
    if(frame==568){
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
    if(frame==742){
        ui.treeHero=7;ui.focus=10;ui.key=FKey();
        d.Profile.mastery[7]=5008;d.Profile.talents[7]=(1<<1)|(1<<4)|(1<<7);
    }
    if(frame==743)Shot(TEXT("rival"));
    if(frame==744){ui.treeHero=6;ui.focus=0;}
    if(frame==745){
        Check(!d.Profile.talents[6]&&flight::points(d.Profile,6)==8,TEXT("Free refund"));
        ui.page=Page::Armory;ui.vaultTab=0;ui.selectedItem=0;
    }
    if(frame==751)Shot(TEXT("equipment"));
    if(frame==753){
        ui.vaultTab=0;ui.shelfPage=0;ui.selectedItem=0;
        for(int k=1;k<8;++k){
            int dest=0;
            auto item=flight::actPiece(38,k,0,dest,0,2);
            ui.collection.rack.deposit(dest,item);ui.collection.rack.deposit(dest,item);
        }
        // One swap loses Ember's two-piece bonus and grants Bastion's.
        // Reserve the capture for a real, non-empty comparison in both locales.
        auto& rack=ui.collection.rack;
        rack.worn[0]=1;rack.worn[1]=1;rack.worn[2]=2;
        rack.piece(0)=uint16(1|(8<<6)|(1<<4));
        rack.piece(3)=uint16(1|(7<<6)|(1<<4));
        rack.piece(7)=uint16(2|(8<<6)|(1<<4));
        rack.cellAt(0)={uint16(2|(14<<6)|(2<<4)),1};
        rack.pages=2;rack.wardrobe={};rack.prepare();
        rack.cellAt(0)={uint16(3|(17<<6)|(3<<4)),2};rack.identify(0,87);
    }
    if(frame==760){
        Check(ui.collection.rack.equipped(ui.outfitHero,0)>=0&&ui.collection.rack.at(0).index==2,TEXT("Gear preview preserves both items"));
        Shot(TEXT("vault"));
    }
    if(frame==761){
        ui.vaultTab=0;ui.selectedItem=165;ui.collection.rack.worn[5]=4;
        ui.collection.rack.receive(flight::Reliquary,uint16(4|(11<<6)|(2<<4)));
    }
    if(frame==765)Shot(TEXT("reliquary"));
    if(frame==768){
        flight::start(r,d.Profile,48299,8);flight::beginAct(r);ui.page=Page::Play;InFlight=true;
        r.gear.pieces[5]=uint16(4|(11<<6)|(2<<4));
        r.artRank(0)=1;r.level=r.act.offered=4;r.reward=true;
        r.choice[0]=60;r.choice[1]=61;r.choice[2]=flight::DeepReserve;
        ui.pickOpen=true;ui.previewCard=-1;
    }
    // Let the offer notification clear the previous selection before input.
    if(frame==770)Key(EKeys::Two);
    if(frame==772){
        Check(ui.previewCard==1&&r.hollow()&&r.choice[1]==flight::NPerks+1,TEXT("Selected bone art with its matching amulet"));
        Shot(TEXT("links"));
    }
    if(frame==773)Key(EKeys::Two);
    if(frame==774){r.choice[2]=flight::QuickReprieve;}
    if(frame==775)Key(EKeys::F);
    if(frame==777){
        Check(ui.lookupRune!=0&&ui.glossaryMask==ui.lookupRune&&ui.previewCard==-1,
              TEXT("Keyboard inspects a term without choosing an art"));
        Shot(TEXT("shared"));
    }
    // Compose controlled, repeatable art and legibility probes. Real gameplay
    // above drives all progression checks. Do not write these poses to a slot.
    if(frame>=780&&frame<860){
        const int scene=(frame-780)/8;
        const TCHAR* titles[]={TEXT("banks"),TEXT("grove"),TEXT("tempest"),TEXT("village"),TEXT("abbey"),
            TEXT("heart"),TEXT("invitation"),TEXT("annex"),TEXT("pack"),TEXT("pack-low")};
        if((frame-780)%8==0){
            flight::start(r,d.Profile,603711,5);flight::beginAct(r);
            ui.page=Page::Play;ui.pickOpen=false;ui.previewCard=-1;
            ui.quality=scene==9?0:2;InFlight=true;
            constexpr int sites[]={0,2,3,5,7,4,0,7,1,1};
            constexpr int skies[]={0,1,2,3,0,4,0,1,0,0};
            if(scene==7)while(!flight::secretHall(r.act,7))r.act.plan=r.act.plan%255+1;
            for(int t=0;t<16;++t){
                r.seconds=t*flight::FrontSeconds+11+int((r.seed>>5)%3u);r.tick=17;
                if(flight::fenWeather(r)==skies[scene])break;
            }
            const int site=sites[scene];
            r.p=flight::land(r.act).sites[site].p;
            if(scene==6){r.p=flight::encounterPoint(r.act,0);r.p.x-=1.8f;}
            if(scene==7){r.act.beat[5]|=12;r.p=flight::hiddenRoom(r.act,7);r.p.x-=3.2f;}
            if(scene>=8){
                r.act.started=r.act.done=2;
                r.nEnemies=8;
                for(int j=0;j<8;++j){
                    auto& foe=r.enemies[j];foe={};foe.uid=++r.serial;foe.type=j%3;foe.breed=j+1;
                    foe.hp=foe.maxHp=300;foe.clock=3;foe.age=1;
                    foe.p={r.p.x+(j<4?3.3f:-3.3f),r.p.y+(j%4-1.5f)*3.4f};
                    foe.r=j==3?.9f:.58f;foe.dir={j<4?-1.f:1.f,0};
                    if(j==0||j==6){foe.warn=.69f;foe.clock=5;}
                }
            }
            Check(flight::wideFen(r.act)&&flight::fenWeather(r)==skies[scene],TEXT("Wide map and local sky"));
        }
        if((frame-780)%8==6)Shot(titles[scene]);
    }
    // Real deals in the extracted build, including both milestones. Verify
    // retained card IDs after stepping rather than assuming a fixed slot.
    if(frame>=860&&frame<892){
        constexpr int levels[]={3,5,9,6};
        const TCHAR* shots[]={TEXT("passives"),TEXT("callings"),TEXT("evolutions"),TEXT("rare-hand")};
        const int part=(frame-860)/8;
        if((frame-860)%8==0){
            for(uint32 draw=0;draw<128;++draw){
                flight::start(r,d.Profile,5147+draw,part?8:2);flight::beginAct(r);
                r.level=levels[part];r.act.offered=r.level-1;
                flight::step(r,{});
                if(part||r.choice[2]==flight::Tempo)break;
            }
            if(!part)Check(r.choice[2]==flight::Tempo,TEXT("Quick Hands in third slot with live speed preview"));
            Check(r.reward&&r.act.offered==levels[part]&&flight::valid(r),TEXT("Validated live card IDs"));
            ui.page=Page::Play;ui.pickOpen=true;ui.previewCard=-1;ui.quality=2;
        }
        if((frame-860)%8==5){
            ui.pickOpen=true;
        }
        if((frame-860)%8==6){
            Check(r.reward&&r.gift==(part==0?flight::Attunement:part==1?flight::Calling:part==2?flight::Evolution:flight::Normal),
                TEXT("Personal hand still pending at the correct milestone"));
            Shot(shots[part]);
        }
    }
    if(frame>=892&&frame<932){
        const int grade=(frame-892)/8;
        if((frame-892)%8==0){
            // Find a real drop of each tier on the same plan. This exercises
            // the HUD preview, personal reward and mesh using one source.
            uint32 seed=1;int slot=0;
            for(;seed<300000;++seed)if(flight::fenPlan(seed)==flight::fenPlan(91321)&&
                flight::grade(flight::actPiece(seed,7,0,slot,0,flight::actSource(7)))==grade)break;
            flight::start(r,d.Profile,seed,6);flight::beginAct(r);
            ui.page=Page::Play;ui.pickOpen=false;
            r.p=flight::chamber(r.act,7,2);r.act.done=r.act.started=r.act.loot=128;
            r.act.beat[5]=12;r.act.cache[7]=r.p;r.act.cache[7].y-=5.25f;
            Check(seed<300000&&r.act.quality[7]==grade,TEXT("Coffer grade matches personal drop"));
        }
        const TCHAR* grades[]={TEXT("cedar"),TEXT("leaf"),TEXT("tide"),TEXT("night"),TEXT("sun")};
        if((frame-892)%8==6)Shot(grades[grade]);
    }
    if(frame==932){
        flight::start(r,d.Profile,91321,6);flight::beginAct(r);
        ui.announcedOffer=0;ui.pickOpen=false;ui.soloDeadline=0;
        ui.completionAt=-10;ui.completedSite=-1;ui.seenSites=-1;
        Check(!r.survey.knows(flight::land(r.act).sites[2].p),TEXT("Opposite bank initially hidden"));
        ui.mouse=FVector2D(ui.output.X*.92,ui.output.Y*.30);Key(EKeys::LeftMouseButton);
    }
    if(frame==938){Check(ui.actChart,TEXT("Map click"));Shot(TEXT("map-start"));}
    if(frame==940)Key(EKeys::Escape);
    if(frame==942){Check(!ui.actChart&&ui.page==Page::Play,TEXT("Map closes before pause"));Key(EKeys::F8);}
    if(frame==943||frame==945){
        const auto pos=frame==943?FVector2D(395,248):FVector2D(464,315);
        ui.mouse=TourPoint(pos.X,pos.Y);
        Key(EKeys::LeftMouseButton);
    }
    if(frame==947){
        Check(ui.trialPanel,TEXT("Playtest shortcut"));
        Check(r.survey.enabled&&r.survey.factor[0]==110&&r.survey.revision==2,TEXT("Host granted playtest and scaled life by click"));
        // Reproduce a level earned with the playtest panel already open.
        r.xp=r.need;
    }
    if(frame==948){
        // Preview Banner before the first beacon to verify the remaining count.
        r.choice[0]=50;r.choice[1]=1;r.choice[2]=2;
        Key(EKeys::One);Shot(TEXT("banner-hand"));
    }
    if(frame==949){
        Check(r.reward&&ui.pickOpen&&!ui.trialPanel&&ui.soloSeconds>0,TEXT("Level takes priority over F8"));
        Key(EKeys::Escape);
    }
    if(frame==950)Key(EKeys::F8);
    // Button centres at y=315 + 53 * row. Leave both health rows unchanged.
    if(frame>=951&&frame<=953)clickCard(464.,315.+53.*(frame-949));
    if(frame==954){
        Check(ui.trialPanel&&r.reward&&!ui.pickOpen&&r.survey.revision==5&&
            r.survey.factor[0]==110&&r.survey.factor[1]==100&&
            r.survey.factor[2]==110&&r.survey.factor[3]==110&&r.survey.factor[4]==110,
            TEXT("F8 damage, assault rate and patrol clicks applied while level paused"));
        Shot(TEXT("playtest"));
    }
    if(frame==955)Key(EKeys::F1);
    if(frame==956){Check(ui.termsOpen&&!ui.trialPanel,TEXT("Combat glossary shortcut"));Shot(TEXT("glossary"));}
    if(frame==957){
        r.level=7;
        r.resonance.passives[0]=flight::Tempo;r.resonance.passives[1]=flight::SecondWind;
        clickCard(318,750);Shot(TEXT("glossary-passives"));
    }
    if(frame==958){
        Check(ui.termsOpen&&!ui.fieldTerm,TEXT("Glossary links personal passive slots"));
        r.level=2;r.resonance={};
        Key(EKeys::Escape);
    }
    if(frame==958){ui.index=0;Handle(Action::Choose);}
    if(frame==959){
        flight::start(r,d.Profile,91321,6);flight::beginAct(r);
        const auto a=flight::chamber(r.act,7,0),b=flight::chamber(r.act,7,1);
        const double len=FMath::Sqrt(FMath::Square(a.x-b.x)+FMath::Square(a.y-b.y));
        r.p={a.x+float((a.x-b.x)*7.2/len),a.y+float((a.y-b.y)*7.2/len)};
    }
    if(frame==965)Shot(TEXT("brazier"));
    if(frame==967){
        flight::start(r,d.Profile,91321,6);flight::beginAct(r);
        ui.completionAt=-10;ui.completedSite=0;ui.noticeUntil=ui.callTime=0;
    }
    if(frame==973)Shot(TEXT("fork"));
    if(frame>=974&&frame<1064&&!(r.act.started&4)){
        // Advance regular player inputs through the simulation. Never set the
        // hero position or paint unexplored map cells for the survey capture.
        for(int i=0;i<20&&!(r.act.started&4);++i){
            const auto target=flight::marchWaypoint(r.act,r.p,2);
            const float x=target.x-r.p.x,y=target.y-r.p.y;
            const float dist=FMath::Max(.001f,FMath::Sqrt(x*x+y*y));
            flight::Input move{};move.move={x/dist,y/dist};flight::step(r,move);
        }
    }
    if(frame==1064){
        const auto& map=flight::land(r.act);
        Check((r.act.started&4)&&r.survey.knows(map.node[0])&&r.survey.knows(map.node[2])&&
            !r.survey.knows(map.node[1])&&!r.survey.knows(map.node[4]),TEXT("Walked to Crossroads, Watch and boss still hidden"));
        Key(EKeys::M);
    }
    if(frame==1069){Check(ui.actChart,TEXT("Map shortcut"));Shot(TEXT("map"));}
    // Walk all nine trees through the normal keyboard path on this
    // disposable profile. The two endings are peers, never prerequisites.
    if(frame>=1072&&frame<1072+flight::NPilots*12){
        const int hero=(frame-1072)/12,part=(frame-1072)%12;
        if(!part){
            InFlight=false;ui.page=Page::Tree;ui.treeHero=hero;ui.back=Page::Home;
            ui.focus=0;ui.comparing=-1;ui.key=FKey();ui.actChart=false;
            d.Profile.talents[hero]=0;d.Profile.mastery[hero]=6000;
        }
        if(part==1)Key(EKeys::Two);
        if(part==2||part==4||part==6||part==8)Key(EKeys::Enter);
        if(part==3||part==5)Key(EKeys::Down);
        if(part==7)Key(EKeys::Right);
        if(part==9){
            Check(ui.focus==10&&d.Profile.talents[hero]==((1<<1)|(1<<4)|(1<<7)),TEXT("Sibling blocked with points left"));
            if(hero==7)Shot(TEXT("rival-input"));
            Key(EKeys::Three);
        }
        if(part==10)Key(EKeys::Down);
        if(part==11){
            Check(ui.focus==5,TEXT("Power tab reaches its own child"));
            if(FParse::Param(FCommandLine::Get(),TEXT("HeroTour")))
                Check(Stage.castRig&&Stage.castRig->pose.model==&Stage.castRig->models[hero]&&(hero!=7||HeroModelDrawn(0,hero)),TEXT("Talents show the inspected class"));
            Shot(*FString::Printf(TEXT("tree-%d"),hero));
        }
    }
    const int extra=frame-(1072+flight::NPilots*12);
    if(extra==0){
        flight::start(r,{},891,2);flight::beginAct(r);
        ui.page=Page::Play;InFlight=true;ui.pickOpen=false;ui.previewCard=-1;
        ui.announcedOffer=0;ui.actChart=false;
        r.act.done=r.act.started=r.act.loot=128;r.act.progress[7]=1;r.act.cache[7]=r.p;
        flight::step(r,{});
        Check(r.reward&&flight::discovery(r.act)==flight::Discovery::Vault&&flight::valid(r),TEXT("Vault bonus from a collected chest"));
    }
    if(extra==4)bonusTick=r.seconds*60+r.tick;
    if(extra==6){
        Check(ui.pickHover&&ui.soloSeconds==0&&r.seconds*60+r.tick==bonusTick,TEXT("Solo bonus uses full hand and pauses without deadline"));
        Check(ui.announcedOffer==2&&ui.pickOpen&&r.level==1&&r.xp==0,TEXT("Bonus announced once without XP"));
        Shot(TEXT("discovery"));
    }
    if(extra==8){ui.offerAt=ui.time-.5f;clickCard(330.,529.);}
    if(extra==10){Check(ui.previewCard==0,TEXT("Redraw preview"));Shot(TEXT("pin"));}
    if(extra==12)Key(EKeys::R);
    if(extra==16){
        Check(flight::redrawn(r.act)&&ui.announcedOffer==3&&ui.previewCard==-1&&r.reward&&
              flight::discovery(r.act)==flight::Discovery::Vault,TEXT("Redraw preserves the bonus"));
        Shot(TEXT("redrawn"));
    }
    if(extra==17){ui.offerAt=ui.time-.5f;clickCard(330.,529.);}
    if(extra==18)Key(EKeys::Escape);
    if(extra==19){Check(!ui.pickOpen&&ui.previewCard==0&&r.reward,TEXT("Folded discovery preserves preview"));Key(EKeys::Tab);}
    if(extra==20)Check(ui.pickOpen&&r.reward&&ui.previewCard==0,TEXT("Discovery reopens on selected card"));
    if(extra==21)clickCard(1240.,796.);
    if(extra==23){
        Check(!r.reward&&r.stack(r.choice[0])==1&&!flight::outstanding(r.act),TEXT("Single discovery confirmation"));
        r.xp=r.need;
    }
    if(extra==29){
        Check(ui.announcedOffer==4&&r.reward&&r.act.offered==2&&r.level==2,TEXT("Normal choice follows bonus"));
        Check(ui.soloDeadline>0&&ui.soloSeconds>=40,TEXT("Level pauses with countdown"));
        ui.soloDeadline=FPlatformTime::Seconds()-.1;
    }
    if(extra==31){
        Check(!r.reward,TEXT("Solo timeout confirms"));
        ui.noticeUntil=0;InFlight=false;ui.back=Page::Home;ui.page=Page::Armory;
        d.collection.rack=flight::Arsenal{};d.Profile.coins=850;
        d.collection.rack.deposit(1,uint16(2|(3<<6)));
        d.collection.rack.deposit(4,uint16(2|(3<<6)));d.collection.rack.prepare();d.collection.rack.last=0;
        ui.collection=d.collection;
    }
    if(extra==33||extra==34||extra==35){
        ui.heldMouse=extra!=35;
        ui.mouse=TourPoint((extra==33?1182.:94.),extra==33?354.:302.);
        if(extra==33)Key(EKeys::LeftMouseButton);
    }
    if(extra==37){
        Check(d.collection.rack.equipped(ui.outfitHero,0)==0&&d.collection.rack.at(0).piece,TEXT("Drag weapon onto its correct socket"));
        ui.vaultTab=3;Key(EKeys::N);
    }
    if(extra==38)Key(EKeys::Enter);
    if(extra==39){
        Check(d.collection.rack.pages==2&&d.Profile.coins==810,TEXT("Paid vault page"));
        ui.vaultTab=2;
    }
    if(extra==40){Shot(TEXT("ysilde"));Key(EKeys::M);}
    if(extra==41){Shot(TEXT("vesper"));Key(EKeys::M);}
    if(extra==42){Check(ui.trader==2&&!ui.lastLine.IsEmpty(),TEXT("Three keeper reactions on a single stock"));Shot(TEXT("merchant"));Key(EKeys::Enter);}
    if(extra==43)Key(EKeys::Enter);
    if(extra==44){
        Check(d.collection.rack.sold==1&&d.collection.rack.at(2).piece,TEXT("Hourly purchase reaches bag"));
        ui.page=Page::Tree;ui.treeHero=8;d.Profile.talents[8]=0;ui.comparing=-1;
    }
    if(extra==46)Key(EKeys::E);
    if(extra==48)Key(EKeys::Enter);
    if(extra==50){
        Check(flight::school(d.Profile.talents[8],0)==1,TEXT("New school invested"));
        Shot(TEXT("school"));
    }
    if(extra==51){ui.page=Page::Armory;ui.last=Page::Tree;}
    if(extra==52){ui.vaultTab=1;ui.smithOp=6;ui.selectedItem=2;}
    if(extra==53)Shot(TEXT("smith"));
    // The guide initializes to Controls on entry. Use the same topic key as
    // a player on the next frame, then inspect every class in that topic.
    if(extra==56){InFlight=false;ui.page=Page::Guide;ui.back=Page::Home;}
    if(extra==57)Key(EKeys::Nine);
    if(extra>=57&&extra<84){
        if((extra-57)%3==0)ui.guideHero=(extra-57)/3;
        if((extra-57)%3==2){
            Check(ui.page==Page::Guide&&ui.guideSection==8&&ui.guideHero==(extra-57)/3&&
                  ui.guideWrap>0&&ui.guideWrap<=2,TEXT("Tactics fit for this hero"));
            if(ui.guideHero==8)Shot(TEXT("tactics"));
        }
    }
    if(extra==84||extra==96){
        flight::start(r,{},603711,0);flight::beginAct(r);
        ui.page=Page::Play;ui.pickOpen=false;ui.previewCard=-1;
        ui.quality=extra==96?0:2;InFlight=true;
        r.p=flight::land(r.act).sites[1].p;
        r.act.started=r.act.done=2;r.fire=30;r.artRank(3)=1;r.line.ember=10;
        r.nEnemies=4;
        for(int j=0;j<4;++j){
            auto& foe=r.enemies[j];foe={};foe.uid=++r.serial;
            foe.type=j==0?9:j==1?5:0;foe.hp=foe.maxHp=300;foe.age=1;
            foe.p={r.p.x+(j==0?4.f:j==1?-1.f:-2.f),r.p.y+(j==0?-6.f:3.f+j*.8f)};
            foe.dir=j==0?flight::V{-.5547f,.83205f}:flight::V{.2545f,-.9671f};
            foe.clock=3;foe.warn=j<2?.83f:0;foe.ward=j==2?66:0;
        }
    }
    if(extra==92||extra==104){
        Check(flight::drawnBows(r.act,r.enemies[0])==3,TEXT("Three telegraphed shots"));
        Shot(extra==92?TEXT("sight"):TEXT("sight-low"));
    }
    if(extra>=107&&extra<=151)ArmoryTour(extra-107);
    // Readability fixtures run after the original isolated save is restored.
    if(extra==152){
        InFlight=false;ui.page=Page::Pilots;ui.noticeUntil=0;ui.access={};
        ui.tips={};ui.access.guideSeen=0;ui.pilot=0;
        // Compare the same nine portrait shots with and without a full rack.
        // Only the QA view is changed. The saved collection stays intact.
        auto& rack=ui.collection.rack;
        rack=flight::Arsenal{};
        const bool equipped=FParse::Param(FCommandLine::Get(),TEXT("GearPortraits"));
        for(int slot=0;slot<flight::Slots;++slot){
            if(equipped){
                const int house=1+slot%flight::Houses;
                rack.receive(flight::gearIndex(slot,house),uint16(house|(3<<6)));
                rack.worn[slot]=uint8(house);
            }
            Check(bool(ui.collection.worn().pieces[slot])==equipped,TEXT("Portrait equipment slot"));
        }
    }
    if(extra>=153&&extra<180){
        ui.pilot=(extra-153)/3;
        if((extra-153)%3==2)Shot(*FString::Printf(TEXT("picker-%d"),ui.pilot));
    }
    if(extra==180){ui.collection=d.collection;ui.page=Page::Guide;ui.back=Page::Home;}
    if(extra==182)Key(EKeys::F2);
    if(extra==184){
        Check(ui.tips.review==0,TEXT("Combat tips from guide"));
        Shot(TEXT("guide-replay"));Key(EKeys::Enter);
    }
    if(extra==185)Check(ui.tips.review==1,TEXT("One input one tip"));
    if(extra==186)Key(EKeys::Escape);
    if(extra==187)Check(ui.page==Page::Guide&&ui.tips.review==-1,TEXT("Skip consumes one key"));
    if(extra==188){
        flight::start(r,{},603711,5);flight::beginAct(r);
        ui.page=Page::Play;ui.pickOpen=false;ui.callTime=ui.noticeUntil=0;
        ui.completionAt=-10;ui.resetFigures();ui.access.guideSeen=0;d.Options.hints=true;
        InFlight=true;hold=1;
    }
    if(extra==190)ui.tips.quietSince=ui.time-1.4f;
    if(extra==192){
        Check(ui.tips.current==0,TEXT("Contextual tip during quiet start"));
        Shot(TEXT("advice"));
    }
    if(extra==193)Key(EKeys::F2);
    if(extra==194){
        Check((ui.access.guideSeen&1)&&ui.tips.current<0,TEXT("One personal tip marked seen"));
        InFlight=false;hold=0;ui.page=Page::Results;ui.victoryAt=-10;
        ui.chronicle={};
        flight::Fx taken(flight::Hurt,{}, {30,4},{},34);
        taken.recipient=0;taken.foe=6;taken.attack=2;taken.broken=1;
        flight::Fx healed(flight::Heal,{},{},{},12);healed.recipient=0;
        flight::Fx dealt(flight::Impact,{}, {0,10},{},52);dealt.owner=0;dealt.family=flight::FrostHit;
        ui.contact(dealt);ui.contact(healed);ui.contact(taken);
        ui.chronicle.record[1].at-=.6f;
        ui.observedPairs[0]=1;
    }
    if(extra==196)Shot(TEXT("last-stand"));
    if(extra==197)Key(EKeys::F);
    if(extra==198){
        Check(ui.showHistory&&ui.chronicle.count==2&&ui.chronicle.record[0].loss==30&&
              ui.chronicle.record[1].heal==12&&ui.observedDamage[flight::FrostHit]==52,
              TEXT("Personal history, shield, heal and attributed damage"));
        Shot(TEXT("history"));
    }
    if(extra==199)Key(EKeys::Escape);
    if(extra==200)Check(ui.page==Page::Results&&!ui.showHistory,TEXT("History closes without leaving results"));
    if(extra==200){ui.page=Page::Home;ui.newFinds=2;ui.access.text=2;}
    if(extra==202)Shot(TEXT("home-large"));
    if(extra==203){ui.page=Page::Pilots;ui.pilot=8;}
    if(extra==205)Shot(TEXT("picker-large"));
    if(extra>=206&&extra<218){
        if(extra==206){
            ui.page=Page::Play;InFlight=true;hold=1;
            ui.access={};ui.access.guide=0;ui.resetFigures();
            r.nEnemies=1;r.enemies[0]={};auto& enemy=r.enemies[0];
            enemy.p={r.p.x+3,r.p.y+1};enemy.uid=77;enemy.hp=enemy.maxHp=150;enemy.age=2;
        }
        const int style=(extra-206)/4;
        ui.access.figureStyle=uint8(style);
        if((extra-206)%4==0){
            ui.resetFigures();
            for(int j=0;j<3;++j){
                flight::Fx impact(flight::Critical,r.enemies[0].p,{0,77},{},j==2?50.f:30.f);
                impact.owner=0;ui.contact(impact);
            }
            flight::Fx taken(flight::Hurt,r.p,{30,0},{},30);taken.recipient=0;ui.contact(taken);
            flight::Fx heal(flight::Heal,r.p,{},{},12);heal.recipient=0;ui.contact(heal);
        }
        if((extra-206)%4==3){
            int signs=0;
            for(const auto& glyph:ui.figures.entries){
                if(!glyph.active(ui.time)||glyph.slot<0)continue;
                if(glyph.kind==flight::NoticeKind::Heal&&glyph.amount==12)signs|=1;
                if(glyph.kind==flight::NoticeKind::Loss&&glyph.amount==30)signs|=2;
                if(glyph.uid==77&&glyph.amount==110&&glyph.count==3)signs|=4;
            }
            Check(signs==7,TEXT("Healing, loss and grouped hit placed beside bite"));
            Shot(*FString::Printf(TEXT("figures-%d"),style));
        }
    }
    if(extra==218){ui.page=Page::Home;InFlight=false;hold=0;ui.access={};ui.resetFigures();}
    if(extra>=220&&extra<230)AccessTour(extra-220);
    if(extra==230){
        Check(ui.page==Page::Home,TEXT("Exit readability through normal settings"));ui.accessDirty=true;
        beforeArmoryTour=MakeUnique<FVoyage>(d);
        auto& inventory=d.collection.rack;
        inventory={};inventory.pages=2;inventory.prepare();
        inventory.deposit(2,uint16(3|(3<<4)|(16<<6)),108);
        inventory.deposit(0,uint16(1|(2<<4)|(12<<6)),77);
        inventory.assign(8,0,0);
        ui.collection=d.collection;ui.pilot=8;ui.page=Page::Armory;ui.market=false;
        ui.back=Page::Home;ui.access={};d.Profile.coins=500;
    }
    if(extra==231)Key(EKeys::B);
    if(extra>=232&&extra<=234){
        ui.heldMouse=extra!=234;
        ui.mouse=extra==232?TourPoint(109,305):TourPoint(121,205);
        if(extra==232)Key(EKeys::LeftMouseButton);
    }
    if(extra==236){
        auto disk=MakeUnique<FLedger>();
        Check(disk->Open(true)&&disk->Data.collection.rack.equipped(8,0)==16&&
              !disk->Data.collection.rack.at(0).piece&&disk->Data.Profile.coins==500,
              TEXT("Vault drag across pages preserves reference on disk"));
        Shot(TEXT("vault-moved"));Key(EKeys::Z);
    }
    if(extra==238){
        Check(d.collection.rack.equipped(8,0)==0&&d.Profile.coins==500,TEXT("Undo restores position without credit"));
        ui.vaultTab=0;ui.shelfPage=0;ui.selectedItem=1;Key(EKeys::C);
    }
    if(extra==239)Shot(TEXT("gear-comparison"));
    if(extra==240){ui.vaultTab=1;ui.smithOp=6;ui.smithLine=-1;ui.selectedItem=0;Key(EKeys::Enter);}
    if(extra==241){
        Check(ui.pendingShop<0,TEXT("Seal disabled until trait picked"));
        ui.mouse=TourPoint(206,403);Key(EKeys::LeftMouseButton);
    }
    if(extra==243){Shot(TEXT("seal-selected"));Key(EKeys::Enter);}
    if(extra==244){Check(ui.pendingShop==3,TEXT("Direct trait selection enables seal"));Key(EKeys::Escape);}
    if(extra==245){Check(d.Profile.coins==500&&!d.collection.rack.wardrobe.items[0].seal,TEXT("Cancel seal with no debit"));Key(EKeys::Enter);}
    if(extra==246)Key(EKeys::Enter);
    if(extra==248){
        Check(d.Profile.coins==350&&d.collection.rack.wardrobe.items[0].seal==1,TEXT("One sealed trait, one charge"));
        auto serial=d.Serial;d=*beforeArmoryTour;d.Serial=serial;beforeArmoryTour.Reset();
        Check(Save(),TEXT("Restore isolated vault"));ui.page=Page::Home;ui.collection=d.collection;
    }
    if(extra==249){ui.page=Page::Armory;ui.back=Page::Home;ui.market=true;ui.trader=0;}
    if(extra>=250&&extra<268){
        const int step20=extra-250;
        if(step20==6||step20==12)Key(EKeys::M);
        if(step20==1)Shot(TEXT("orme"));
        if(step20%6==2||step20%6==5)Shot(*FString::Printf(TEXT("counter-%d"),step20));
        if(step20%6==5)Check(ui.trader==step20/6&&!ui.lastLine.IsEmpty(),TEXT("Keeper and dialogue active"));
    }
    if(extra==268){ui.page=Page::Home;ui.access={};ui.noticeUntil=0;ui.pilot=8;}
    if(extra==270)Shot(TEXT("banner"));
    if(extra>=271&&extra<295){
        const int tab=(extra-271)/6,at=(extra-271)%6;
        if(!at){ui.mouse=TourPoint(825+206*tab,675);Key(EKeys::LeftMouseButton);}
        if(at==2)Check(ui.page==Page::Armory&&ui.vaultTab==tab,TEXT("Banner opens the requested station"));
        if(at==3)Key(EKeys::Escape);
        if(at==5)Check(ui.page==Page::Home,TEXT("Return from station to banner"));
    }
    if(extra==295){
        auto& bag=ui.collection.rack;
        bag={};bag.pages=2;bag.prepare();
        for(int j=0;j<13;++j){
            int model=j==0?2:j==1?1:(j-1)%6*3+j%3;
            int q=j==0||j==1?3:j%5;
            bag.deposit(model,uint16(flight::gearHouseOf(model)|(q==4?0x8000:q<<4)|((5+4*q)<<6)),j==0?108:37+j);
        }
        for(int j=0;j<6;++j)bag.assign(8,1+j,j);
        bag.wardrobe.items[9].flags=1;bag.wardrobe.items[10].flags=2;
        bag.last=0;ui.pilot=8;ui.page=Page::Armory;ui.atelierEntry=0;
    }
    if(extra==297){ui.selectedItem=0;ui.shelfPage=0;}
    if(extra==300)Shot(TEXT("atelier-armory"));
    if(extra==301){ui.vaultTab=1;ui.smithOp=6;ui.smithLine=0;}
    if(extra==303)Shot(TEXT("atelier-forge"));
    if(extra==304){ui.vaultTab=2;ui.shopPos=1;ui.trader=1;}
    if(extra==306)Shot(TEXT("atelier-merchant"));
    if(extra==307){ui.vaultTab=3;ui.selectedItem=0;}
    if(extra==309)Shot(TEXT("atelier-vault"));
    if(extra==310){ui.access.text=2;ui.vaultTab=1;ui.selectedItem=4;}
    if(extra==312)Shot(TEXT("atelier-large"));
    if(extra==313){
        ui.access={};ui.vaultTab=0;ui.selectedItem=0;
        auto& bag=ui.collection.rack;
        bag.wardrobe.items[9].flags=0;bag.move(9,18);
        bag.wardrobe.items[18].flags=1;
        Key(EKeys::R);
    }
    if(extra==315){Check(ui.rarityMenu,TEXT("Inventory opens filters"));Shot(TEXT("atelier-filters"));ui.mouse=TourPoint(1414,487);Key(EKeys::LeftMouseButton);}
    if(extra==318){Check(ui.filterTier==11&&ui.selectedItem==18&&ui.shelfPage==1,TEXT("Favorite filter reaches a real slot on page two"));Key(EKeys::Escape);}
    if(extra==320){Check(ui.filterTier==-1&&ui.page==Page::Armory,TEXT("Clear filter before leaving"));Key(EKeys::Right);}
    if(extra==322){Check(ui.outfitHero==0,TEXT("Armory arrows wrap hero selection"));Shot(TEXT("atelier-paladin"));Key(EKeys::Left);}
    if(extra==324){Check(ui.outfitHero==8,TEXT("Return to necromancer"));Key(EKeys::H);}
    if(extra==326){
        Check(ui.atelierSheet==1&&ui.receiptCount>0&&ui.receipts[0].action==3&&ui.receipts[0].delta==-150,TEXT("History reflects a single paid seal"));
        Shot(TEXT("atelier-history"));Key(EKeys::Escape);
    }
    if(extra==328){
        Check(!ui.atelierSheet&&ui.page==Page::Armory,TEXT("Close receipts without leaving"));
        if(!FParse::Param(FCommandLine::Get(),TEXT("HeroTour"))&&!FParse::Param(FCommandLine::Get(),TEXT("OmegaTour"))){
            ui.collection=d.collection;ui.access={};StopQA();return;
        }
        ui.access={};ui.access.reducedMotion=true;ui.stillHero=true;ui.noticeUntil=0;
        ui.filterTier=-1;ui.shelfPage=0;ui.selectedItem=0;ui.mouse=TourPoint(50,800);
    }
    if(extra>=329&&FParse::Param(FCommandLine::Get(),TEXT("OmegaTour"))){OfferTrial(extra-329);return;}
    if(extra>=329&&extra<374){
        // Click every actual portrait, with the same panel, inventory and camera.
        const int n=extra-329,hero=n/5;
        if(n%5==0){ui.mouse=TourPoint(441+89*hero,53);Key(EKeys::LeftMouseButton);}
        if(n%5==2)ui.mouse=TourPoint(50,800);
        if(n%5==4){
            Check(ui.page==Page::Armory&&ui.outfitHero==hero,TEXT("Armory portrait selects matching body"));
            const auto* rigBank=Stage.castRig.Get();
            Check(rigBank&&rigBank->models[hero].batch.Mesh&&rigBank->pose.model==&rigBank->models[hero]&&(hero!=7||HeroModelDrawn(0,hero)),
                  TEXT("Armory used skinned hero"));
            Shot(*FString::Printf(TEXT("armory-body-%d"),hero));
        }
    }
    if(extra==374){
        ui.page=Page::Lobby;ui.back=Page::Home;ui.heroMenu=true;ui.roomEdit=0;
        ui.lobby=sail::Cabin{};ui.lobby.local=true;ui.lobby.mask=15;
        ui.lobby.nick=TEXT("Tour");ui.lobby.seat=2;
        for(int j=0;j<4;++j)ui.lobby.party[j].name=FString::Printf(TEXT("P%d"),1+j);
    }
    if(extra>=375&&extra<429){
        // Four-seat projection only. LobbyTrial checks replication with two clients.
        const int n=extra-375,hero=n/6;
        if(n%6==0){
            ui.heroMenu=true;ui.roomHero=hero;
            for(int j=0;j<4;++j)ui.lobby.party[j].pilot=(hero+j+7)%9;
        }
        if(n%6==1&&hero==0)Shot(TEXT("room-portraits"));
        if(n%6==2){ui.mouse=TourPoint(337+116*hero,420);Key(EKeys::LeftMouseButton);}
        if(n%6==4)ui.mouse=TourPoint(50,800);
        if(n%6==5){
            Check(ui.page==Page::Lobby&&!ui.heroMenu&&ui.lobby.pilot==hero&&ui.lobby.mask==15,
                  TEXT("Lobby portrait selects matching seat"));
            Shot(*FString::Printf(TEXT("room-preview-%d"),hero));
        }
    }
    if(extra==429){
        ui.lobby={};ui.heroMenu=false;ui.page=Page::Guide;ui.pilot=0;
        ui.collection=d.collection;ui.stillHero=false;ui.access={};
    }
    if(extra>=430&&extra<538){
        const int n=extra-430,group=n/36,hero=(n%36)/4;
        if(n%4==0){
            if(!group){if(hero)Key(EKeys::Right);}
            if(group==1){if(!hero)ui.page=Page::Abilities;else Key(EKeys::Down);}
            if(group==2){ui.page=Page::Options;ui.pilot=hero;}
        }
        if(group==2&&n%4==1)Key(EKeys::N);
        if(n%4==3){
            const auto* rigBank=Stage.castRig.Get();
            Check(rigBank&&rigBank->pose.model==&rigBank->models[hero]&&ui.menuPilot()==hero&&(hero!=7||HeroModelDrawn(0,hero))&&
                (group==0?ui.guideHero==hero:group==1?ui.focus==hero:ui.category==5),
                TEXT("Menu body follows inspected class"));
            Shot(*FString::Printf(TEXT("%s-%d"),group==0?TEXT("guide-class"):group==1?TEXT("technique"):TEXT("coop-options"),hero));
        }
    }
    constexpr int campFrames=125;
    if(extra==538){
        ui.page=Page::Company;ui.access={};ui.lobby={};ui.lobby.camp=true;
        ui.lobby.walkers[0].placed=true;
        ui.lobby.walkers[0].p={-2.15f,.32f};
    }
    if(extra>=538&&extra<538+9*campFrames){
        const int hero=(extra-538)/campFrames,beat=(extra-538)%campFrames;
        if(beat==1&&hero)Key(EKeys::Right);
        if(beat==3)Key(EKeys::E);
        const auto& actor=Stage.party[0];
        if(beat==56){
            Check(ui.inCamp()&&ui.practice&&ui.practice->act.active&&ui.practice->pilot==hero&&
                ui.practice->dealt>0&&actor.balance.hero==hero&&actor.shots>0&&
                HeroModelDrawn(0,hero),
                TEXT("Training uses the selected rig and real Act I hits"));
            Key(d.Options.key(sail::Power));
        }
        if(beat==64){
            Check(actor.casts==1&&actor.gesture>0&&HeroModelDrawn(0,hero),TEXT("Training cast reached the renderer"));
            Shot(*FString::Printf(TEXT("dummy-power-%d"),hero));
        }
        if(beat==98)Key(EKeys::LeftShift);
        if(beat==105){
            Check(actor.shifts==1&&actor.shift>0&&HeroModelDrawn(0,hero),TEXT("Training technique reached the renderer"));
            Shot(*FString::Printf(TEXT("dummy-skill-%d"),hero));
        }
        if(beat==110)Key(EKeys::R);
        if(beat==113)Check(ui.practice&&!actor.casts&&!actor.shifts&&ui.practice->pilot==hero,TEXT("Training restarts without a stale gesture"));
        if(beat==118)Key(EKeys::E);
        if(beat==123)Check(!ui.practice&&ui.inCamp()&&!actor.shots,TEXT("Left training with no pending release"));
    }
    // Compare the entire screen within the same render session. Independent
    // launches may rasterise a label one colour level apart. Freeze only the
    // optional sway, using the player's reduced-motion setting.
    const int paired=extra-(538+9*campFrames);
    if(paired>=0&&paired<54){
        const int hero=paired/6;
        const bool equipped=paired%6>=3;
        if(!paired){
            ui.lobby={};ui.page=Page::Pilots;ui.access={};ui.access.reducedMotion=true;
            ui.mouse=TourPoint(40,800);ui.noticeUntil=0;
        }
        if(paired%3==0){
            ui.pilot=hero;
            auto& rack=ui.collection.rack;
            rack=flight::Arsenal{};
            if(equipped)for(int slot=0;slot<flight::Slots;++slot){
                const int house=1+slot%flight::Houses;
                rack.receive(flight::gearIndex(slot,house),uint16(house|(3<<6)));
                rack.worn[slot]=uint8(house);
            }
            rack.prepare();
        }
        if(paired%3==2){
            const auto& rack=ui.collection.rack;
            const auto kit=rack.kit(hero);
            int pieces=0;
            for(auto item:kit.pieces)pieces+=bool(item);
            Check(ui.page==Page::Pilots&&ui.pilot==hero&&rack.consistent()&&pieces==(equipped?6:0),
                  equipped?TEXT("Portrait with complete outfit"):TEXT("Portrait with empty outfit"));
            Shot(*FString::Printf(TEXT("paired-%s-%d"),equipped?TEXT("full"):TEXT("empty"),hero));
        }
    }
    // Capture the power guide from the current Act I picker. This test
    // starts with an empty kit and does not enter the old survival mode.
    constexpr int perGuide=23;
    const int guideFrame=paired-54;
    if(guideFrame==0){
        d.Profile={};d.Profile.pilots=511;
        ui.collection={};ui.charm=0;ui.access={};ui.noticeUntil=0;
        ui.preview.Reset();ui.pilot=0;ui.artPage=0;ui.back=Page::Home;
    }
    if(guideFrame>=0&&guideFrame<flight::NPilots*perGuide){
        const int hero=guideFrame/perGuide,beat=guideFrame%perGuide;
        const bool pad=hero%2!=0;
        if(beat==0&&hero)Key(EKeys::Right);
        if(beat==2){
            Check(ui.page==Page::Pilots&&ui.pilot==hero,TEXT("Power guide opens from matching hero"));
            Key(EKeys::P);
        }
        if(beat==5){
            Check(ui.page==Page::Sheet&&ui.back==Page::Pilots&&ui.preview&&ui.preview->pilot==hero&&
                  ui.preview->act.active&&!ui.preview->talents&&!ui.preview->spec&&!ui.showArts&&
                  !ui.powerNumbers&&ui.guideLines>0&&ui.guideLines<=4,TEXT("Base Act I powers and weapon"));
            Log(FString::Printf(TEXT("GUIDE class=%d french=%d rows=%d"),hero,int(d.Options.french),ui.guideLines));
            Shot(*FString::Printf(TEXT("powers%02d"),hero));
        }
        if(beat==6)Key(pad?EKeys::Gamepad_FaceButton_Top:EKeys::D);
        if(beat==8){
            Check(ui.preview&&ui.preview->pilot==hero&&ui.powerNumbers&&!ui.showArts,
                  TEXT("Numbers from same hero"));
            Shot(*FString::Printf(TEXT("values%02d"),hero));
        }
        if(beat==9)Key(pad?EKeys::Gamepad_FaceButton_Left:EKeys::C);
        if(beat==12||beat==16)Key(pad?EKeys::Gamepad_FaceButton_Bottom:EKeys::N);
        if(beat==13)Key(EKeys::Three);
        if(beat==17)Key(EKeys::Two);
        if(beat==11||beat==15||beat==19){
            int page=(beat-11)/4;
            Check(ui.showArts&&ui.artPage==page&&ui.guideRank==(page==0?0:page==1?3:2)&&
                  ui.preview&&ui.preview->pilot==hero&&ui.guideLines>0&&ui.guideLines<=3,
                  TEXT("Class arts page and displayed rank"));
            Shot(*FString::Printf(TEXT("artbook%02d%s"),hero,page==0?TEXT(""):page==1?TEXT("-b"):TEXT("-c")));
        }
        if(beat==20)Key(pad?EKeys::Gamepad_FaceButton_Bottom:EKeys::N);
        if(beat==21){
            Check(ui.showArts&&!ui.artPage,TEXT("Arts wrap to first page"));
            Key(pad?EKeys::Gamepad_FaceButton_Right:EKeys::Escape);
        }
        if(beat==22)Check(ui.page==Page::Pilots&&ui.pilot==hero,TEXT("Return to inspected hero"));
    }
    // The earlier reliquary shot uses a different class, which gets only
    // the generic stats. Inspect both tiers with the actual Bone owner too.
    const int relicFrame=guideFrame-flight::NPilots*perGuide;
    if(relicFrame==0||relicFrame==6){
        auto& rack=ui.collection.rack;
        rack=flight::Arsenal{};rack.prepare();
        const uint16 piece=relicFrame?uint16(4|(19<<6)|0x8000):uint16(4|(11<<6)|(2<<4));
        Check(!rack.deposit(flight::Reliquary,piece,35)&&rack.consistent(),TEXT("Reliquary deposited in the isolated rack"));
        ui.pilot=ui.outfitHero=8;ui.back=Page::Pilots;ui.page=Page::Armory;
        ui.selectedItem=ui.vaultTab=ui.shelfPage=ui.atelierEntry=0;
        ui.access.text=relicFrame?2:0;ui.mouse=TourPoint(50,800);
    }
    if(relicFrame==4||relicFrame==10){
        const auto item=ui.collection.rack.at(ui.selectedItem);
        const auto* bank=Stage.castRig.Get();
        Check(ui.page==Page::Armory&&ui.outfitHero==8&&item.index==flight::Reliquary&&
              flight::grade(item.piece)==(relicFrame==4?2:4)&&bank&&bank->pose.model==&bank->models[8],
              TEXT("Reliquary and Necromancer in the same preview"));
        Shot(relicFrame==4?TEXT("reliquary-owner"):TEXT("reliquary-legend"));
    }
    const int identityFrame=relicFrame-12;
    if(identityFrame>=0&&identityFrame<10*flight::NPilots){
        const int hero=identityFrame/10,phase=identityFrame%10;
        if(!phase){
            flight::start(r,{},603711,hero);flight::beginAct(r);
            ui.lobby={};ui.pilot=hero;ui.page=Page::Play;ui.access={};
            ui.resetFigures();ui.pickOpen=false;ui.noticeUntil=0;ui.victoryAt=-10;
            ui.completionAt=-10;ui.quality=2;ui.mouse=TourPoint(50,800);
            InFlight=true;hold=3;
        }
        if(phase==4){
            Check(ui.page==Page::Play&&r.pilot==hero&&r.act.active,TEXT("HUD identifies current hero"));
            Shot(*FString::Printf(TEXT("hud-face-%d"),hero));
        }
        if(phase==5){InFlight=false;hold=0;ui.page=Page::Results;}
        if(phase==9){
            Check(ui.page==Page::Results&&!ui.showHistory&&r.pilot==hero,TEXT("Score table identifies current hero"));
            Shot(*FString::Printf(TEXT("score-face-%d"),hero));
        }
    }
    const int finalFrame=identityFrame-10*flight::NPilots;
    if(finalFrame==0){
        ui.access={};ui.lobby={};ui.page=Page::Tree;ui.treeHero=7;
        d.Profile.mastery[7]=6000;d.Profile.talents[7]=1|8|64;
    }
    if(finalFrame==3)Key(EKeys::Gamepad_RightThumbstick);
    if(finalFrame==6){
        Check(ui.heroSeals&&ui.treeHero==7,TEXT("Class seals open on inspected hero"));
        Shot(TEXT("hero-seals"));
    }
    if(finalFrame==8){ui.page=Page::Company;ui.lobby.camp=false;ui.lobby.seat=0;ui.lobby.pilot=0;}
    if(finalFrame==11){ui.mouse=TourPoint(381,568);Key(EKeys::LeftMouseButton);}
    if(finalFrame==14){
        Check(ui.lobby.pilot==1&&!ui.heroMenu&&!ui.lobby.ready,TEXT("Own arrow changes class once"));
        Shot(TEXT("hero-arrows"));
        ui.page=Page::Pilots;ui.pilot=3;ui.preview.Reset();
    }
    if(finalFrame==17)Key(EKeys::P);
    if(finalFrame==20)Key(EKeys::G);
    if(finalFrame==23){
        Check(ui.inCamp()&&ui.demoMode==4&&ui.lobby.pilot==3&&ui.lobby.destination==haven::Dummy,TEXT("Power guide routes to training"));
        ui.lobby.walkers[0].p={-2.15f,.32f};
    }
    if(finalFrame==28){
        Check(ui.practice&&ui.practice->pilot==3,TEXT("Showcase started for selected class"));
        Key(EKeys::Two);
    }
    if(finalFrame==33){
        Check(ui.demoMode==2&&ui.practice,TEXT("Showcase isolates power"));
        Shot(TEXT("hero-demo"));
    }
    if(finalFrame==36){
        ui.practice.Reset();ui.demoMode=0;
        ui.collection=d.collection;ui.page=Page::Home;ui.access={};StopQA();
    }
}
