bool vaultProbe=false,sawFirst=false,sawSecond=false,cashed=false;
bool stagedDown=false,sawRescue=false,visitedHelp=false,storyProbe=false,restoreProbe=false,rematched=false,observedPing=false,observedSkill=false;
double tallyTime=0;
int helpStep=0;
FGuid lastMatch;
FVoyage::Credit priorCredit;
void SoloJourneyTrial(){
    if(frame==3){
        d.Active=d.otherActive=d.singleCampaign=0;
        ui.campaign=ui.suspended=false;d.Profile.pilots=511;
        d.collection=flight::Collection{};
        ui.pilot=8;d.Pilot=8;
        d.networkPrefs=ui.networkPrefs=0;
        Handle(Action::NetworkPref); // diagnostics opt-in
    }
    if(frame==4)Key(EKeys::B);
    if(frame==6){Check(ui.inCamp()&&!Net.wire,TEXT("personal camp offline"));Key(EKeys::M);}
    if(frame==8){Check(ui.lobby.table,TEXT("solo war table"));Key(EKeys::Escape);}
    if(frame==10)Key(EKeys::B);
    if(frame==12){Check(ui.page==Page::Home,TEXT("exit personal camp"));Shot(TEXT("modes"));}
    if(frame==16)Key(EKeys::Enter);
    if(frame==25){
        Check(ui.page==Page::Pilots,TEXT("nine hero roster"));Shot(TEXT("ninth"));
    }
    if(frame==29)Key(EKeys::LeftShift);
    if(frame==37){
        Check(ui.page==Page::Abilities&&ui.focus==8,TEXT("class technique page"));
        Shot(TEXT("abilities"));
    }
    if(frame==39)Key(EKeys::Escape);
    if(frame==43){
        ui.seed=857;Handle(Action::Start);
        Check(r.pilot==8&&!r.route.active,TEXT("solo survival"));
    }
    if(frame==46)Handle(Action::Suspend);
    if(frame==48)Key(EKeys::Down);
    if(frame==50)Key(EKeys::Enter);
    if(frame==53){
        Check(ui.page==Page::Pilots&&ui.campaign,TEXT("choose campaign from home"));
        ui.seed=718;Handle(Action::Start);
    }
    if(frame==57){
        Check(ui.page==Page::Roads&&r.route.choosing,TEXT("solo campaign map"));
        Shot(TEXT("roads"));
    }
    if(frame==62)Key(EKeys::Two);
    if(frame==66){Check(r.route.trail[0]==2&&!r.route.choosing,TEXT("direct solo route"));Key(EKeys::RightMouseButton);}
    if(frame==79){
        Check(r.skill.minions[1].life>0,TEXT("summons alive"));Shot(TEXT("legion"));
    }
    if(frame==82)Key(EKeys::LeftShift);
    if(frame==90){
        Check(r.skill.uses==1&&!r.skill.minions[1].life,TEXT("Shift sacrifice"));
        r.drops=4;Grant(r,0,d.soloGranted);
        Handle(Action::Suspend);Handle(Action::SoloMode);
        Check(d.Active&&r.seed==857&&!r.route.active,TEXT("separate survival slot"));
        Handle(Action::SoloMode);
        Check(d.Active&&r.seed==718&&r.route.active&&r.skill.uses==1,TEXT("separate journey slot"));
        auto reloaded=MakeUnique<FLedger>();
        Check(reloaded->Open(true)&&reloaded->Data.Run.seed==718&&reloaded->Data.other.seed==857&&
            reloaded->Data.networkPrefs==1&&reloaded->Data.collection.latest>=0,TEXT("two saves gear and options persisted"));
        ui.noticeUntil=0;
    }
    if(frame==93){
        Check(ui.savedWave[0]&&ui.savedWave[1],TEXT("both save slots visible"));
        Shot(TEXT("twoSlots"));
    }
    if(frame==94)Key(EKeys::I);
    if(frame==98){
        Check(ui.page==Page::Armory,TEXT("open armory from home"));
        Shot(TEXT("armory"));
    }
    if(frame==103){ui.page=Page::Network;}
    if(frame==109)Shot(TEXT("netoptions"));
    if(frame==114){
        Handle(Action::Resume);
        r.nEnemies=0;r.waiting=0;r.wave=5;r.waveTime=0;r.reward=false;r.invuln=20;
    }
    if(frame==118&&r.nEnemies>0)r.enemies[0].hp=r.enemies[0].maxHp*.6f;
    if(frame==127){
        Check(r.ritual.phase==1&&r.ritual.need==1,TEXT("solo seal requirement"));
        Shot(TEXT("ritual"));
    }
    if(frame==131){
        r.ritual={};r.wave=10;r.waveTime=1;r.waiting=r.nEnemies=0;r.reward=false;
    }
    if(frame==142){
        Check(ui.page==Page::Results&&!d.Active,TEXT("campaign ending banked"));
        Shot(TEXT("ending"));
    }
    if(frame==145){ui.pilot=8;ui.page=Page::Sheet;ui.panel=1;ui.back=Page::Pilots;}
    if(frame==153)Shot(TEXT("newPower"));
    if(frame>=156&&frame<183){ui.pilot=(frame-156)/3;ui.page=Page::Sheet;ui.panel=1;ui.back=Page::Pilots;}
    if(frame==185){
        Check(ui.preview&&ui.preview->pilot==8,TEXT("all class sheets drawn"));
        Handle(Action::SoloMode);Handle(Action::Resume);
    }
    if(frame==188)Key(EKeys::Escape);
    if(frame==193){Check(ui.page==Page::Pause,TEXT("solo controls in pause menu"));Shot(TEXT("pause160"));}
    if(frame==198)Key(EKeys::Escape);
    if(frame==202){
        Check(ui.page==Page::Play,TEXT("resume from controls"));
        Handle(Action::Suspend);ui.noticeUntil=0;
        ui.page=Page::Pilots;ui.pilot=0;
    }
    if(frame>=205&&frame<385){
        const int index=(frame-205)/10, t=(frame-205)%10;
        if(t==0){
            ui.pilot=index%9;d.Options.french=index>=9;
            Key(EKeys::P);
        }
        if(t==3){
            Log(FString::Printf(TEXT("GUIDE class=%d french=%d rows=%d"),ui.pilot,int(d.Options.french),ui.guideLines));
            Check(ui.page==Page::Sheet&&ui.preview&&ui.preview->pilot==ui.pilot&&ui.guideLines>0&&ui.guideLines<=4&&!ui.powerNumbers,TEXT("two readable power cards"));
            Shot(*FString::Printf(TEXT("powers%02d"),index));
        }
        if(t==4)Key(EKeys::D);
        if(t==6){
            Check(ui.powerNumbers,TEXT("advanced values"));
            if(index==8||index==13)Shot(*FString::Printf(TEXT("values%02d"),index));
        }
        if(t==7)Key(EKeys::C);
        if(t==8){
            Check(ui.showArts&&ui.guideLines>0&&ui.guideLines<=3,TEXT("four readable class arts"));
            if(index==8||index==10||index==17)Shot(*FString::Printf(TEXT("artbook%02d"),index));
        }
        if(t==9)Key(EKeys::Escape);
    }
    if(frame==386)Key(EKeys::Escape);
    if(frame==391){Check(ui.page==Page::Home,TEXT("back from power guide"));Shot(TEXT("menuFR"));}
    if(frame==392)Key(EKeys::I);
    if(frame==394)Key(EKeys::Tab);
    if(frame==396){
        ui.focus=d.collection.blade>=0?d.collection.blade:d.collection.cloak;
        Check(ui.focus>=0,TEXT("gear slot present"));Shot(TEXT("armoryFR"));
    }
    if(frame==398)Key(EKeys::Enter);
    if(frame==400){
        Check((ui.focus<4?d.collection.blade:d.collection.cloak)==-1,TEXT("remove gear"));Key(EKeys::Enter);
    }
    if(frame==402){
        Check((ui.focus<4?d.collection.blade:d.collection.cloak)==ui.focus,TEXT("equip gear"));Key(EKeys::Escape);
    }
    if(frame==405)Key(EKeys::Enter);
    if(frame==409){
        Check(InFlight&&!r.route.active&&r.seed==857,TEXT("resume survival from home"));
        Key(EKeys::Escape);
    }
    if(frame==411){
        Check(ui.page==Page::Pause,TEXT("resumed hero pauses"));
        flight::start(r,d.Profile,123,4);ui.pilot=4;r.path=3;
        Key(EKeys::P);
    }
    if(frame==415){
        const auto stats=flight::powerStats(r);
        Check(ui.page==Page::Sheet&&ui.panel==1&&stats.finish==4*stats.damage&&ui.guideLines<=4,TEXT("evolved Paladin power in pause"));
        Shot(TEXT("evolved"));
    }
    if(frame==416)Key(EKeys::D);
    if(frame==419){Check(ui.powerNumbers,TEXT("live evolution details"));Shot(TEXT("evolvedDetails"));}
    if(frame==421){
        ui.page=Page::Play;ui.inspectPowers=false;
        flight::start(r,d.Profile,57,5);r.level=4;r.xp=r.need;
    }
    if(frame==432){
        Check(ui.page==Page::Draft&&r.gift==flight::Calling,TEXT("specialization draft"));
        Shot(TEXT("specialization"));
    }
    if(frame==435)Key(EKeys::Two);
    if(frame==437)Key(EKeys::Enter);
    if(frame==440){
        Check(r.spec==2&&r.level==5&&ui.page==Page::Play,TEXT("specialization replaces duplicate level prompt"));
    }
    if(frame==444){
        Check(r.spec==2&&!r.reward,TEXT("specialization confirmed"));
        d.soloGranted=0;d.trophies=ui.trophies=d.charm=ui.charm=0;
        flight::start(r,d.Profile,57,5);r.wave=2;flight::embark(r);flight::takeRoad(r,0);
        ui.page=Page::Play;ui.campaign=true;ui.pilot=d.Pilot=5;ui.noticeUntil=0;
        d.singleCampaign=1;d.Active=1;InFlight=true;
    }
    if(frame==456){
        Check(r.vault.room==1&&flight::valid(r),TEXT("chamber entered"));Shot(TEXT("depths"));
    }
    if(frame==460){
        r.p=flight::vaultChest(r);r.nEnemies=r.waiting=0;
        for(int i=0;i<40;++i)flight::step(r,{});
        Check(r.vault.opened&&r.vault.stake==2&&!d.soloGranted,TEXT("hidden chest at risk"));
    }
    if(frame==466)Shot(TEXT("sigils"));
    if(frame==470){
        r.p=flight::vaultPad(flight::vaultKey(r));
        for(int i=0;i<67;++i)flight::step(r,{});
        Check(r.vault.solved!=0,TEXT("solo glyph puzzle"));
        r.p=flight::vaultGate(r);
        for(int i=0;i<38;++i)flight::step(r,{});
        ui.page=Page::Roads;
    }
    if(frame==483){
        Check(r.route.choosing&&r.vault.room==1,TEXT("extract or descend"));Shot(TEXT("threshold"));
    }
    if(frame==485){
        Handle(Action::Suspend);
        auto ledger=MakeUnique<FLedger>();
        Check(ledger->Open(true)&&ledger->Data.Run.route.choosing&&ledger->Data.Run.vault.stake==2&&!ledger->Data.soloGranted,TEXT("unbanked loot saved"));
        Handle(Action::Resume);
    }
    if(frame==488)Key(EKeys::One);
    if(frame==492){
        Check(!r.vault.room&&d.soloGranted==r.drops&&r.drops>=2&&r.coins>=12,TEXT("extraction credited"));
        auto before=d.collection;
        Grant(r,0,d.soloGranted);
        Check(!FMemory::Memcmp(&before,&d.collection,sizeof(before)),TEXT("duplicate extraction ignored"));
        flight::start(r,d.Profile,712,5);r.wave=5;d.soloGranted=0;d.singleCampaign=0;
        ui.page=Page::Play;ui.campaign=false;ui.noticeUntil=0;
    }
    if(frame==499){
        Check(r.vault.entrance>0&&r.nEnemies>0,TEXT("guardian reveal"));Shot(TEXT("arrival"));
    }
    if(frame==503&&r.nEnemies){
        r.vault.entrance=0;r.enemies[0].hp=r.enemies[0].maxHp*.41f;
        r.p=flight::pillar(0);r.dashTime=.12f;
    }
    if(frame==518){
        Check((r.vault.broken&1)&&r.vault.awakened,TEXT("pillar and second form"));Shot(TEXT("awakening"));
    }
    if(frame==521&&r.nEnemies)r.enemies[0].hp=0;
    if(frame==528){
        Check(d.trophies==1,TEXT("guardian trophy received"));
        Handle(Action::Suspend);ui.noticeUntil=0;
        ui.page=Page::Armory;ui.back=Page::Home;
    }
    if(frame==531||frame==533||frame==535)Key(EKeys::Tab);
    if(frame==538){ui.focus=0;Key(EKeys::Enter);}
    if(frame==543){
        auto ledger=MakeUnique<FLedger>();
        Check(ledger->Open(true)&&ledger->Data.charm==1&&d.charm==1&&!r.charm,TEXT("trophy saved and current run unchanged"));
        Shot(TEXT("trophies"));
    }
    if(frame==548){
        d.Options.french=0;InFlight=true;Stage.streaks.Reset();ui.pilot=8;
        flight::start(r,d.Profile,823,8);
        r.reward=true;r.perks[45]=2;r.perks[27]=1;r.choice[0]=38;r.choice[1]=45;r.choice[2]=27;
        ui.page=Page::Draft;ui.focus=0;ui.noticeUntil=0;
    }
    if(frame==564){ui.focus=0;Shot(TEXT("need-lightning"));}
    if(frame==569){r.perks[7]=1;ui.focus=0;Shot(TEXT("has-lightning"));}
    if(frame==575){ui.focus=1;Shot(TEXT("burn-card"));}
    if(frame==581){ui.focus=2;Shot(TEXT("focus-card"));}
    if(frame==587){d.Options.french=1;ui.focus=0;}
    if(frame==594){ui.focus=0;Shot(TEXT("burn-fr"));}
    if(frame==598){
        d.Options.french=0;ui.page=Page::Play;ui.campaign=false;
        flight::start(r,d.Profile,821,8);r.spec=1;
        r.waveTime=1;r.waiting=20;r.spawn=30;r.fire=20;r.stage=2;
        r.nEnemies=r.serial=4;
        for(int i=0;i<4;++i){
            auto& e=r.enemies[i];e.p={i==0?2.f:5.f,float(3*i-3)};
            e.uid=i+1;e.warn=10;e.hp=e.maxHp=5000;
        }
        r.hp=28;r.shield=12;r.frenzy=3;cast=true;
    }
    if(frame==608)Shot(TEXT("minion-walk"));
    if(frame==630)Shot(TEXT("minion-hit"));
    if(frame==636)Shot(TEXT("before-aura"));
    if(frame==638){r.perks[45]=r.perks[57]=1;r.pulse=0;dash=true;}
    if(frame==641)Shot(TEXT("lightning"));
    if(frame==648)Shot(TEXT("after-aura"));
    if(frame==655)skill=true;
    if(frame==664)Shot(TEXT("bone-lord"));
    if(frame==672){
        InFlight=false;d.Active=0;d.singleCampaign=1;ui.campaign=true;
        d.collection.endings=0x502;ui.collection=d.collection;
        ui.pilot=8;ui.page=Page::Pilots;ui.noticeUntil=0;d.Options.french=1;
    }
    if(frame==688)Key(EKeys::Enter);
    if(frame==700){
        Check(ui.vigil==Action::Start,TEXT("victory unlocked campaign selection"));
        ui.focus=3;Shot(TEXT("ascension"));
    }
    if(frame==712)Key(EKeys::Four);
    if(frame==718){
        Check(r.route.tier==3&&ui.page==Page::Roads,TEXT("selected hardest tier"));
        r.wave=3;r.route.completed=2;r.route.trail[0]=1;r.route.trail[1]=2;
    }
    if(frame==720)Key(EKeys::J);
    if(frame==723){Check(ui.journalOpen,TEXT("journey journal"));Shot(TEXT("journal190"));}
    if(frame==724)Key(EKeys::Escape);
    if(frame==726)Shot(TEXT("fort"));
    if(frame==737)Key(EKeys::One);
    if(frame==745){
        Check(r.gift==flight::Caravan&&ui.page==Page::Draft,TEXT("solo trader"));
        Shot(TEXT("lamps"));
        Handle(Action::Suspend);Handle(Action::Resume);
    }
    if(frame==762)Key(EKeys::Two);
    if(frame==764)Key(EKeys::Enter);
    if(frame==768){
        auto book=MakeUnique<FLedger>();
        Check(r.route.sigils==2&&book->Open(true)&&book->Data.Run.route.sigils==2&&r.gift!=flight::Caravan,TEXT("merchant receipt persisted"));
        flight::start(r,d.Profile,123,8);flight::embark(r,3);
        r.wave=4;r.route.completed=3;r.route.flags=3;r.route.trail[0]=r.route.trail[2]=1;r.route.trail[1]=2;
        ui.page=Page::Roads;ui.focus=2;
    }
    if(frame==782)Shot(TEXT("star-road"));
    if(frame==789)Key(EKeys::Three);
    if(frame==805){
        Check(r.route.trail[3]==3&&r.route.event==5,TEXT("third route keyboard choice"));
        Shot(TEXT("star-marks"));
    }
    if(frame==812){
        r.wave=10;r.route.trail[9]=3;r.nEnemies=r.waiting=r.nZones=r.nShots=0;
        r.reward=false;r.gift=flight::Normal;r.waveTime=10;r.rest=0;
        d.Options.french=0;ui.page=Page::Play;
    }
    if(frame==824){
        Check(r.route.ending==4&&ui.page==Page::Results&&(d.collection.endings&0x810)==0x810,TEXT("victory and ending recorded"));
        Shot(TEXT("stars-end"));
    }
    if(frame==835){
        InFlight=true;ui.page=Page::Draft;ui.previewCard=-1;ui.noticeUntil=0;
        flight::start(r,d.Profile,835,8);
        r.reward=true;r.perks[38]=2;r.perks[7]=1;r.choice[0]=38;r.choice[1]=45;r.choice[2]=27;
    }
    if(frame==838)Key(EKeys::Two);
    if(frame>=841&&frame<868){
        const float scale=FMath::Min(ui.output.X/1600.f,ui.output.Y/900.f);
        const FVector2D mouse=frame<849?FVector2D(155,301):FVector2D(516,239);
        ui.mouse=FVector2D(.5*ui.output.X,.5*ui.output.Y)+(mouse-FVector2D(800,450))*scale;
    }
    if(frame==846){
        Check(ui.focus==0&&ui.previewCard==1&&ui.glossaryMask==13,TEXT("border hover shows all three effects without changing pick"));
        Shot(TEXT("preview-rank"));
    }
    if(frame==855){
        Check(ui.focus==0&&ui.previewCard==1&&ui.glossaryMask==1,TEXT("single Burn symbol isolates definition"));
        Shot(TEXT("single-burn"));
    }
    if(frame==858)Key(EKeys::Right);
    if(frame==864){
        Check(ui.focus==1&&ui.previewCard==1&&ui.glossaryMask==1,TEXT("keyboard takes precedence over stationary pointer"));
        Shot(TEXT("keyboard-rank"));
    }
    if(frame==869){
        ui.page=Page::Play;ui.previewCard=-1;
        flight::start(r,d.Profile,836,8);
        r.waiting=uint16_t(flight::waveSize(r));r.waveTime=13;r.stage=2;r.event=1;r.eventTime=flight::EventDuration;r.delay=3;
        r.zones[r.nZones++]={r.p,{},3,1.55f,1.55f,flight::Blast,-1};
    }
    if(frame==877){
        Check(ui.lastEvent==1&&r.nZones>0,TEXT("event banner during incoming impact"));
        Shot(TEXT("floor-warning"));
    }
    if(frame==881)r.eventTime=.01f;
    if(frame==888){
        Check(ui.lastEvent==-1&&ui.endedEvent==1&&ui.eventUntil>ui.time,TEXT("event end banner"));
        Shot(TEXT("floor-ended"));
    }
    if(frame==895){
        flight::start(r,d.Profile,842,8);
        r.reward=true;r.line.ranks[0]=1;r.choice[0]=60;r.choice[1]=61;r.choice[2]=63;
        ui.page=Page::Draft;ui.noticeUntil=0;d.Options.french=0;
    }
    if(frame==903){ui.focus=1;Shot(TEXT("class-arts"));}
    if(frame==908){d.Options.french=1;ui.focus=0;}
    if(frame==914){Shot(TEXT("arts-fr"));Key(EKeys::Two);}
    if(frame==917)Key(EKeys::Enter);
    if(frame==921){
        Check(r.stack(60)==1&&r.stack(61)==1&&ui.page==Page::Play,TEXT("class pick preserves complementary art"));
        cast=true;
    }
    if(frame==924){
        r.line.nodes[0]={{r.p.x+3,r.p.y+2},8};
        r.line.nodes[1]={{r.p.x-3,r.p.y-2},8};
    }
    if(frame==927)Shot(TEXT("bones"));
    if(frame==930)Handle(Action::Suspend);
    if(frame==932){
        auto ledger=MakeUnique<FLedger>();
        Check(ledger->Open(true)&&ledger->Data.Run.stack(61)==1&&ledger->Data.Run.stack(60)==1,TEXT("saved both class cards"));
        ui.page=Page::Armory;ui.back=Page::Home;ui.noticeUntil=0;
    }
    if(frame==935||frame==937||frame==939)Key(EKeys::Tab);
    if(frame==942){ui.focus=6;d.trophies=ui.trophies=255;}
    if(frame==946){Shot(TEXT("heirlooms-fr"));Key(EKeys::Enter);}
    if(frame==950){d.Options.french=0;ui.focus=5;}
    if(frame==956){
        auto ledger=MakeUnique<FLedger>();
        Check(ledger->Open(true)&&ledger->Data.charm==7&&d.charm==7&&r.charm==0,TEXT("new trophy saved without changing suspended run"));
        Shot(TEXT("heirlooms"));
    }
    if(frame==962){InFlight=false;StopQA();}
}
void VaultPeerTest(double now){
    auto& c=ui.lobby;
    auto& v=Net.view;
    if(v.reward)Net.Choose(0);
    if(frame%144==0)Log(FString::Printf(TEXT("DEPTH room=%d waiting=%d enemies=%d occupied=%d solved=%d drops=%d"),v.vault.room,int(v.waiting),v.nEnemies,v.vault.occupied,v.vault.solved,v.drops));
    if(v.vault.room==1&&v.vault.required==2)sawFirst=true;
    if(v.vault.room==2&&v.vault.stake>=1)sawSecond=true;
    if(v.route.choosing&&!cashed)Net.Choose(v.vault.room==1?1:0);
    if(!cashed&&sawSecond&&!v.vault.room&&v.drops>=3){
        cashed=true;tallyTime=now;
        Check(sawFirst&&v.route.trail[1]==1&&v.coins>=18,TEXT("shared dungeon puzzle and extraction"));
    }
    if(c.host&&cashed&&now-tallyTime>2){
        LeaveParty();done=true;
    }
    if(now-combatAt>85){
        Check(false,TEXT("vault timeout"));StopQA();
    }
}
void JourneyPeerTest(double now){
    auto& c=ui.lobby;
    auto& v=Net.view;
    double age=now-combatAt;
    if(!lastMatch.IsValid()){
        lastMatch=Net.match;
        Check(v.route.active&&v.pilot==(peerTest==1?8:5),TEXT("campaign heroes"));
        if(restoreProbe){
            Check(v.route.trail[0]!=0&&v.seconds>=3&&v.skill.uses>0,TEXT("host checkpoint resumed with class techniques"));
            if(peerTest==2&&FParse::Param(FCommandLine::Get(),TEXT("LegacyCheckpoint"))){
                // Exercise a guest whose loadout changed after the initial handshake.
                setTrialKit(true);
                c.kits[v.pilot]=flight::training(d.Profile,v.pilot);
            }
            int previous=priorCredit.kills,received=d.Profile.kills-initialKills;
            Log(FString::Printf(TEXT("CREDIT before=%d snapshot=%d delta=%d"),previous,v.kills,received));
            Check(priorCredit.match==Net.match&&received==FMath::Max(0,v.kills-previous),TEXT("only uncredited kills on load"));
        }
    }
    if(lastMatch!=Net.match){
        if(!rematched){
            Check(v.route.choosing&&v.wave==1&&!v.kills,TEXT("unanimous rematch in same room"));
            Check(matchesKit(flight::training(v),true),TEXT("rematch applies new personal training"));
            rematched=true;tallyTime=now;
        }
        if(c.host&&now-tallyTime>1){LeaveParty();done=true;}
        return;
    }
    if(c.finished){
        if(!tallyTime){
            tallyTime=now;
            Check(c.scores[0].damage>0&&c.scores[1].damage>0&&ui.page==Page::Results,TEXT("personal score table"));
            if(c.host&&FParse::Param(FCommandLine::Get(),TEXT("PartyPreview")))Shot(TEXT("tally"));
        }
        if(now-tallyTime>1&&!c.again)Handle(Action::Rematch);
        return;
    }
    if(v.route.choosing){
        if(age>(c.host?.3:1.4))Net.Choose(c.seat);
        return;
    }
    if(v.reward)Net.Choose(0);
    // A draft can interrupt online help. Replay from the party panel in that
    // case, and count the visit only after the complete round trip.
    if(!restoreProbe&&c.host&&v.seconds>=3&&!v.reward&&!visitedHelp){
        const bool render=FParse::Param(FCommandLine::Get(),TEXT("PartyPreview"));
        if(!c.help){
            helpStep=0;
            Key(EKeys::Escape);Check(c.help,TEXT("online menu opened"));
            if(render)Shot(TEXT("partyHelp"));
        }else if(!render){
            Key(EKeys::Escape);visitedHelp=!c.help;
        }else switch(helpStep++){
        case 0:Key(EKeys::P);break;
        case 2:
            Check(ui.inspectPowers&&ui.guideLines>0&&ui.guideLines<=4,TEXT("live co-op power details"));
            Key(EKeys::Escape);break;
        case 3:
            Check(!ui.inspectPowers,TEXT("return from online power details"));
            Key(EKeys::G);break;
        case 5:
            Check(ui.partyGuide,TEXT("online guide opened"));
            Key(EKeys::Five);break;
        case 7:
            Check(ui.page==Page::Play&&ui.partyGuide&&ui.guideSection==4&&ui.guideWrap>0&&ui.guideWrap<=2,TEXT("co-op guide inside live menu"));
            Shot(TEXT("partyGuide"));break;
        case 8:Key(EKeys::Escape);break;
        case 9:
            Check(c.help&&!ui.partyGuide,TEXT("guide returned to party menu"));
            Key(EKeys::Escape);visitedHelp=!c.help;
            Check(visitedHelp,TEXT("online menu resumed"));break;
        default:break;
        }
    }
    if(!restoreProbe&&v.seconds>=1&&c.pingId==0&&peerTest==2){c.marker={3,2};++c.pingId;}
    observedPing|=c.pingTime>0&&c.pingOwner==1;
    observedSkill|=v.skill.uses>0;
    if(c.host&&!restoreProbe&&!stagedDown&&v.seconds>=6&&!v.reward){
        stagedDown=true;Net.TrialDown();
    }
    if(!restoreProbe&&!sawRescue&&c.rescues[0].progress>.75f){
        sawRescue=true;
        if(c.host&&FParse::Param(FCommandLine::Get(),TEXT("PartyPreview")))Shot(TEXT("rescue"));
    }
    if(c.host&&!restoreProbe&&v.seconds>=9&&!v.reward){
        Check(sawRescue&&!v.dead&&c.scores[1].rescues==1,TEXT("guest revived host over LAN"));
        Check(visitedHelp&&!c.help&&observedPing&&observedSkill&&v.route.trail[0]>0&&age<30,TEXT("automatic draw marker and skill"));
        Log(FString::Printf(TEXT("ROUTE %d"),v.route.trail[0]));
        LeaveParty();done=true;
    }
    if(c.host&&restoreProbe&&age>2&&!v.reward&&!v.dead)Net.TrialDefeat();
}
