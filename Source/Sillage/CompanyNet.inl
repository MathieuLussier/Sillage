void FCompanyNet::FindSave(sail::Cabin& c,const FString& folder){
    auto save=MakeUnique<CompanySave>();
    c.canResume=save->read(folder/TEXT("Company.sav"));
    if(c.canResume){
        const auto& h=save->team.heroes[0];
        c.savedPilot=h.pilot;c.savedKit=flight::training(h);c.savedGear=h.gear;c.savedImprint=h.imprint;c.savedCharm=h.charm;
    }
    c.checkpointCampaign=c.canResume&&save->team.world.route.active;
    c.checkpointWave=c.canResume?save->team.world.wave:0;
}
void FCompanyNet::Open(sail::Cabin& c,const FString& folder,bool server,bool local,bool french,bool test,bool browse){
    wire=MakeShared<FWire>();
    auto& w=*wire;
    w.browsing=browse;w.directory.name=c.nick;w.directory.wanted=server&&!local&&c.wantPublic;
    c.scans=c.ignored=c.selfRooms=c.fullRooms=0;c.indexVerified=c.indexLate=c.indexFallback=false;
    c.open=c.listing=false;c.local=local;c.searching=browse;c.offset=0;c.rows.Reset();c.listingError.Reset();
    c.rulesRevision=0;c.unreadySeq=0;c.round=0;c.participants=c.answered=c.secondsLeft=0;c.chosen=-1;c.again=c.finished=c.saveError=false;c.tuneSerial=0;c.tuneAction=0;c.lootOrder=0;c.pingId=0;c.pingTime=0;c.newItem=-1;
    c.stop=c.received=0;c.confirmed=false;
    w.checkpoint=folder/TEXT("Company.sav");
    if(test&&server&&!local){
        w.directory.probe=true;w.directory.bucket=TEXT("SillageQA_")+FGuid::NewGuid().ToString();
    }
    if(test&&!local){
        FString pair;FGuid tag;
        if(FParse::Value(FCommandLine::Get(),TEXT("DirectoryPair="),pair)&&FGuid::ParseExact(pair,EGuidFormats::Digits,tag)&&tag.IsValid()){
            w.directory.bucket=TEXT("SillageQA_")+tag.ToString();
            w.directory.probe=false;
            // Device ID is shared by both processes on this Windows account.
            // Only this randomized test bucket may show its own host in the browser.
            w.directory.qaMirror=browse;
        }
    }
    w.fr=french;w.server=server;w.name=c.nick;w.opened=FPlatformTime::Seconds();
    c.host=server;c.pending=true;c.playing=c.ready=c.editing=c.stale=false;c.mask=c.seat=0;c.confirm=0;
    for(auto& p:c.party)p={};
    ended=false;error.Reset();
    FString token,path=folder/TEXT("Peer.txt");
    FFileHelper::LoadFileToString(token,*path);
    if(!FGuid::Parse(token,w.mine.id)||!w.mine.id.IsValid()){
        w.mine.id=FGuid::NewGuid();
        FFileHelper::SaveStringToFile(w.mine.id.ToString(),*path);
    }
    FCStringAnsi::Strncpy(w.mine.name,TCHAR_TO_ANSI(*c.nick),16);
    FString address,secret;
    if(server){
        w.saving=c.saveRun;
        w.state.mode=int(c.campaign);w.state.tier=c.tier;w.state.challenge=c.challenge;
        w.directory.campaign=c.campaign;
        if(c.resume&&c.canResume){
            w.restore=MakeUnique<CompanySave>();
            bool validParty=w.restore->read(w.checkpoint)&&w.restore->ids[0]==w.mine.id;
            for(int i=1;i<4&&validParty;++i)if(w.restore->roster&(1<<i))
                validParty=bool(w.restore->users[i])!=local;
            if(!validParty){
                w.fail(TEXT("Use the original host and network mode."),TEXT("Utilise l’hôte et le mode réseau d’origine."));return;
            }
            w.saving=true;w.directory.hide();w.state.mode=2;w.state.roster=w.restore->roster;
            c.pilot=w.restore->team.heroes[0].pilot;
            w.state.challenge=w.restore->team.world.rules.challenge;w.state.tier=w.restore->team.world.route.tier;
        }
        w.mask=1;w.room=FGuid::NewGuid();w.state.session=FGuid::NewGuid();c.code.Reset();
    }else if(!browse){
        if(!c.code.Split(TEXT("/"),&address,&secret)||secret.Len()!=32||!FGuid::Parse(secret,w.room)||!w.room.IsValid()||address.Len()>40){
            w.fail(TEXT("Copy the entire invitation first."),TEXT("Copie d’abord l’invitation complète."));return;
        }
        local=address.Contains(TEXT(":"));
    }
    c.local=local;
    match=w.state.session;
    if(local)w.lan(address,test);else w.epic(address);
}
void FCompanyNet::Start(sail::Cabin& c){
    if(!wire||!wire->server||!wire->live||wire->playing||!c.ready)return;
    auto& w=*wire;
    if(!(w.restore&&w.restore->team.world.campaign.chapter)&&(w.mask<3||(w.restore&&w.mask!=w.restore->roster)))return;
    for(int i=0;i<4;++i)if((w.mask&(1<<i))&&!(w.peers[i].cmd.flags&1))return;
    w.study=c.study;
    w.launch();
}
void FCompanyNet::Difficulty(sail::Cabin& c,int value){
    if(!wire||!wire->server||wire->restore||wire->playing||value<0||value>3||value==wire->state.challenge)return;
    auto& w=*wire;
    w.state.challenge=c.challenge=value;
    ++w.state.rulesRevision;
    for(auto& member:w.peers)member.cmd.flags&=~1;
    c.ready=false;w.nextSend=0;
}
void FCompanyNet::Choose(int slot,bool confirm){
    if(!wire||!wire->playing||(!view.reward&&!view.route.choosing)||slot< -1||slot>5)return;
    if(slot>2&&(!view.act.active||!view.reward||view.route.choosing||!confirm))return;
    auto& w=*wire;
    if(w.server){
        if(w.team.world.act.active||FPlatformTime::Seconds()<w.deadline){
            if(view.route.choosing)w.team.vote(0,w.state.round,slot);
            else w.council.submit(w.team,0,w.state.round,slot,confirm,FPlatformTime::Seconds());
        }
    }else if(view.reward||w.mine.round!=w.state.round){
        w.mine.round=w.state.round;w.mine.choice=slot;
        w.mine.flags=(w.mine.flags&~32)|(confirm?32:0);
    }
    w.nextSend=0;
}
void FCompanyNet::Refresh(){
    if(wire&&wire->browsing){
        auto& d=wire->directory;
        d.queuedRefresh=true;
        if(d.qaMirror)d.qaMiss=true; // QA exercises the public-attribute fallback after pressing R.
    }
}
void FCompanyNet::Visibility(bool open){
    if(!wire||!wire->server||wire->playing||wire->restore||!wire->platform)return;
    auto& d=wire->directory;
    d.issue.Reset();
    if(open)d.wanted=true;
    else d.hide();
}
void FCompanyNet::Pump(){
    if(!retiring)return;
    auto& w=*retiring;
    EOS_Platform_Tick(w.platform);
    w.directory.sync(w.mask);
    if((!w.directory.busy&&w.directory.id.IsEmpty())||FPlatformTime::Seconds()>w.retireAt)retiring.Reset();
}
uint32 FCompanyNet::Repairs()const{return wire?wire->repaired:0;}
uint32 FCompanyNet::Blends()const{return wire?wire->playback.blended:0;}
uint32 FCompanyNet::MonsterBlends()const{return wire?wire->playback.monsterBlends:0;}
bool FCompanyNet::Probe(int phase){
    if(!wire||!wire->directory.probe)return false;
    auto& d=wire->directory;
    if(phase==0){if(!d.pending())d.find();return true;}
    if(phase==1)return !d.pending()&&d.results.Num()==1&&d.results[0].host==d.name&&d.results[0].mode==int(d.campaign)&&d.results[0].route.EndsWith(d.ticket.ToString());
    return !d.pending()&&!d.busy&&d.id.IsEmpty()&&d.results.IsEmpty()&&d.issue.IsEmpty();
}
// Only the isolated LAN test can stage a casualty. The guest still has to
// send the real hold command and sustain it through the host simulation.
void FCompanyNet::TrialDown(){
    if(!wire||!wire->server||!wire->udp||!wire->playing||wire->mask!=3||
        !FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))||
        !FParse::Param(FCommandLine::Get(),TEXT("StoryRun")))return;
    auto& team=wire->team;
    auto& helper=team.heroes[1];
    helper.invuln=5;helper.dashTime=0;helper.velocity={};
    auto& host=team.world;
    host.dead=true;host.hp=0;host.p=helper.p;
    team.heroes[0].dead=true;team.heroes[0].hp=0;team.heroes[0].p=helper.p;
    team.rescues[0]={30,0,-1};
}
void FCompanyNet::TrialDefeat(){
    if(!wire||!wire->server||!wire->udp||!FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))||
        !FParse::Param(FCommandLine::Get(),TEXT("RestoreRun")))return;
    for(auto& h:wire->team.heroes){h.dead=true;h.hp=0;}
    wire->team.world.dead=true;wire->team.world.hp=0;
}
// Playback deliberately trails the host. Bank the latest validated totals
// even when the last frame arrives alongside the host's departure.
const flight::Run& FCompanyNet::Confirmed()const{
    if(wire&&!wire->server&&wire->playing&&wire->received&&wire->state.session==match)
        return wire->state.run;
    return view;
}
void FCompanyNet::Close(bool silent){
    if(!wire)return;
    auto& w=*wire;
    w.store();
    if(!silent&&w.live){
        if(w.server&&w.playing){w.populate();w.publish();}
        for(int k=0;k<3;++k){
            if(w.server){
                for(int i=1;i<4;++i)if(w.mask&(1<<i))w.send(w.peers[i].endpoint,w.endTime?Defeat:Closed);
            }else w.send(w.host,Left,&w.mine,sizeof(w.mine));
        }
        if(w.platform)EOS_Platform_Tick(w.platform);
    }
    if(w.server&&w.platform&&(w.directory.busy||!w.directory.id.IsEmpty())){
        w.directory.hide();w.directory.sync(w.mask);
        w.retireAt=FPlatformTime::Seconds()+5;
        retiring=wire;
    }
    wire.Reset();
}
void FCompanyNet::Step(sail::Cabin& c,float dt,flight::Input input){
    auto& w=*wire;
    changed=false;
    contacts.hasReplacements=false;
    const double now=FPlatformTime::Seconds();
    if(w.platform)EOS_Platform_Tick(w.platform);
    auto& cmd=w.mine;
    cmd.utc=FDateTime::UtcNow().ToUnixTimestamp();
    cmd.move=input.move;cmd.target=input.target;
    if(!w.playing&&(cmd.flags&1)!=int(c.ready)){
        w.nextSend=0;
        if(!w.server&&!c.ready)c.unreadySeq=w.sent+1;
    }
    cmd.rulesRevision=w.state.rulesRevision;
    cmd.flags=(cmd.flags&32)+int(c.ready)+2*int(input.hasTarget)+4*int(input.manual)+8*int(input.revive)+16*int(c.again);
    cmd.epoch=w.state.epoch;cmd.skill+=uint32(input.skill);
    cmd.tuneSerial=c.tuneSerial;cmd.tuneAction=c.tuneAction;
    cmd.lootOrder=w.playing&&match==w.state.session?c.lootOrder:0;
    cmd.ping=c.pingId;cmd.marker=c.marker;cmd.latency=c.ms;
    // Repeat the loadout with Ready so packet loss cannot leave a stale cloak or weapon.
    cmd.practice=!w.playing&&c.camp&&c.seat>=0&&c.seat<4?c.walkers[c.seat].practice:haven::Rehearsal{};
    cmd.pilot=c.pilot;cmd.kit=c.kits[c.pilot];cmd.gear=c.gear;cmd.imprint=c.imprint;cmd.charm=c.charm;
    const auto& plan=c.stop&&c.confirmed?c.proposal:c.fitted;
    if(c.stop&&c.confirmed){
        cmd.kit=plan.skills;cmd.gear=plan.gear;cmd.imprint=plan.imprint;
    }
    FMemory::Memcpy(cmd.copies,plan.copies,sizeof(cmd.copies));cmd.mastery=plan.mastery;
    const auto halt=uint32(c.stop)|(c.confirmed?8u:0u)|(uint32(c.received)<<4);
    if(halt!=cmd.halt)w.nextSend=0;
    cmd.halt=halt;
    cmd.cast+=uint32(input.cast);cmd.dash+=uint32(input.dash);
    if(w.browsing){
        if(w.live)w.directory.poll(now,true);
        c.searching=!w.live||w.directory.pending();
        c.scans=w.directory.searches;
        c.ignored=w.directory.skipped;
        c.fullRooms=w.directory.full;
        c.selfRooms=w.directory.own;
        c.indexFallback=w.directory.alternate;
        c.rows=w.directory.results;
        c.listingError=w.directory.issue;
        if(!w.problem.IsEmpty()||(c.searching&&now-FMath::Max(w.opened,w.directory.started)>22)){
            c.listingError=w.problem.IsEmpty()?TEXT("Timeout (22 s)"):w.problem;
            c.searching=false;
        }
        return;
    }
    if(w.live&&w.problem.IsEmpty()){
        // Keep the fractional interval at low frame rates. Never burst to catch up.
        auto schedule=[&](double period){
            w.nextSend=w.nextSend>now-period?w.nextSend+period:now+period;
        };
        const uint32 previous=w.received;
        const uint32 inputSequence=w.sent+1;
        w.receive(now);
        if(w.server){
            if(w.playing&&cmd.ping!=w.peers[0].cmd.ping)w.mark(0,cmd.marker,now);
            if(w.playing&&cmd.tuneSerial!=w.peers[0].cmd.tuneSerial)w.Tune(0,cmd.tuneAction,now);
            if(w.playing&&cmd.lootOrder&&cmd.lootOrder!=w.peers[0].cmd.lootOrder)w.team.moveLoot(0,cmd.lootOrder);
            w.peers[0].cmd=cmd;
            w.simulate(now,dt,input);
            if(w.platform){
                w.directory.sync(w.mask);
                w.directory.poll(now,false);
                c.indexVerified=w.directory.verified;
                c.indexLate=w.directory.listed&&!c.indexVerified&&now-w.directory.listedAt>10;
                c.wantPublic=w.directory.wanted;c.listing=w.directory.busy;
                c.listingError=w.directory.issue;
            }
            w.populate();
            if(w.playing&&w.saving&&now>=w.nextSave){
                w.store();w.nextSave=now+5;
            }
            c.saveError=w.writeFailed;
            c.ms=0;c.loss=0;
            for(int i=1;i<4;++i)if(w.mask&(1<<i))c.ms=FMath::Max(c.ms,w.peers[i].cmd.latency);
            if(now>=w.nextSend){w.publish();schedule(.05);}
            if(w.playing)w.team.view(0,view);
            c.code=w.code;changed=true;
        }else{
            if(now>=w.nextSend){w.commandTime[inputSequence%128]=now;w.send(w.host,Input,&cmd,sizeof(cmd));schedule(w.playing?.029:.05);}
            changed=previous!=w.received;
            if(changed&&w.playing&&w.state.ack&&inputSequence-w.state.ack<128){
                double elapsed=now-w.commandTime[w.state.ack%128];
                if(elapsed>=0&&elapsed<10)c.ms=FMath::RoundToInt(elapsed*1000);
            }
            c.loss=FMath::RoundToInt(w.lossRate*100);
            if(w.lastFrame){
                c.stale=now-w.lastFrame>1;
                if(now-w.lastFrame>12)w.fail(TEXT("Host unreachable. Rejoin with the same code."),TEXT("Hôte injoignable. Reviens avec le même code."));
            }
        }
        if(changed){
            if(match!=w.state.session){c.stop=c.received=0;c.confirmed=false;c.lootOrder=0;c.again=false;c.newItem=-1;c.chosen=-1;}
            match=w.state.session;
            c.finished=w.state.finished!=0;c.readyAgain=w.state.again;c.partyMask=w.state.roster;
            if(!w.playing&&c.rulesRevision!=w.state.rulesRevision)c.ready=false;
            c.rulesRevision=w.state.rulesRevision;c.challenge=w.state.challenge;
            c.tier=w.state.tier;c.campaign=w.state.mode==1;c.resume=w.state.mode==2;
            c.pingOwner=w.state.pingOwner;c.pingTime=w.state.pingTime;
            c.marker=w.state.marker;
            for(int i=0;i<4;++i){c.scores[i]=w.state.scores[i];c.rescues[i]=w.state.rescues[i];}
            for(int i=0;i<3;++i)c.ballots[i]=w.state.votes[i];
            if(!w.server)c.lastJoined=c.code;
            c.open=w.state.visible!=0;
            if(c.resume){
                const auto& m=w.state.members[w.state.seat];
                c.savedPilot=c.pilot=m.pilot;c.savedKit=m.savedKit;c.savedGear=m.pose.gear;c.savedCharm=m.charm;
                c.savedImprint=w.server&&w.restore?w.restore->team.heroes[0].imprint:w.state.run.imprint;
            }
            c.participants=w.state.participants;c.round=w.state.round;c.answered=w.state.answered;c.secondsLeft=w.state.secondsLeft;
            c.chosen=w.state.selected;c.automatic=w.state.automatic;
            if(w.playing&&!w.server&&(w.state.run.reward||w.state.run.route.choosing)&&w.mine.round==c.round){
                c.chosen=w.mine.choice<3?w.mine.choice:-1;
                if(w.state.run.reward&&!w.state.run.act.active){
                    const int bit=1<<w.state.seat;
                    c.answered=(c.answered&~bit)|((w.mine.flags&32)?bit:0);
                }
            }
            c.pending=false;c.mask=w.state.online;c.seat=w.state.seat;c.playing=w.playing;
            // A guest may have opened a menu just as the host launched.
            if(c.playing||(!w.state.members[c.seat].ready&&(!w.state.ack||w.state.ack>=c.unreadySeq)))
                c.unreadySeq=0;
            for(int i=0;i<4;++i){
                auto& m=w.state.members[i];
                c.party[i]={FString(ANSI_TO_TCHAR(m.name)),m.pilot,m.ready!=0,m.pose};
            }
        }
        if(!c.pending&&!c.playing){
            for(int i=0;i<4;++i){
                auto& target=c.walkers[i];
                if(!(c.mask&(1<<i))){target={};continue;}
                const auto& pose=c.party[i].pose;
                if(!target.placed||w.server||haven::gap(target.p,pose.p)>9.f)target.p=pose.p;
                target.placed=true;
                if(!w.server){
                    if(i==c.seat)target.move(i,input.move,dt);
                    const float gain=FMath::Min(1.f,dt*(i==c.seat&&haven::gap(input.move,{})>.01f?3.f:16.f));
                    target.p.x+=(pose.p.x-target.p.x)*gain;
                    target.p.y+=(pose.p.y-target.p.y)*gain;
                }
                target.dir=pose.dir;target.v=pose.velocity;
            }
        }
        if(c.playing){
            if(!w.server){
                w.playback.render(w.state,c,view,inputSequence,input.move,dt,changed,now,&contacts);
                changed|=view.nFx>0;
            }
            c.pilot=view.pilot;
        }
    }
    if(c.pending&&now-w.opened>22&&w.problem.IsEmpty())
        w.fail(TEXT("22 s timeout. Check code, network and Windows time."),TEXT("Délai de 22 s. Vérifie code, réseau et heure Windows."));
    error=w.problem;
    ended=!error.IsEmpty();
}
