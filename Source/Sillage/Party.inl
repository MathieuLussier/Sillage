void OpenParty(){
    auto& c=ui.lobby;
    FFileHelper::LoadFileToString(c.nick,*(Book.Folder/TEXT("Name.txt")));
    c.nick=c.nick.Left(14);
    if(c.nick.IsEmpty())c.nick=FString::Printf(TEXT("Hero%d"),100+FGuid::NewGuid().A%900);
    c.pilot=d.Pilot;c.gear=d.collection.rack.kit(c.pilot);c.imprint=d.collection.rack.imprint(c.pilot);c.charm=d.charm;
    if(QA&&FParse::Value(FCommandLine::Get(),TEXT("CoopTest="),peerTest)){
        FParse::Value(FCommandLine::Get(),TEXT("PartySize="),partySize);
        epicProbe=FParse::Param(FCommandLine::Get(),TEXT("EpicProbe"));
        startedAt=FPlatformTime::Seconds();
        if(peerTest!=99)d.Options.french=0; // Preserve the language bytes during migration checks.
        c.nick=FString::Printf(TEXT("Hero%d"),peerTest);
        c.pilot=(peerTest-1)%5;
        initialKills=d.Profile.kills;
        if(auto* fps=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))fps->Set(24.f,ECVF_SetByCode);
    }
}
bool PartyAction(Action a){
    auto& c=ui.lobby;
    if(a==Action::Difficulty){
        if(Net.wire)Net.Difficulty(c,ui.index);
        ui.challenge=ui.index;ui.showDifficulty=false;return true;
    }
    if(a==Action::PreviewCard){
        if(c.playing)Net.Choose(ui.index,false);
        else ui.previewCard=ui.index;
        return true;
    }
    if(a==Action::Rematch){c.again=!c.again;return true;}
    if(a==Action::RestartRoom){
        if((ui.page!=Page::Lobby&&ui.page!=Page::Company)||c.playing||
           (Net.wire&&(!c.host||c.mask>1)))return true;
        if(ui.index>=3&&(!c.canResume||!(d.networkPrefs&4)))return true;
        Net.Close(true);
        c.ready=false;c.resume=ui.index>=3;c.wantPublic=ui.index==0;
        a=ui.index==2||ui.index==4?Action::Local:Action::Host;
    }
    if(a==Action::Paste||(!peerTest&&a==Action::Join)){
        if(a==Action::Paste||ui.index!=1)FPlatformApplicationMisc::ClipboardPaste(ui.stagedInvite);
        ui.stagedInvite=ui.stagedInvite.TrimStartAndEnd();
        FString addr,id;FGuid room;
        if(ui.stagedInvite.Len()>73||!ui.stagedInvite.Split(TEXT("/"),&addr,&id)||addr.IsEmpty()||
           !FGuid::ParseExact(id,EGuidFormats::Digits,room)||!room.IsValid()){
            ui.stagedInvite.Reset();
            Notice(d.Options.french?TEXT("Copie d’abord l’invitation complète."):TEXT("Copy the entire invitation first."));
            return true;
        }
        if(a==Action::Paste)return true;
        c.code=ui.stagedInvite;
    }
    bool listed=a==Action::SelectRoom;
    if(a==Action::Visibility){
        c.wantPublic=!c.wantPublic;
        if(Net.wire)Net.Visibility(c.wantPublic);
        return true;
    }
    if(a==Action::Refresh){
        c.offset=0;
        if(Net.wire&&!c.listingError.IsEmpty()){Net.Close(true);a=Action::Browse;}
        else{Net.Refresh();return true;}
    }
    if(ui.page==Page::Browser&&Net.wire){
        if(a==Action::Leave){Net.Close(true);ui.stagedInvite.Reset();c.pending=c.editing=false;ui.page=Page::Home;return true;}
        if(listed){
            if(ui.index==-1&&!c.lastJoined.IsEmpty())c.code=c.lastJoined;
            else if(c.rows.IsValidIndex(ui.index))c.code=c.rows[ui.index].route;
            else return true;
        }
        if(listed||a==Action::Join)Net.Close(true);
    }
    if(a==Action::Host||a==Action::Join||a==Action::Local||a==Action::Browse||listed){
        if(Net.wire||c.nick.IsEmpty())return true;
        ui.stagedInvite.Reset();ui.roomEdit=0;ui.heroMenu=false;c.editing=false;ui.focus=0;
        c.code=c.code.TrimStartAndEnd();
        FFileHelper::SaveStringToFile(c.nick,*(Book.Folder/TEXT("Name.txt")));
        c.saveRun=(d.networkPrefs&4)!=0;c.gear=d.collection.rack.kit(c.pilot);c.imprint=d.collection.rack.imprint(c.pilot);c.charm=d.charm;
        c.refreshTraining(d.Profile);
        if(!QA&&(a==Action::Host||a==Action::Local)){
            c.campaign=true;ui.challenge=ui.tier=0;
        }
        if(a==Action::Host||a==Action::Local)c.challenge=ui.challenge;
        if(a==Action::Host||a==Action::Local)c.tier=c.campaign?FMath::Min(ui.tier,flight::unlocked(d.collection)):0;
        Net.Open(c,Book.Folder,a==Action::Host||a==Action::Local,a==Action::Local,d.Options.french!=0,peerTest!=0,a==Action::Browse);
        ui.page=a==Action::Browse?Page::Browser:Page::Lobby;
        c.camp=false;c.table=false;c.destination=-1;c.campInput={};
        for(auto& visitor:c.walkers)visitor={};
        return true;
    }
    if(!Net.wire||a==Action::Settings)return false;
    if(a==Action::Invite){
        FPlatformApplicationMisc::ClipboardCopy(*c.code);
        Notice(d.Options.french?TEXT("Code copié"):TEXT("Invitation copied"));
    }
    if(a==Action::Leave)LeaveParty();
    if(a==Action::Launch&&ui.page==Page::Lobby)Net.Start(c);
    if((a==Action::Choose||a==Action::Road)&&c.playing)Net.Choose(ui.index);
    return true;
}
void CreditParty(){
    const auto& v=Net.Confirmed();
    auto& p=d.Profile;
    auto* entry=&d.sessions[0];
    for(auto& e:d.sessions)if(e.match==Net.match){entry=&e;break;}
    if(entry->match!=Net.match){
        for(int i=11;i>=1;--i){d.sessions[i]=d.sessions[i-1];d.granted[i]=d.granted[i-1];}
        d.granted[0]=0;
        *entry={Net.match,0,0};
    }
    // Only validated cumulative increments are credited. The watermark
    // and the progression are in the same checksummed, alternating save.
    const int beforeReceipt=d.granted[entry-d.sessions];
    Grant(v,ui.lobby.seat,d.granted[entry-d.sessions]);
    const auto& route=v.campaign;
    const bool toBank=route.cleared&&ui.lobby.received!=route.cleared&&!ui.deliveryFailed;
    if(toBank){
        const auto old=Book.Log.receipts.size();
        if(!Arrivals(v))return;
        for(auto i=old;i<Book.Log.receipts.size();++i){
            const auto& added=Book.Log.receipts[i];
            p.bosses=FMath::Min(1000000000,p.bosses+1);
            if(added.chapter==flight::ActCount)p.runs=FMath::Min(1000000000,p.runs+1);
        }
        // Session entries are a small hot cache. An older adventure also
        // carries its credit watermark in each immutable lot of findings.
        for(int act=1;act<=route.cleared;++act)if(const auto* lot=Book.Log.find(route.id,act,v.act.seat)){
            entry->coins=FMath::Max(entry->coins,lot->coins);
            entry->kills=FMath::Max(entry->kills,lot->kills);
        }
    }
    if(!route.chapter&&v.act.won()&&beforeReceipt!=d.granted[entry-d.sessions]){
        p.bosses=FMath::Min(1000000000,p.bosses+1);
        p.runs=FMath::Min(1000000000,p.runs+1);
    }
    if(v.route.ending){
        const auto before=d.collection.endings;
        flight::recordVictory(d.collection,v);ui.collection=d.collection;
        if(!route.chapter&&before!=d.collection.endings)Save();
    }
    const int coins=FMath::Max(0,v.coins-entry->coins);
    const int kills=FMath::Max(0,v.kills-entry->kills);
    if(!toBank&&!coins&&!kills&&v.wave<=p.bestWave)return;
    entry->coins+=coins;entry->kills+=kills;
    p.coins=FMath::Min(1000000000,p.coins+coins);
    p.kills=FMath::Min(1000000000,p.kills+kills);
    p.mastery[v.pilot]=FMath::Min(1000000000,p.mastery[v.pilot]+kills);
    p.bestWave=FMath::Max(p.bestWave,v.wave);
    p.seenEnemies|=v.seen;p.regions|=v.regions;p.secrets|=v.secrets;
    if(route.cleared)if(auto* lot=Receipt(v)){lot->coins=entry->coins;lot->kills=entry->kills;}
    if(toBank){
        ui.deliveryFailed=!Save();
        if(!ui.deliveryFailed)ui.lobby.received=route.cleared;
    }else if(coins||checkpoint>4)Save();
}
void LeaveParty(bool silent=false){
    auto& c=ui.lobby;
    if(c.playing){CreditParty();Save();}
    if(peerTest&&!travel.enabled&&Net.ended)TestEnd();
    Net.Close(silent);
    ui.showDifficulty=ui.readingBuild=false;c.stop=c.received=0;c.confirmed=false;
    c.camp=c.table=false;ui.practice.Reset();
    c.help=false;c.confirm=0;c.unreadySeq=0;
    if(ui.back==Page::Lobby)ui.back=Page::Home;
    c.pending=c.playing=c.ready=c.stale=c.resume=c.finished=c.again=false;
    c.lootOrder=0;
    c.wantPublic=true;c.tuneAction=0;ui.pickOpen=false;
    Net.FindSave(c,Book.Folder);
    ui.page=Page::Home;ui.suspended=d.Active!=0;ui.pilot=d.Pilot;
    InFlight=cast=dash=skill=false;acc=hold=ui.callTime=0;Stage.ResetEffects();
}
void BeginPartyEffects(const flight::Run& view,bool changed,const sillage::contact::GuestContacts& contacts){
    // Playback can cross a silent replacement between two packet arrivals.
    // Only the stage needs that notification; leave receipts and audio alone.
    const auto* breaks=!ui.lobby.host&&contacts.hasReplacements?&contacts:nullptr;
    if(changed||breaks)Stage.BeginEffects(ui,view,breaks);
}
void PartyTick(float dt){
    auto& c=ui.lobby;
    const bool playing=c.playing;
    flight::Input input;
    if(playing&&!ui.readingBuild&&!c.help&&!c.secondsLeft&&!ui.pickOpen&&ui.page==Page::Play&&FSlateApplication::Get().IsActive()){
        input=Sample();input.cast=cast;input.dash=dash;input.skill=skill;
    }
    if(travel.enabled&&playing&&!c.help){
        journeytest::Rescues fallen6;
        for(int i=0;i<4;++i){
            fallen6.positions[i]=c.party[i].pose.p;
            fallen6.marker[i]=c.rescues[i];
        }
        input=journeytest::walk(Net.view,c.seat,&fallen6,0,travel.streets);
    }else if(peerTest&&playing&&!c.help){
        input=flight::autopilot(Net.view,c.seat);
        // The normal bot waits for nearby enemies. Exercise a real cast on
        // each QA peer even if allies clear everything outside melee range.
        if(!storyProbe&&(!guardianTrial||Net.view.seconds>=4)&&Net.view.seconds>=1&&!c.party[c.seat].pose.casts)input.cast=true;
        if(storyProbe&&!vaultProbe&&!Net.view.route.choosing){
            input.skill=Net.view.seconds==2&&!Net.view.skill.uses;
            if(c.host&&!Net.view.casts)input.cast=true;
            if(!restoreProbe&&!c.host&&Net.view.seconds>=5){
                input={};input.revive=c.rescues[0].time>0;
            }
        }
    }
    if(fenTrial&&playing){
        input={};
        // Only the guest rings the bell. The host can hold the same
        // interaction to rescue that guest within the normal 2.9 m.
        input.revive=c.host?c.rescues[1].time>0.f:Net.view.seconds>=1;
    }
    if(effectsTrial&&playing){
        input={};
        if(c.host)input.skill=Net.view.tick>=32&&!Net.view.skill.uses;
        else if(Net.view.seconds>=2&&!c.party[c.seat].pose.casts){
            input.cast=true;input.target={4,0};input.hasTarget=true;
        }
    }
    cast=dash=skill=false;
    const bool wasFinished=c.finished;
    const uint32 oldRound=c.round;
    const bool choosing=playing&&Net.view.reward;
    if(!playing)input.move=c.campInput;
    if(!playing||c.again)c.fitted=flight::prepare(d.Profile,d.collection.rack,c.pilot);
    Net.Step(c,dt,input);
    if(Net.ended){
        const FString message=Net.error;
        const bool failedHost=!c.playing&&c.host&&c.pending;
        LeaveParty();
        if(failedHost){ui.page=Page::Company;c.local=false;c.mask=0;ui.focus=0;}
        Notice(message);ui.noticeUntil=ui.time+9;
        return;
    }
    if(!c.playing)return;
    if(Net.changed)Music.Listen(Net.view,c.help);
    if(!playing||c.finished||!Net.view.reward||oldRound!=c.round)ui.pickOpen=false;
    const bool council=Net.view.act.active&&Net.view.reward&&(c.participants&(1<<c.seat));
    if(c.finished||(!Net.view.act.active&&Net.view.reward)||Net.view.route.choosing)c.help=false;
    if(council&&(!playing||ui.page!=Page::Draft||oldRound!=c.round)){
        ui.readingBuild=false;c.help=false;c.confirm=0;ui.inspectPowers=ui.partyGuide=false;
        ui.termsOpen=ui.actChart=ui.trialPanel=false;
        ui.last=Page::Play;ui.key=FKey();
    }
    if(c.finished){
        if(!wasFinished){
            // Winning the act can also end the session on the killing hit.
            // Read that last deduplicated frame once before opening the recap.
            if(Net.changed)for(int i=0;i<Net.view.nFx;++i)ui.contact(Net.view.fx[i]);
            ui.readingBuild=false;CreditParty();
            if(!Net.view.campaign.final())Save();
            if(!ui.deliveryFailed){
                InFlight=false;ui.noticeUntil=0;
                if(Net.view.act.won()){ui.victoryAt=ui.time;Music.Fire(49);}
            }
        }
        if(ui.deliveryFailed&&Net.view.campaign.final()){
            if(!ui.atHalt())PrepareHalt(Net.view);
            return;
        }
        ui.page=Page::Results;
        return;
    }
    if(!playing||wasFinished){
        ui.readingBuild=ui.deliveryFailed=false;
        ui.showDifficulty=false;
    c.camp=c.table=false;ui.practice.Reset();
        ui.lobby.again=false;
        InFlight=true;ui.resetFigures();Stage.ResetEffects();Stage.Focus=FVector2D::ZeroVector;
        ui.callTime=ui.silenceLifted=0;ui.noticeUntil=0;
        ui.announcedOffer=0;ui.offerAt=-10;ui.seenSites=-1;ui.completedSite=-1;
    }
    if(Net.view.campaign.halt()){
        if(!ui.atHalt()||c.stop!=Net.view.campaign.chapter){
            CreditParty();PrepareHalt(Net.view);
        }
        return;
    }
    if(c.stop)ReadyForTravel(Net.view);
    // Announce each hand exactly once, even if the same snapshot arrives
    // again or the player dismisses the panel and returns later.
    if(Net.view.act.active&&Net.view.reward&&!Net.view.dead&&!ui.pickOpen&&!c.help&&
       flight::guardianShot(Net.view)<0&&int(flight::handToken(Net.view))>ui.announcedOffer){
        ui.termsOpen=ui.actChart=ui.trialPanel=false;
        ui.pickOpen=true;
        ui.announcedOffer=int(flight::handToken(Net.view));
        ui.offerAt=ui.time;
        Music.Fire(44);
    }
    if(Net.view.reward&&oldRound!=c.round)ui.last=Page::Play;
    if(choosing&&!Net.view.reward&&(c.automatic&(1<<c.seat))){
        Notice(d.Options.french?TEXT("Délai écoulé • Choix automatique"):TEXT("Time up • Upgrade selected automatically"));
    }
    if(!(c.help&&(ui.page==Page::Options||ui.page==Page::Keys||ui.page==Page::Network)))
        ui.page=Net.view.route.choosing?Page::Roads:(council||(Net.view.reward&&!Net.view.act.active))?Page::Draft:Page::Play;
    checkpoint+=dt;
    BeginPartyEffects(Net.view,Net.changed,Net.contacts);
    if(!Net.changed)return;
    CreditParty();
    for(int i=0;i<Net.view.nFx;++i){
        auto& fx=Net.view.fx[i];
        ui.contact(fx);
        if(c.host||!Net.contacts.retired[i])Stage.Burst(fx);
        if(effectsTrial){
            if(fx.kind==flight::StarPrison){
                Check(fx.value==3&&FMath::Abs(fx.p.x-4.f)<.25f,TEXT("one stellar fusion at the host impact"));
                ++prisonsSeen;
            }
            if(fx.kind==flight::BoneBurst){
                Check(fx.p.x==4&&FMath::Abs(fx.p.y)<=1&&fx.value==4,TEXT("burst at skeleton"));
                ++blastsSeen;
            }
            if(fx.kind==flight::PowerWave&&fx.c.x==7)++iceSeen;
            if(fx.kind==flight::Chain&&fx.value>0){
                Check(fx.c.x==arcsSeen,TEXT("ordered lightning"));++arcsSeen;
            }
        }
        if(guardianTrial&&fx.kind==flight::FrostBreak&&fx.b.x*fx.b.x+fx.b.y*fx.b.y>.98f)shatterSeen=true;
        if(fx.kind!=flight::Level||!Net.view.act.active)Music.Effect(fx,Net.view,c.seat);
    }
}
