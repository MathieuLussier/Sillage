#include "ExpeditionTrial.inl"
#include "GuideTrial.inl"
#include "LobbyTrial.inl"
int peerTest=0,partySize=2,initialKills=0,prevMask=-1;
double startedAt=0,combatAt=0,droppedAt=0;
bool fateProbe=false,fateShop=false,fateRoad=false,fateDone=false;
int returnProbe=0,councilProbe=0;
bool editSnap=false;
bool guardianTrial=false,offerSnap=false,lanesSeen=false,entranceSeen=false,shatterSeen=false;
bool shardSeen=false,fenTrial=false,fenPaid=false,trialSent=false,trialSeen=false;
int lootStep=0;
int fenSteps=0,fenSkill=-1,fenPickStep=0;
bool fenLearned=false,fenGuestDown=false;
bool effectsTrial=false,burstShot=false,iceShot=false,priorShield=false;
int blastsSeen=0,arcsSeen=0,iceSeen=0,prisonsSeen=0;
bool epicProbe=false,attempted=false,returned=false,missing=false,done=false;
int entryHero=-1,entryTerrain=0;
FString LobbyFile()const{return FPaths::ProjectSavedDir()/(peerTest==2&&FParse::Param(FCommandLine::Get(),TEXT("SimLag"))?TEXT("BancEssai/DelayRoom.txt"):TEXT("BancEssai/Room.txt"));}
int directoryPhase=0,firstChoice=-1,firstSlot=-1,savedPick=-1;
double retrySearch=0,voteStarted=0;
uint32 lastDraft=0;
bool verifiedPick=false,timedOut=false,moved=false,attacked=false,castSeen=false;
// Give each isolated profile a distinct path, including high talent bits, and purchases.
// The original run must ignore any profile edits during an absence.
flight::Training trialKit(bool changed=false)const{
    if(changed)return {1u<<3,1,2};
    switch(peerTest){
    case 1:return {(1u<<0)|(1u<<12),1042,4};
    case 2:return {(1u<<1)|(1u<<5)|(1u<<19),2084,4};
    case 3:return {1u<<4,73,4};
    default:return {(1u<<8)|(1u<<10),3,2};
    }
}
void setTrialKit(bool changed=false){
    const auto kit=trialKit(changed);
    auto& profile=d.Profile;
    const int id=ui.lobby.pilot;
    profile.mastery[id]=FMath::Max(1200,profile.mastery[id]);
    profile.talents[id]=kit.talents;
    for(int i=0;i<flight::NMeta;++i)profile.meta[i]=(kit.forge>>i)&1u;
}
bool matchesKit(flight::Training actual,bool changed=false)const{
    const auto expected=trialKit(changed);
    return actual.forge==expected.forge&&actual.talents==expected.talents;
}
// Isolated two-player checkpoint. Each seat wears a different copy, then
// changes its current copy before returning. The former one must appear in
// the saved preview, the training dummy and the first snapshot in combat.
bool stampProbe=false;
int stampVisit=0;
static void stampOutfit(flight::Arsenal& rack,int pilot,int seat,bool changed){
    rack={};rack.prepare();
    const int slot=seat==1?4:5;
    const int house=changed?2:seat==1?1:3;
    rack.deposit(flight::gearIndex(slot,house),uint16(house|(19<<6)|0x8000),932+seat+100*int(changed));
    rack.assign(pilot,0,slot);
}
bool sameStamp(const flight::Loadout& gear,const flight::Imprint& imprint)const{
    flight::Arsenal rack{};
    const int hero=peerTest==1?8:5;
    stampOutfit(rack,hero,peerTest,false);
    const auto correct=rack.imprint(hero);
    const auto kit=rack.kit(hero);
    return imprint.schema==1&&imprint.sound(gear)&&!FMemory::Memcmp(&correct,&imprint,sizeof(correct))&&
        !FMemory::Memcmp(&gear,&kit,sizeof(kit));
}
bool inspectSavedStamp(){
    auto& c=ui.lobby;
    if(!stampProbe||!restoreProbe||c.playing||c.mask!=3||stampVisit>=8)return false;
    c.ready=false;
    if(stampVisit==0){
        Check(c.resume&&sameStamp(c.savedGear,c.savedImprint)&&!sameStamp(c.gear,c.imprint),
            TEXT("Saved copy received instead of current copy"));
        c.camp=true;c.table=false;
        Handle(sail::Action::Practice);
    }
    if(stampVisit==2){
        Check(ui.practice&&sameStamp(ui.practice->gear,ui.practice->imprint),
            TEXT("Resumed dummy uses original inscriptions"));
        Shot(TEXT("restore-dummy"));
    }
    if(stampVisit==3){
        ui.practice.Reset();c.camp=false;
        ui.inspectPowers=true;ui.powerNumbers=false;ui.showArts=false;
    }
    if(stampVisit==6){
        Check(ui.inspectPowers&&ui.preview&&sameStamp(ui.preview->gear,ui.preview->imprint),
            TEXT("Resumed power page uses original inscriptions"));
        Shot(TEXT("restore-powers"));
    }
    if(stampVisit==7)ui.inspectPowers=false;
    ++stampVisit;
    return true;
}
void ValidateParty(){
    Check(matchesKit(flight::training(Net.view)),TEXT("own forge and talents retained"));
    if(peerTest>1){
        Check(Net.Blends()>5,TEXT("interpolated frames"));
        Check(Net.MonsterBlends()>5,TEXT("monster interpolation by ID"));
        Log(FString::Printf(TEXT("INTERPOLATION frames=%u monsters=%u repaired=%u"),Net.Blends(),Net.MonsterBlends(),Net.Repairs()));
    }
    Check(moved,TEXT("teammate movement replicated"));
    Check(attacked,TEXT("teammate attack replicated"));
    Check(castSeen,TEXT("teammate cast replicated"));
    Check(verifiedPick,TEXT("individual upgrade received"));
    if(partySize==4&&!Net.view.act.active)Check(timedOut,TEXT("automatic choice after 45s"));
}
void TestEnd(){
    if(done)return;
    Log(TEXT("NETWORK ")+Net.error);
    if(fateProbe)Check(fateDone&&Net.error.Contains(TEXT("Host left")),TEXT("guest kept personal token and shared path"));
    else if(fenTrial)Check(lootStep==4&&shardSeen&&trialSeen&&fenSteps==14&&fenPaid&&fenLearned&&Net.error.Contains(TEXT("Host left")),TEXT("guest bell phases, receipt and exit"));
    else if(guardianTrial)Check(entranceSeen&&lanesSeen&&shatterSeen&&Net.error.Contains(TEXT("Host left")),TEXT("guest guardian entrance and frost contact"));
    else if(effectsTrial)Check(blastsSeen==3&&arcsSeen==3&&iceSeen>0&&prisonsSeen==int(priorShield)&&Net.error.Contains(TEXT("Host left")),TEXT("guest effects and host exit"));
    else if(peerTest==5)Check(Net.error.Contains(TEXT("4/4")),TEXT("fifth rejected"));
    else if(lobbyProbe)Check(combatAt>0&&Net.error.Contains(TEXT("L’hôte est parti")),TEXT("lobby trial host exit"));
    else if(vaultProbe)Check(cashed&&Net.error.Contains(TEXT("Host left")),TEXT("guest banked loot and returned"));
    else if(storyProbe){
        if(!restoreProbe)Check(sawRescue&&ui.lobby.scores[1].rescues==1,TEXT("guest confirmed rescue"));
        Check(Net.error.Contains(TEXT("Host left"))&&(restoreProbe?rematched:observedPing&&observedSkill),TEXT("journey group exit"));
        Log(FString::Printf(TEXT("ROUTE %d"),Net.view.route.trail[0]));
    }else{
        if(combatAt)ValidateParty();
        Check(peerTest>1&&combatAt>0&&Net.error.Contains(partySize==4?TEXT("unreachable"):TEXT("Host left")),TEXT("host loss"));
        const auto& confirmed=Net.Confirmed();
        const auto& profile=d.Profile;
        Log(FString::Printf(TEXT("CREDIT displayed=%d confirmed=%d delta=%d"),Net.view.kills,confirmed.kills,profile.kills-initialKills));
        Check(confirmed.kills>0&&confirmed.casts>0&&profile.kills-initialKills==confirmed.kills,TEXT("shared combat and exact credit"));
        auto disk=MakeUnique<FLedger>();
        const auto& saved=disk->Data;
        Check(disk->Open(true)&&saved.Profile.kills==profile.kills&&saved.Profile.coins==profile.coins&&
            saved.Profile.mastery[confirmed.pilot]==profile.mastery[confirmed.pilot]&&
            saved.sessions[0].match==Net.match&&saved.sessions[0].kills==confirmed.kills&&
            saved.sessions[0].coins==confirmed.coins,TEXT("final progression and watermark on disk"));
        if(partySize==4)Check(Net.view.act.active?Net.view.act.progress[1]>0:Net.view.wave>=2,TEXT("client progress"));
        if(partySize==2){
            Log(FString::Printf(TEXT("REJOIN hero=%d expected=%d terrain=%d"),Net.view.pilot,entryHero,flight::crossing(Net.view.act)));
            Check(returned&&entryHero>=0&&Net.view.pilot==entryHero,TEXT("rejoined with same hero"));
            Check(entryHero>=0&&matchesKit(flight::training(d.Profile,entryHero),true)&&matchesKit(flight::training(Net.view)),TEXT("rejoin ignores profile edits"));
            int resumedStudy=0;
            if(FParse::Value(FCommandLine::Get(),TEXT("ExpectCrossing="),resumedStudy))
                Check(entryTerrain>0&&flight::crossing(Net.view.act)==entryTerrain,TEXT("Rejoin retains host terrain"));
            Check(savedPick>=0&&Net.view.stack(savedPick)!=0,TEXT("upgrade retained after reconnect"));
        }
    }
    done=true;
}
void DirectoryPairTrial(){
    FString value;FGuid nonce;
    if(!FParse::Value(FCommandLine::Get(),TEXT("DirectoryPair="),value)||!FGuid::ParseExact(value,EGuidFormats::Digits,nonce)||!nonce.IsValid()){
        Check(false,TEXT("missing directory fixture"));StopQA();return;
    }
    auto& c=ui.lobby;
    const bool host=peerTest==91;
    const auto file=FPaths::ProjectSavedDir()/TEXT("BancEssai")/nonce.ToString();
    auto signal=[&](const TCHAR* suffix){return FFileHelper::SaveStringToFile(TEXT("1"),*(file+suffix));};
    auto seen=[&](const TCHAR* suffix){return IFileManager::Get().FileExists(*(file+suffix));};
    if(FPlatformTime::Seconds()-startedAt>52||!c.listingError.IsEmpty()){
        Log(FString::Printf(TEXT("DIRECTORY stage=%d scans=%d filtered=%d error=%s"),directoryPhase,c.scans,c.ignored,*c.listingError));
        Check(false,TEXT("pair timeout or error"));if(Net.wire)LeaveParty();StopQA();return;
    }
    if(frame==10){d.Options.french=host;if(!host)Key(EKeys::J);}
    if(frame==18){
        if(host){
            c.campaign=true;c.resume=c.wantPublic=false;ui.collection.endings=0;
            Handle(Action::Host);
        }else Check(ui.page==Page::Browser,TEXT("join shortcut opened browser"));
    }
    if(frame<20)return;
    if(host){
        if(!directoryPhase&&ui.page==Page::Lobby&&!c.pending&&seen(TEXT(".empty"))){
            Check(!c.open&&!c.local&&c.host,TEXT("explicit private online lobby"));
            Key(EKeys::V);directoryPhase=1;
        }else if(directoryPhase==1&&c.open&&c.indexVerified){
            Check(true,TEXT("public ticket verified against Epic index"));
            Shot(TEXT("public-camp"));directoryPhase=2;
        }else if(directoryPhase==2&&seen(TEXT(".listed"))){
            Key(EKeys::V);directoryPhase=3;
        }else if(directoryPhase==3&&!c.open&&!c.listing&&seen(TEXT(".hidden"))){
            Check(true,TEXT("private revocation confirmed by independent browser"));
            LeaveParty();StopQA();
        }
    }else if(ui.page==Page::Browser&&!c.searching&&c.scans){
        if(!directoryPhase&&c.rows.IsEmpty()){
            Check(signal(TEXT(".empty")),TEXT("browser searched before advertising"));
            directoryPhase=1;
        }else if(directoryPhase==1&&c.rows.Num()==1){
            const auto& row=c.rows[0];
            Check(row.host==TEXT("Hero91")&&row.mode==1&&row.seats==1&&row.route.Len()>60,TEXT("auto refresh discovered host with seat mode and route"));
            Shot(TEXT("public-list"));lastDraft=c.scans;Key(EKeys::R);directoryPhase=2;
        }else if(directoryPhase==2&&uint32(c.scans)>lastDraft&&c.indexFallback&&c.rows.Num()==1){
            Check(signal(TEXT(".listed")),TEXT("manual refresh recovered via alternate Epic index"));
            directoryPhase=3;
        }else if(directoryPhase==3&&c.rows.IsEmpty()){
            Check(signal(TEXT(".hidden")),TEXT("private listing disappeared without reopening browser"));
            Shot(TEXT("public-empty"));directoryPhase=4;
        }else if(directoryPhase==4){
            Handle(Action::Leave);StopQA();
        }
    }
}
void PartyTest(){
    if(peerTest==91||peerTest==92){DirectoryPairTrial();return;}
    if(peerTest==94){GuideTrial();return;}
    if(peerTest==95){SoloJourneyTrial();return;}
    if(peerTest==97){
        if(frame==5){
            if(FParse::Param(FCommandLine::Get(),TEXT("CheckQuality"))){
                Check(ui.quality==0,TEXT("quality restored"));StopQA();return;
            }
            ui.page=Page::Options;ui.quality=2;
        }
        if(frame==10)Key(EKeys::E);
        if(frame==11){ui.focus=3;Key(EKeys::Right);}
        if(frame==12)Key(EKeys::F5);
        if(frame==20){Check(ui.quality==0&&Stage.quality==0,TEXT("low quality selected"));Shot(TEXT("quality"));}
        if(frame==28)StopQA();
        return;
    }
    if(peerTest==96){
        if(frame==10)Key(EKeys::J);
        // An offscreen client can draw 110 frames before the first reply.
        // Require one completed search and the picker before testing Back.
        if(!directoryPhase&&frame>12){
            const auto& browser=ui.lobby;
            if(!browser.searching||FPlatformTime::Seconds()-startedAt>30){
                Log(FString::Printf(TEXT("BROWSER scans=%d pending=%d error=%d"),browser.scans,int(browser.searching),int(!browser.listingError.IsEmpty())));
                Check(ui.page==Page::Browser&&browser.scans>0&&!browser.searching&&browser.listingError.IsEmpty(),
                      TEXT("open public browser"));
                Shot(TEXT("browser"));directoryPhase=frame;
            }
        }
        if(directoryPhase&&frame==directoryPhase+6)Key(EKeys::Escape);
        if(directoryPhase&&frame==directoryPhase+10){Check(ui.page==Page::Home&&!ui.lobby.pending,TEXT("browser back"));StopQA();}
        return;
    }
    if(peerTest==98){
        if(frame==25)Shot(TEXT("coop-home"));
        if(frame==30){setTrialKit();ui.lobby.campaign=true;Handle(Action::Local);}
        if(frame==45){Check(ui.page==Page::Lobby,TEXT("open LAN room"));Shot(TEXT("coop-menu"));}
        if(frame==46)Key(EKeys::P);
        if(frame==49){Check(ui.inspectPowers&&ui.preview&&ui.preview->pilot==ui.lobby.pilot&&matchesKit(flight::training(*ui.preview)),TEXT("power details in party setup"));Key(EKeys::Escape);}
        if(frame==52)ui.lobby.resume=false;
        if(frame==55)Check(ui.lobby.campaign,TEXT("host selected campaign"));
        if(frame==72){Check(ui.page==Page::Lobby&&!ui.lobby.pending&&ui.lobby.campaign,TEXT("LAN lobby"));Shot(TEXT("coop-room"));}
        if(frame==73)Check(!ui.inCamp(),TEXT("direct lobby"));
        if(frame==74)Key(EKeys::Right);
        if(frame==77)Key(EKeys::P);
        if(frame==80){
            Check(ui.inspectPowers&&ui.preview&&ui.preview->pilot==3&&
                ui.preview->talents==d.Profile.talents[3]&&flight::training(*ui.preview).forge==trialKit().forge,
                TEXT("lobby hero switch refreshes training"));
            Key(EKeys::Escape);
        }
        if(frame==86)Key(EKeys::Enter);
        if(frame==87)Check(ui.lobby.ready,TEXT("ready"));
        if(frame==88)Key(EKeys::B);
        if(frame==91){Check(ui.inCamp(),TEXT("visit camp"));Shot(TEXT("room-camp"));Key(EKeys::B);}
        if(frame==94)Check(ui.page==Page::Lobby&&!ui.inCamp(),TEXT("back in lobby"));
        if(frame==95)Key(EKeys::Escape);
        if(frame==97){
            Check(ui.page==Page::Home&&!Net.wire,TEXT("lobby exit"));
            ui.back=Page::Home;ui.page=Page::Workshop;
        }
        if(frame==99)ui.focus=13;
        if(frame==101){
            Check(ui.page==Page::Workshop&&ui.focus==13,TEXT("shared Forge preview"));
            Shot(TEXT("forge-shared"));
        }
        if(frame==103){ui.focus=18;d.Options.french=1;}
        if(frame==106){
            Check(ui.page==Page::Workshop&&ui.focus==18,TEXT("personal Forge preview"));
            Shot(TEXT("forge-personal"));
        }
        if(frame==109)StopQA();
        return;
    }
    if(peerTest==99){
        Check(d.Version==FVoyage::CurrentVersion&&d.Serial&&d.Sound()&&!Book.BadCopies,TEXT("prior profile loaded"));
        auto prior=MakeUnique<FVoyage>(d);
        Check(Save(),TEXT("save in current format"));
        auto reload=MakeUnique<FLedger>();
        Check(reload->Open(true)&&reload->Data.Sound()&&FMemory::Memcmp(&reload->Data.Profile,&prior->Profile,STRUCT_OFFSET(FVoyage,sessions)-16)==0,TEXT("preserved profile options and solo"));
        const auto& saved=reload->Data;
        Check(saved.otherActive==prior->otherActive&&saved.singleCampaign==prior->singleCampaign&&
            !FMemory::Memcmp(&saved.other,&prior->other,sizeof(saved.other))&&
            !FMemory::Memcmp(&saved.collection,&prior->collection,sizeof(saved.collection))&&
            !FMemory::Memcmp(saved.sessions,prior->sessions,sizeof(saved.sessions))&&
            !FMemory::Memcmp(saved.granted,prior->granted,sizeof(saved.granted))&&
            saved.soloGranted==prior->soloGranted&&saved.otherGranted==prior->otherGranted&&saved.networkPrefs==prior->networkPrefs,
            TEXT("preserved second slot collection and drop counters"));
        StopQA();return;
    }
    if(done){
        Check(ui.page==Page::Home&&!Net.wire,TEXT("clean menu"));
        StopQA();return;
    }
    auto& c=ui.lobby;
    double now=FPlatformTime::Seconds();
    if(now-startedAt>112){
        Check(false,TEXT("party timeout"));StopQA();return;
    }
    if(!attempted){
        fateProbe=FParse::Param(FCommandLine::Get(),TEXT("FateTrial"));
        if(fateProbe){d.collection.endings=0x402;ui.tier=3;c.campaign=true;}
        effectsTrial=FParse::Param(FCommandLine::Get(),TEXT("EffectsTrial"));
        if(effectsTrial){
            c.campaign=false;c.pilot=peerTest==1?8:6;
            priorShield=!FParse::Param(FCommandLine::Get(),TEXT("WithoutShield"));
        }
        vaultProbe=FParse::Param(FCommandLine::Get(),TEXT("VaultTrial"));
        storyProbe=FParse::Param(FCommandLine::Get(),TEXT("StoryRun"));
        restoreProbe=FParse::Param(FCommandLine::Get(),TEXT("RestoreRun"));
        if(storyProbe){
            priorCredit=d.sessions[0];
            c.campaign=true;
            c.pilot=peerTest==1?8:5;
            stampProbe=!epicProbe&&FParse::Param(FCommandLine::Get(),TEXT("StampedCheckpoint"));
            if(stampProbe){
                stampOutfit(d.collection.rack,c.pilot,peerTest,restoreProbe);
                ui.collection=d.collection;
                Check(d.collection.rack.consistent(),TEXT("Isolated stamped equipment"));
            }
            d.networkPrefs=ui.networkPrefs=7;
            if(restoreProbe&&peerTest==1){
                Check(c.canResume,TEXT("checkpoint detected"));
                c.resume=true;
            }
        }
        if(peerTest==1&&FParse::Param(FCommandLine::Get(),TEXT("MarchPeers")))c.pilot=8;
        fenTrial=FParse::Param(FCommandLine::Get(),TEXT("FenTrial"));
        if(fenTrial){c.campaign=true;c.pilot=peerTest==1?0:5;}
        guardianTrial=FParse::Param(FCommandLine::Get(),TEXT("MarchGuardian"));
        if(guardianTrial){c.campaign=true;c.pilot=peerTest==1?6:5;}
        int partyStudyForTest=0;
        if(FParse::Value(FCommandLine::Get(),TEXT("ExpectCrossing="),partyStudyForTest))c.pilot=peerTest==1?7:8;
        entryHero=c.pilot;
        if(!epicProbe)setTrialKit(restoreProbe&&
            !(peerTest==2&&FParse::Param(FCommandLine::Get(),TEXT("LegacyCheckpoint"))));
        lobbyProbe=FParse::Param(FCommandLine::Get(),TEXT("LobbyPrep"));
        if(lobbyProbe){
            // Populate both slots with real drops before joining. Each peer
            // must replace both of these items without rebuilding the session.
            d.collection=flight::Collection{};d.collection.rack.prepare();
            for(int i=1;i<=128;++i)d.collection.collect(flight::treasure(519,i,peerTest));
            d.collection.blade=0;d.collection.cloak=4;d.collection.latest=0;
            ui.collection=d.collection;
            d.Profile.coins=200;
            for(auto& flag:d.Profile.meta)flag=0;
            d.Profile.talents[c.pilot]=1;
            d.Options.french=peerTest==2;
        }
        if(epicProbe||FParse::Param(FCommandLine::Get(),TEXT("MarchPeers")))c.campaign=true;
        if(peerTest==1)Handle(epicProbe?Action::Host:Action::Local);
        else{
            if(!FFileHelper::LoadFileToString(c.code,*LobbyFile())||c.code.IsEmpty())return;
            Handle(Action::Join);
        }
        attempted=true;return;
    }
    if(!Net.wire){
        if(droppedAt&&now-droppedAt>5&&!returned){
            returned=true;setTrialKit(true);Log(TEXT("REJOIN"));
            Handle(Action::Join);
        }
        return;
    }
    if(c.pending)return;
    if(c.mask!=prevMask){
        prevMask=c.mask;
        Log(FString::Printf(TEXT("ROSTER mask=%d seat=%d"),c.mask,c.seat));
    }
    if(lobbyProbe){LobbyTrial(now);return;}
    if(inspectSavedStamp())return;
    if(epicProbe){
        if(FParse::Param(FCommandLine::Get(),TEXT("DirectoryProbe"))){
            if(!c.listingError.IsEmpty()||now-startedAt>37){
                Log(TEXT("DIRECTORY ")+c.listingError+FString::FromInt(directoryPhase));
                Check(false,TEXT("directory"));LeaveParty();done=true;return;
            }
            if(directoryPhase==0){Check(c.wantPublic,TEXT("Public by default"));++directoryPhase;return;}
            if(directoryPhase==1){
                if(c.open){
                    Check(c.wantPublic,TEXT("public room"));Net.Probe(0);
                    retrySearch=now+2;++directoryPhase;
                }
                return;
            }
            if(directoryPhase==2){
                if(Net.Probe(1)){
                    Check(true,TEXT("found own QA listing"));Handle(Action::Visibility);++directoryPhase;retrySearch=now+2;
                }else if(now>=retrySearch){Net.Probe(0);retrySearch=now+2;}
                return;
            }
            if(directoryPhase==3){
                if(!c.open&&!c.listing&&now>=retrySearch){Net.Probe(0);++directoryPhase;retrySearch=now+2;}
                return;
            }
            if(!Net.Probe(2)){
                if(now>=retrySearch){Net.Probe(0);retrySearch=now+2;}
                return;
            }
            Check(true,TEXT("private removed from directory"));
        }
        Check(c.code.Len()>60,TEXT("EOS login and forced relay configured"));
        LeaveParty();done=true;return;
    }
    const bool draftProbe=FParse::Param(FCommandLine::Get(),TEXT("DraftProbe"));
    if(draftProbe&&!c.playing&&c.rulesRevision==1&&directoryPhase<2){
        Check(!c.ready&&c.challenge==1,TEXT("difficulty update revoked Ready"));
        for(int i=0;i<partySize;++i)if(c.mask&(1<<i))Check(!c.party[i].ready,TEXT("old Ready ignored"));
        directoryPhase=2;retrySearch=now+.75;
    }
    if(draftProbe&&directoryPhase==2&&now<retrySearch)return;
    c.ready=true;
    if(!c.playing){
        if(peerTest==1){
            if(!issued){issued=FFileHelper::SaveStringToFile(c.code,*LobbyFile());Log(TEXT("LISTEN"));}
            if(c.mask==(1<<partySize)-1){
                if(draftProbe&&!directoryPhase){
                    for(int i=0;i<partySize;++i)if(!c.party[i].ready)return;
                    ui.index=1;Handle(Action::Difficulty);directoryPhase=1;
                }else Handle(Action::Launch);
            }
        }
        return;
    }
    if(fateProbe){
        auto& v=Net.view;
        if(!combatAt){combatAt=now;Log(TEXT("BATTLE"));}
        if(v.gift==flight::Caravan){
            if(!fateShop){
                Check(v.route.tier==3&&c.tier==3&&flight::vouchers(v.route)==2,TEXT("party tier and merchant"));
                Shot(TEXT("fate-market"));fateShop=true;
            }
            if(now-combatAt>.7)Net.Choose(c.seat);
        }else if(v.route.choosing){
            if(!fateRoad){
                Check(fateShop&&flight::roadCount(v)==3&&v.route.sigils==(1<<c.seat),TEXT("per-hero purchase and third ballot"));
                fateRoad=true;Shot(TEXT("fate-ballot"));
            }
            if(now-combatAt>(c.host?1.5:2.3))Net.Choose(2);
        }else if(v.wave==4&&v.waveTime>0){
            if(!fateDone){
                Check(fateRoad&&v.route.trail[3]==3&&v.route.event==5&&v.route.sigils==(1<<c.seat),TEXT("shared hidden road confirmed"));
                fateDone=true;
            }
            if(c.host&&v.waveTime>2.5f){LeaveParty();done=true;}
        }
        if(now-combatAt>14){Check(false,TEXT("Fate trial timeout"));StopQA();}
        return;
    }
    if(effectsTrial){
        auto& world=Net.view;
        if(!combatAt){combatAt=now;Log(TEXT("BATTLE"));}
        if(!burstShot&&blastsSeen){
            burstShot=true;
            Check(c.party[1].pose.burning==1,TEXT("rank III aura is a single replicated flag"));
            Check(c.host?(world.stack(45)==0&&world.stack(63)==0&&world.charm==0):
                (world.stack(45)==3&&world.stack(63)==2&&world.charm==7),TEXT("independent class art, aura rank and trophy"));
            const int expected=priorShield?1170:780;
            Check(blastsSeen==3&&world.enemies[0].maxHp-world.enemies[0].hp==expected&&world.enemies[1].hp==world.enemies[1].maxHp,
                  priorShield?TEXT("3 marked blasts inside 1170 outside 0"):TEXT("3 blasts inside 780 outside 0"));
            if(c.host){
                Check((world.enemies[0].mark>0)==priorShield&&world.enemies[1].mark==0&&world.enemies[2].mark==0,
                      TEXT("Silent Watch marks only the nearby target with prior Shield"));
                Check(world.shield==(priorShield?4.f:7.f),TEXT("Shield grant is exclusive with Mark"));
            }
            Log(FString::Printf(TEXT("OSSUARY %d %.0f %.0f"),blastsSeen,world.enemies[0].hp,world.enemies[1].hp));
            Shot(TEXT("ossuary"));
        }
        if(!iceShot&&iceSeen){iceShot=true;Shot(TEXT("frost"));}
        if(c.host&&world.seconds>=6){
            Check(blastsSeen==3&&arcsSeen==3&&iceSeen>0&&prisonsSeen==int(priorShield),TEXT("host exact effects"));
            LeaveParty();done=true;
        }
        return;
    }
    if(!combatAt){
        combatAt=now;
        int expectedStudy=0;
        if(FParse::Value(FCommandLine::Get(),TEXT("ExpectCrossing="),expectedStudy)){
            Check(Net.view.pilot==(peerTest==1?7:8),TEXT("Reaper host and Necromancer guest"));
            if(expectedStudy==flight::RandomCrossing)expectedStudy=flight::rolledCrossing(Net.view.seed);
            entryTerrain=flight::crossing(Net.view.act);
            Check(flight::expedition(Net.view.act)&&entryTerrain==expectedStudy,TEXT("Host terrain received"));
            for(int k=0;k<5;++k)Check(Net.view.survey.factor[k]==flight::ExpeditionFactors[k],TEXT("Shared act balance"));
            Log(FString::Printf(TEXT("TERRAIN %d props=%d"),flight::crossing(Net.view.act),
                int(flight::groveObjects(Net.view.act).size())));
        }
        if(draftProbe)Check(Net.view.rules.challenge==1&&c.challenge==1,TEXT("Veteran received in combat"));
        const auto activeKit=flight::training(Net.view);
        if(stampProbe)Check(sameStamp(Net.view.gear,Net.view.imprint)&&(!restoreProbe||stampVisit==8),
            TEXT("Original stamps in first live view"));
        if(restoreProbe&&FParse::Param(FCommandLine::Get(),TEXT("LegacyCheckpoint"))){
            Check(!activeKit.forge&&!activeKit.talents&&!c.savedKit.forge&&!c.savedKit.talents,
                TEXT("pre-1.6.3 party resumed with original empty bonuses"));
        }else{
            Check(matchesKit(activeKit),TEXT("personal forge and talents on entry"));
            if(restoreProbe)Check(matchesKit(c.savedKit),TEXT("saved training in resume lobby"));
        }
        Log(FString::Printf(TEXT("BATTLE party=%d class=%d"),c.mask,Net.view.pilot));
    }
    if(fenTrial){
        const auto& here=Net.view.act;
        const auto& trial=Net.view.survey;
        // Same two items, same spot. Each endpoint deposits a different site.
        const auto& bag=Net.view.loot;
        const int site=c.seat+1,ownBit=1<<site;
        const int elapsedTicks=Net.view.seconds*60+Net.view.tick;
        if(!lootStep&&elapsedTicks>12&&!Net.view.reward){
            c.lootOrder=bag.order(site,false);++lootStep;
        }else if(lootStep==1&&bag.revision==1&&elapsedTicks>40){
            Check(bag.dropped==ownBit&&(bag.held(here)&6)==(6^ownBit)&&
                  flight::canRetrieve(Net.view,here,site)&&!flight::canRetrieve(Net.view,here,3-site),
                  TEXT("Only owner sees and can target personal drop"));
            if(FParse::Param(FCommandLine::Get(),TEXT("PartyPreview")))Shot(TEXT("own-drop"));
            ++lootStep;
        }else if(lootStep==2&&!Net.view.reward){
            c.lootOrder=bag.order(site,true);++lootStep;
            Log(FString::Printf(TEXT("BAG retrieve seat=%d site=%d rev=%u near=%d at=%d"),c.seat,site,
                bag.revision,int(flight::canRetrieve(Net.view,here,site)),elapsedTicks));
        }else if(lootStep==3&&bag.revision==2){
            Check(!bag.dropped&&(bag.held(here)&6)==6,TEXT("Only owner retrieves original drop once"));
            ++lootStep;
        }
        if(!shardSeen&&Net.view.tick>4&&Net.view.shards.collected>0){
            shardSeen=true;
            const auto& pouch=Net.view.shards;
            Check(pouch.collected==11+c.seat&&pouch.size==1&&pouch.piles[0].amount==21+c.seat&&
                  Net.view.coins>=pouch.collected,TEXT("Personal shard balance and remaining pile per seat"));
        }
        if(!trialSent&&Net.view.tick>12&&(c.host||trial.enabled)){
            trialSent=true;c.tuneAction=c.host?1:4;++c.tuneSerial;
        }
        if(!trialSeen&&trial.enabled&&trial.actor==1&&trial.revision==2&&trial.factor[0]==110&&trial.knows(Net.view.p)){
            trialSeen=true;Check(true,TEXT("Shared survey and host-approved guest change"));
        }
        const int phase=flight::encounterStage(here,0);
        if(fenGuestDown!=(c.rescues[1].time>0.f)){
            fenGuestDown=c.rescues[1].time>0.f;
            Log(FString::Printf(TEXT("BELL seat=%d step=%d guestDown=%d t=%d rescues=%d"),
                c.seat,phase,int(fenGuestDown),elapsedTicks,c.scores[0].rescues));
            if(!fenGuestDown)Check(c.scores[0].rescues>0,TEXT("Bell guest rescued by host"));
        }
        if(phase>=1&&phase<=3)fenSteps|=1<<phase;
        if(phase==6&&(here.beat[0]&flight::encounterFlag(0))&&!fenPaid){
            fenPaid=true;
            Log(FString::Printf(TEXT("Bell state plan=%d stage=%d seat=%d shield=%.1f"),int(here.plan),phase,c.seat,Net.view.shield));
            Check(flight::wideFen(here)&&flight::encounterKind(here,0)==flight::DrownedBell&&Net.view.shield>0,
                  TEXT("Guest interaction on shared plan grants local protection"));
        }
        if(fenPaid&&!fenLearned){
            if(Net.view.reward&&flight::discovery(here)==flight::Discovery::Tale){
                const int choice=c.seat%3;
                if(fenSkill<0){
                    fenSkill=Net.view.choice[choice];
                    Check(int(c.round)==flight::handNumber(here),TEXT("Event hand token matches the seat"));
                }
                if(FParse::Param(FCommandLine::Get(),TEXT("PartyPreview"))){
                    // Drive both rendered seats through the same controls as a human.
                    if(ui.time-ui.offerAt<.25f)return;
                    if(fenPickStep==0){
                        Check(ui.page==Page::Draft&&c.secondsLeft>0&&(c.participants&(1<<c.seat)),
                            TEXT("Personal bonus full hand pauses the party"));
                        ui.mouse=TourPoint(330.+470.*choice,529.);Key(EKeys::LeftMouseButton);++fenPickStep;
                    }else if(fenPickStep==1&&c.chosen==choice){
                        Shot(TEXT("bonus-pick"));Key(EKeys::R);++fenPickStep;
                    }else if(fenPickStep==2&&flight::redrawn(here)){
                        Check(Net.view.choice[choice]==fenSkill,TEXT("Redraw keeps the personal card"));
                        ui.mouse=TourPoint(330.+470.*choice,529.);Key(EKeys::LeftMouseButton);++fenPickStep;
                    }else if(fenPickStep==3&&c.chosen==choice){
                        ui.mouse=TourPoint(1280.,796.);Key(EKeys::LeftMouseButton);++fenPickStep;
                    }
                }else if(!flight::redrawn(here))Net.Choose(choice+3);
                else{
                    Check(Net.view.choice[choice]==fenSkill,TEXT("Redraw keeps the personal card"));
                    Net.Choose(choice);
                }
            }else if(fenSkill>=0&&Net.view.stack(fenSkill)==1){
                fenLearned=true;
                Check(flight::dealtDiscoveries(here)==1,TEXT("Personal event skill confirmed once"));
            }else if(Net.view.reward&&fenSkill<0)Net.Choose(0);
        }
        if(c.host&&now-combatAt>24.5){
            Check(lootStep==4&&shardSeen&&trialSeen&&fenSteps==14&&fenPaid&&fenLearned,TEXT("host saw all bell phases and local receipt"));
            LeaveParty();done=true;
        }
        return;
    }
    if(guardianTrial){
        const auto& w=Net.view;
        int beams=0;
        for(int i=0;i<w.nZones;++i)if(w.zones[i].kind==flight::Beam)++beams;
        for(int i=0;i<w.nEnemies;++i){
            const auto& foe=w.enemies[i];
            if(foe.type==20&&foe.age>=flight::Entrance&&beams>=2)lanesSeen=true;
            if(foe.type==20&&flight::guardianShot(w)>1.2f&&foe.age<1.98f&&beams==0&&!entranceSeen){
                entranceSeen=true;Shot(TEXT("march-guardian"));
            }
        }
        if(c.host&&now-combatAt>8.5){
            Check(entranceSeen&&lanesSeen&&shatterSeen,TEXT("host guardian entrance and frost contact"));
            LeaveParty();done=true;
        }
        return;
    }
    if(vaultProbe){VaultPeerTest(now);return;}
    if(storyProbe){JourneyPeerTest(now);return;}
    for(int i=0;i<4;++i)if(i!=c.seat&&(c.mask&(1<<i))){
        const auto& avatar=c.party[i].pose;
        moved|=avatar.velocity.x*avatar.velocity.x+avatar.velocity.y*avatar.velocity.y>1;
        attacked|=avatar.shots>0;castSeen|=avatar.casts>0;
    }
    if(Net.view.act.active){
        const auto& currentRun=Net.view;
        if(!pictured&&currentRun.nEnemies>=4&&now-combatAt>6&&ui.page==Page::Play&&FParse::Param(FCommandLine::Get(),TEXT("PartyPreview"))){
            pictured=true;Shot(TEXT("march-combat"));
        }
        if(currentRun.reward&&c.round==2){
            if(!lastDraft){
                lastDraft=c.round;voteStarted=now;
                firstSlot=c.seat%3;savedPick=currentRun.choice[firstSlot];
                Check(ui.announcedOffer==2,TEXT("local offer signalled"));
            }
            const double elapsed=now-voteStarted;
            if(!offerSnap&&elapsed>.36){
                Check(ui.time-ui.offerAt>.32f,TEXT("local offer not replayed"));
                Check(c.secondsLeft>0&&c.secondsLeft<=45,TEXT("Group countdown on replicated hand"));
                offerSnap=true;
                if(FParse::Param(FCommandLine::Get(),TEXT("PartyPreview")))Shot(TEXT("offer"));
            }
            if(elapsed<.5)return;
            if(c.host&&FParse::Param(FCommandLine::Get(),TEXT("PartyPreview"))){
                // Use the actual click, key and acknowledgement paths on a rendered host.
                if(councilProbe==0){
                    Check(ui.page==Page::Draft,TEXT("Group offer occupies the full council screen"));
                    ui.mouse=TourPoint(800.,529.);
                    Key(EKeys::LeftMouseButton);++councilProbe;
                }else if(councilProbe==1&&c.chosen==1){
                    Check(!(c.answered&1),TEXT("Clicking a card only selects it"));
                    ui.mouse=TourPoint(1280.,796.);Key(EKeys::LeftMouseButton);++councilProbe;
                }else if(councilProbe==2&&(c.answered&1)){
                    Check(!currentRun.stack(currentRun.choice[1]),TEXT("Confirmed choice is reversible"));
                    Shot(TEXT("offer-confirmed"));++councilProbe;
                }else if(councilProbe==3&&elapsed>1.35){
                    Key(EKeys::Enter);++councilProbe;
                }else if(councilProbe==4&&!(c.answered&1)&&c.chosen==1){
                    Shot(TEXT("offer-edit"));++councilProbe;
                }else if(councilProbe==5){
                    Key(EKeys::Two);++councilProbe;
                }else if(councilProbe==6&&c.chosen==-1){
                    Key(EKeys::One);++councilProbe;
                }else if(councilProbe==7&&c.chosen==0){
                    Key(EKeys::Enter);++councilProbe;
                }else if(councilProbe==8&&(c.answered&1)&&c.chosen==0){
                    Check(true,TEXT("Revised selection through card, footer click, edit, clear, new card and Enter"));
                    ++councilProbe;
                }
                if(councilProbe<9&&elapsed>3.35){
                    Log(FString::Printf(TEXT("COUNCIL step %d selected %d ready %d"),councilProbe,c.chosen,c.answered));
                    Check(false,TEXT("Council input timed out"));councilProbe=10;Net.Choose(firstSlot);
                }
                return;
            }
            if(elapsed<.56)Check(ui.page==Page::Draft,TEXT("Group offer occupies the full council screen"));
            const double pickTime=elapsed-.5;
            if(pickTime<.25)Net.Choose(firstSlot,false);
            else if(pickTime<.5)Net.Choose(-1,false);
            else if(pickTime<(c.host?.8:3.2))Net.Choose(firstSlot,false);
            else if(c.host&&pickTime<1.5){
                Net.Choose((firstSlot+1)%3);
                if((c.answered&1)&&!shotDraft){
                    Check(!currentRun.stack(currentRun.choice[(firstSlot+1)%3]),TEXT("Confirmed choice is reversible"));
                    shotDraft=true;
                    if(FParse::Param(FCommandLine::Get(),TEXT("PartyPreview")))Shot(TEXT("offer-confirmed"));
                }
            }else if(c.host&&pickTime<2.2){
                Net.Choose(-1,false);
                if(!(c.answered&1)&&!editSnap){
                    editSnap=true;
                    if(FParse::Param(FCommandLine::Get(),TEXT("PartyPreview")))Shot(TEXT("offer-edit"));
                }
            }
            else Net.Choose(firstSlot);
        }
        if(currentRun.reward&&c.round>2)Net.Choose(0);
        if(lastDraft&&!currentRun.reward&&savedPick>=0&&currentRun.stack(savedPick))
            verifiedPick=true;
        if(c.host&&verifiedPick&&FParse::Param(FCommandLine::Get(),TEXT("PartyPreview"))&&returnProbe<26){
            if(currentRun.reward)returnProbe=0;
            else switch(++returnProbe){
            case 1:Key(EKeys::Escape);break;
            case 3:Check(c.help,TEXT("Co-op help open"));Shot(TEXT("party-pause"));break;
            case 5:Key(EKeys::O);break;
            case 7:Check(ui.page==Page::Options,TEXT("Co-op settings open"));ui.focus=0;Key(d.Options.master?EKeys::Left:EKeys::Right);break;
            case 8:Check(ui.pendingPrefs.options.master!=d.Options.master,TEXT("Co-op preview isolated"));Shot(TEXT("party-settings"));Key(EKeys::F5);break;
            case 9:Check(d.Options.master==ui.pendingPrefs.options.master,TEXT("Co-op settings applied"));Key(EKeys::Escape);break;
            case 10:Check(c.help&&ui.page==Page::Play,TEXT("Settings back to help"));Key(EKeys::Escape);break;
            case 14:Check(!c.help&&!c.confirm&&c.playing&&ui.page==Page::Play,TEXT("Double escape keeps party"));Log(TEXT("HELP_RETURN_OK"));break;
            case 15:Key(EKeys::M);break;
            case 18:Check(ui.actChart,TEXT("Co-op map with party"));Shot(TEXT("party-map"));break;
            case 21:Key(EKeys::Escape);break;
            case 23:Check(!ui.actChart&&!c.help&&c.playing,TEXT("Map closes without leaving group"));break;
            default:break;
            }
        }
        if(peerTest==2&&partySize==2&&verifiedPick&&!droppedAt&&now-combatAt>7){
            Check(currentRun.kills>0,TEXT("credit before reconnect"));
            Log(TEXT("DROP"));droppedAt=now;LeaveParty(true);return;
        }
        if(peerTest==1){
            if(!(c.mask&2))missing=true;
            if(now-combatAt>(partySize==4?15:20)){
                ValidateParty();
                Check(currentRun.act.progress[1]>0,TEXT("shared objective active"));
                Check(c.mask==(1<<partySize)-1&&(partySize!=2||missing),TEXT("roster and reconnect"));
                Check(currentRun.kills>0&&currentRun.casts>0&&d.Profile.kills-initialKills==currentRun.kills,TEXT("host combat and exact credit"));
                LeaveParty(partySize==4);done=true;
            }
        }
        return;
    }
    if(Net.view.reward){
        if(lastDraft!=c.round){
            voteStarted=now;lastDraft=c.round;
            firstSlot=c.seat%3;firstChoice=Net.view.choice[firstSlot];
            if(c.round==1)savedPick=firstChoice;
            if(c.round==1)Log(FString::Printf(TEXT("VOTE seat=%d slot=%d perk=%d"),c.seat,firstSlot,firstChoice));
        }
        if(c.round==1&&now-voteStarted<.35)Net.Choose((firstSlot+1)%3,false);
        else if(c.round==1&&now-voteStarted<.7)Net.Choose(-1,false);
        else if(c.round==1&&now-voteStarted<1.1)Net.Choose(firstSlot,false);
        else if(partySize==4&&c.round==1&&c.seat==3)Net.Choose(firstSlot,false);
        else if(c.round==1&&c.seat==0&&now-voteStarted<1.5)Net.Choose(firstSlot);
        else if(c.round==1&&c.seat==0&&now-voteStarted<2)Net.Choose(firstSlot,false);
        else if(now-voteStarted>2.2)Net.Choose(firstSlot);
        if(c.host&&c.round==1&&now-voteStarted>1.22&&FParse::Param(FCommandLine::Get(),TEXT("PartyPreview"))&&!shotDraft){
            shotDraft=true;Shot(TEXT("coop-draft"));
        }
    }else if(lastDraft&&lastDraft==c.round&&firstSlot>=0){
        if(c.round==1&&partySize==4){
            Log(FString::Printf(TEXT("AUTO mask=%d duration=%.2f"),c.automatic,now-voteStarted));
            timedOut=(c.automatic&8)!=0&&now-voteStarted>=43.5&&now-voteStarted<47;
        }
        if(c.round==1&&!(c.automatic&(1<<c.seat)))verifiedPick=Net.view.stack(firstChoice)!=0;
        if(c.round==1&&(c.automatic&(1<<c.seat)))verifiedPick=Net.view.stack(firstChoice)==1;
        firstSlot=-1;
    }
    if(now-combatAt>3&&!pictured&&FParse::Param(FCommandLine::Get(),TEXT("PartyPreview"))){
        pictured=true;Shot(TEXT("coop-combat"));
    }
    if(peerTest==2&&partySize==2&&!droppedAt&&verifiedPick&&now-combatAt>4){
        Check(Net.view.kills>0,TEXT("credit before reconnect"));
        Log(TEXT("DROP"));
        droppedAt=now;LeaveParty(true);return;
    }
    if(peerTest==1){
        if(!(c.mask&2))missing=true;
        if(partySize==2?now-combatAt>26:((Net.view.wave>=2&&Net.view.waveTime>1&&now-combatAt>18)||now-combatAt>95)){
            ValidateParty();
            if(partySize==4)Check(Net.view.wave>=2,TEXT("shared next wave"));
            Check(c.mask==(1<<partySize)-1&&(partySize!=2||missing),TEXT("roster and reconnect"));
            Check(Net.view.kills>0&&Net.view.casts>0&&d.Profile.kills-initialKills==Net.view.kills,TEXT("host combat and exact credit"));
            Log(FString::Printf(TEXT("RESULT wave=%d kills=%d casts=%d coins=%d"),Net.view.wave,Net.view.kills,Net.view.casts,Net.view.coins));
            LeaveParty(partySize==4);done=true;
        }
    }
}
bool issued=false,pictured=false,shotDraft=false;
