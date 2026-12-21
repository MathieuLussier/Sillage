// FSky · permanent account and personal preparation. The host never sees
// inventory cells, suspended solo runs, costs or a copy of the ledger.
flight::Delivery* Receipt(const flight::Run& h){
    return Book.Log.recent(h.campaign.id,h.campaign.cleared,h.act.seat);
}
void ReadReceipt(const flight::Run& h){
    ui.reserveCount=Book.Log.waiting();
    ui.newFinds=ui.heldFinds=ui.heldMask=0;
    for(auto& id:ui.receivedSerial)id=0;
    if(const auto* lot=Receipt(h)){
        for(int i=1;i<flight::SiteCount;++i){
            const auto& x=lot->finds[i-1];
            ui.receivedSerial[i]=x.stamp.serial;
            ui.newFinds+=x.copy.piece!=0;ui.heldFinds+=int(x.held);if(x.held)ui.heldMask|=1<<i;
        }
    }
}
bool Arrivals(const flight::Run& h){
    if(!h.campaign.cleared)return true;
    const int n=flight::bankAct(h,d.collection,Book.Log,h.act.seat);
    if(n<0||!Receipt(h)){
        ui.deliveryFailed=true;
        Notice(d.Options.french?TEXT("Dépôt incomplet. La partie est conservée."):TEXT("Deposit failed. Your adventure is preserved."));
        return false;
    }
    ui.collection=d.collection;
    ReadReceipt(h);
    return true;
}
void PrepareHalt(const flight::Run& h){
    auto& c=ui.lobby;
    // This local shot starts only after the receipt was saved. Reloading
    // a stop or retrying a failed save never grants or stages a second one.
    ui.lastStandAt=!ui.deliveryFailed&&ui.watchedCourt==h.campaign.chapter&&h.campaign.halt()?ui.time:-10.f;
    ui.watchedCourt=0;
    c.stop=h.campaign.chapter;c.confirmed=false;
    ui.page=Page::Halt;ui.back=Page::Halt;ui.pilot=h.pilot;
    ui.haltFocus=0;ui.buildAct=ui.buildLine=ui.buildOffset=0;
    ui.pickOpen=ui.termsOpen=ui.actChart=ui.trialPanel=ui.readingBuild=false;
    ui.canUndoRack=false;ui.heldCell=-1;ui.batch={};ui.batching=false;
    ui.soloDeadline=ui.soloSeconds=0;
    c.help=false;c.proposal=flight::prepare(h);
    if(const auto* lot=Receipt(h);lot&&lot->edits)c.proposal=lot->plan;
    ReadReceipt(h);
    acc=hold=0;cast=dash=skill=false;
}
void ReadyForTravel(const flight::Run& h){
    auto& c=ui.lobby;
    c.stop=0;c.confirmed=false;c.help=false;
    ui.preview.Reset();ui.focus=0;ui.announcedOffer=0;ui.seenSites=-1;ui.completedSite=-1;
    ui.actSeen=0;ui.actFindUntil=0;ui.lootFocus=0;
    ui.back=Page::Home;ui.page=Page::Play;ui.readingBuild=ui.pickOpen=false;
    ui.previewCard=-1;ui.pickHover=false;ui.canUndoRack=false;ui.heldCell=-1;
    ui.announcedOffer=0;ui.offerAt=-10;ui.key=FKey();ui.callTime=0;
    acc=hold=0;cast=dash=skill=false;
    Stage.Focus=FVector2D(h.p.x*.86,h.p.y*.8);Stage.ResetEffects();
}
// Mutations in the Forge and talent tree use the same quoted prices,
// rollback and profile checks as preparation in town. Only changed parts
// replace the frozen kit. An unrelated profile never becomes a silent edit.
bool SaveEdit(int edit){
    if(!edit||!ui.haltEditor())return Save();
    auto& h=Current();
    auto* lot=Receipt(h);
    if(!h.campaign.halt()||!lot)return false;
    const auto old=lot->plan;
    const auto flags=lot->edits;
    auto plan=ui.lobby.proposal;
    const auto actual=flight::prepare(d.Profile,d.collection.rack,h.pilot);
    if(edit&1){
        plan.gear=actual.gear;plan.imprint=actual.imprint;
        FMemory::Memcpy(plan.copies,actual.copies,sizeof(plan.copies));
    }
    if(edit&2){
        plan.skills.talents=actual.skills.talents;
        plan.skills.rank=FMath::Min<uint32>(h.campaign.budget,actual.skills.rank);
    }
    if(!flight::admissible(h,plan)){
        Notice(d.Options.french?TEXT("Vérifie les points disponibles pour cette partie."):TEXT("Check this adventure’s available points."));
        return false;
    }
    lot->plan=plan;lot->edits|=edit;
    if(!Save()){lot->plan=old;lot->edits=flags;return false;}
    ui.lobby.confirmed=false;ui.lobby.proposal=plan;
    return true;
}
void SettleSolo(){
    if(!d.Active||(!r.campaign.halt()&&!r.campaign.final()))return;
    ui.deliveryFailed=false;
    if(Arrivals(r)){
        // The last card can close the chapter outside the simulation step.
        UpdateRecord(r);
        flight::settleAccount(d.Profile,r);
        ui.deliveryFailed=!Save();
    }
    if(r.campaign.halt()||ui.deliveryFailed){PrepareHalt(r);return;}
    const auto prior=d.Profile;
    const auto endings=d.collection.endings;
    ui.goalsBefore=prior.goals;ui.pilotsBefore=prior.pilots;
    flight::recordVictory(d.collection,r);flight::finish(d.Profile,r);
    // The receipt has already settled the adventure. Only goal rewards
    // remain, including the case of a profile at its currency limit.
    ui.closingShards=d.Profile.coins-prior.coins;
    d.Active=0;
    if(!Save()){
        d.Active=1;d.Profile=prior;d.collection.endings=endings;
        ui.deliveryFailed=true;PrepareHalt(r);return;
    }
    ui.collection=d.collection;
    ui.lobby.stop=0;InFlight=false;ui.suspended=false;
    ui.victoryAt=ui.time;Music.Fire(49);ui.page=Page::Results;
}
bool HaltCommand(Action a){
    auto& h=Current();
    auto& c=ui.lobby;
    if(a==Action::ClaimReserve){
        if(ui.page!=Page::Armory||((InFlight||c.playing)&&(!h.campaign.halt()||!ui.haltEditor()||c.confirmed)))return true;
        const auto prior=d.collection.rack;
        const auto old=Book.Log;
        const int claimedCount=Book.Log.claim(d.collection.rack);
        if(!claimedCount||!Save()){
            d.collection.rack=prior;Book.Log=old;ui.sound=3;
            if(!claimedCount)Notice(d.Options.french?TEXT("Libère un emplacement dans le coffre."):TEXT("Make room in the vault."));
            return true;
        }
        ui.collection=d.collection;ui.canUndoRack=false;ui.batch={};ui.batching=false;ui.heldCell=-1;
        ReadReceipt(h);
        Notice(d.Options.french?FString::Printf(TEXT("Retour au coffre · %d"),claimedCount):FString::Printf(TEXT("Returned to the vault · %d"),claimedCount));
        return true;
    }
    if(a==Action::Resave){
        if(!ui.deliveryFailed)return true;
        if(c.playing){
            ui.deliveryFailed=false;CreditParty();
            if(!ui.deliveryFailed&&c.received!=h.campaign.cleared)ui.deliveryFailed=!Save();
            if(!ui.deliveryFailed){
                c.received=h.campaign.cleared;
                if(h.campaign.final()){
                    c.stop=0;ui.page=Page::Results;InFlight=false;ui.noticeUntil=0;
                    ui.victoryAt=ui.time;Music.Fire(49);
                }
            }
        }else SettleSolo();
        return true;
    }
    if(a!=Action::Advance)return false;
    if(ui.page!=Page::Halt||ui.readingBuild||ui.deliveryFailed||!h.campaign.halt()||
       h.campaign.chapter>=flight::playableActs()||!Receipt(h)||!flight::admissible(h,c.proposal))return true;
    if(c.playing){
        if(!c.confirmed&&!Save())return true;
        c.confirmed=!c.confirmed;return true;
    }
    if(!InFlight||!d.Active)return true;
    const auto prior=MakeUnique<flight::Run>(r);
    if(!flight::leaveHalt(r,c.proposal))return true;
    if(!Save()){r=*prior;return true;}
    ReadyForTravel(r);
    return true;
}
