// Injected end-of-act and disk tests. The unattended Windows route has its
// own driver. Never claim this rehearsal as a normal campaign victory.
uint32 journalCopy6=0,journalRevision6=0;
int journalFunds6=0,journalMissing6=0,chosenCell6=-1;
// Controlled III boundary. Stage two *settled* chapters, never a traversal.
// The last three pieces stay in hand. Death goes through a real Mine tick.
// Abandon uses the pause menu, including one cancelled confirmation.
uint32 lossInventory6=0,lossReceipts6=0,lossPilots6=0,lossGoals6=0;
void CampaignLoss6(bool fallen6,bool reopen6){
    auto& stock6=d.collection.rack;
    auto retained6=[&](){
        if(Book.Log.receipts.size()!=2||!Book.Log.sound(stock6)||Book.Log.waiting()||
           !d.otherActive||d.other.seed!=719||r.campaign.chapter!=3||r.campaign.cleared!=2||
           r.campaign.final()||r.route.ending||r.loot.held(r.act)!=14||stock6.wardrobe.next!=9)return false;
        for(int which6=1;which6<=2;++which6){
            const auto* owned6=Book.Log.find(r.campaign.id,which6,0);
            if(!owned6||owned6->mask()!=30)return false;
            for(int j6=0;j6<4;++j6){
                const auto& item6=owned6->finds[j6];
                const int cell6=stock6.locate(item6.stamp.serial);
                if(cell6<0||stock6.at(cell6).piece!=item6.copy.piece||stock6.at(cell6).index!=item6.copy.index||
                   FMemory::Memcmp(&stock6.wardrobe.items[cell6],&item6.stamp,sizeof(item6.stamp)))return false;
            }
        }
        return true;
    };
    if(reopen6){
        if(frame==4){
            Check(!Book.BadCopies&&!d.Active&&!ui.suspended&&d.Profile.runs==1&&r.dead==fallen6&&retained6(),
                TEXT("Reopen after loss, exactly I and II with both boss copies, other adventure intact"));
            Handle(Action::Resume);
            Check(!InFlight&&!d.Active&&d.Profile.runs==1,TEXT("No resurrection or repeated finish"));
        }
        // The last viewport still needs to resolve its postprocess materials.
        // Request exit only once that draw has finished.
        if(frame==10)Shot(TEXT("closed"));
        if(frame==22){
            Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("Last loss view rendered before exit"));
            StopQA();
        }
        return;
    }
    if(frame==3){
        if(d.Serial||!Book.Log.receipts.empty()||flight::playableActs()<3){
            Check(false,TEXT("Fresh profile with III available required"));StopQA();return;
        }
        flight::start(d.other,d.Profile,719,0);flight::beginAct(d.other);d.otherActive=1;
        ui.campaign=true;ui.pilot=0;ui.seed=917;ui.lobby.study=1;Handle(Action::Start);
        for(int which6=1;which6<=2;++which6){
            r.act.started=r.act.done=r.act.taken=30;
            flight::step(r,{});
            SettleSolo();
            if(ui.deliveryFailed||ui.page!=Page::Halt||!r.campaign.halt()||r.campaign.chapter!=which6){
                Check(false,TEXT("Missing staged deposit before loss"));StopQA();return;
            }
            Handle(Action::Advance);
        }
        r.act.started=r.act.done=r.act.taken=14;
        if(!Save()||!d.Active||!retained6()){
            Check(false,TEXT("Bad suspended third chapter"));StopQA();return;
        }
        lossInventory6=FCrc::MemCrc32(&stock6,sizeof(stock6));lossReceipts6=d.ReceiptCRC;
        lossPilots6=d.Profile.pilots;lossGoals6=d.Profile.goals;
        Check(!d.Profile.runs,TEXT("Three unbanked finds, eight secured, no ending"));
    }
    if(fallen6){
        if(frame==9){
            // Emulate the HUD just before its first draw when reopening.
            ui.pilotsBefore=1;ui.goalsBefore=0;
            r.hp=1;r.shield=r.invuln=r.dashTime=0;r.dashCD=2;
            r.nZones=1;r.zones[0]={r.p,{},2.f,.012f,.012f,flight::Mine,11};
        }
    }else{
        if(frame==9||frame==26)Key(EKeys::Escape);
        if(frame==15||frame==32){
            Check(ui.page==Page::Pause&&d.Active,TEXT("Pause keeps the interrupted third chapter"));
            ui.focus=5;Key(EKeys::Enter);
        }
        if(frame==21){
            Check(ui.page==Page::Abandon&&d.Active,TEXT("First confirmation cancelled"));
            Shot(TEXT("confirm"));
        }
        if(frame==38){
            Check(ui.page==Page::Abandon&&d.Active,TEXT("Second confirmation requires explicit submit"));
            ui.focus=1;Key(EKeys::Enter);
        }
    }
    if(frame==55){
        Check(ui.page==Page::Dead&&!InFlight&&!d.Active&&r.dead==fallen6&&(!fallen6||r.lastHit==11)&&
            d.Profile.runs==1&&retained6()&&d.ReceiptCRC==lossReceipts6&&
            FCrc::MemCrc32(&stock6,sizeof(stock6))==lossInventory6,TEXT("Loss in III preserves both receipts and every copy"));
        Check(ui.pilotsBefore==lossPilots6&&ui.goalsBefore==lossGoals6,
            TEXT("Result compares against the profile immediately before finish"));
        Shot(TEXT("lost"));
    }
    if(frame==67)StopQA();
}
void CampaignTour(){
    if(!QA||!Book.Folder.EndsWith(TEXT("CampaignTour")))return;
    auto& rack6=d.collection.rack;
    const bool second=FParse::Param(FCommandLine::Get(),TEXT("CampaignResume"));
    if(frame==2&&FParse::Param(FCommandLine::Get(),TEXT("JournalLarge")))ui.access.text=2;
    if(frame==4&&FParse::Param(FCommandLine::Get(),TEXT("JournalLarge")))
        Check(ui.access.text==2,TEXT("Large text active for this case"));
    if(FParse::Param(FCommandLine::Get(),TEXT("CampaignDeath"))||FParse::Param(FCommandLine::Get(),TEXT("CampaignAbandon"))){
        CampaignLoss6(FParse::Param(FCommandLine::Get(),TEXT("CampaignDeath")),second);return;
    }
    auto pointer6=[&](double x,double y){ui.mouse=TourPoint(x,y);Key(EKeys::LeftMouseButton);};
    if(second){
        if(frame==3){
            Check(d.Active&&!Book.BadCopies&&r.campaign.halt()&&r.campaign.size==4&&Book.Log.receipts.size()==1,
                TEXT("Cold reopen of the first stop, four choices, one durable receipt"));
            Handle(Action::Resume);
        }
        if(frame==13){
            const auto* lot=Receipt(r);
            const int slot=lot?flight::gearSlotOf(lot->finds[3].copy.index):0;
            Check(lot&&lot->edits==3&&lot->mask()==510&&lot->plan.copies[slot]==lot->finds[3].stamp.serial&&
                lot->plan.skills.talents==2&&ui.lobby.proposal.skills.talents==2&&!ui.deliveryFailed&&
                ui.page==Page::Halt&&d.otherActive&&d.other.seed==719&&Book.Log.waiting()==3,
                TEXT("Saved boss copy, gear and tree proposal, independent suspended adventure and reserve"));
            Shot(TEXT("return"));
        }
        if(frame==22){
            const auto before=r.campaign.id;
            auto boundary=MakeUnique<flight::Run>(r);
            const bool advanced=flight::leaveHalt(*boundary,ui.lobby.proposal,4);
            Check(advanced&&boundary->campaign.id==before&&boundary->campaign.chapter==2&&
              boundary->level==r.level&&boundary->xp==r.xp&&boundary->need==r.need&&boundary->stack(47)==2&&
              boundary->talents==2&&boundary->campaign.size==r.campaign.size&&flight::valid(*boundary),
              TEXT("Injected II entry, exactly the saved XP, threshold, ranks and confirmed tree"));
            Log(FString::Printf(TEXT("ENTRY act=%d xp=%.9g need=%.9g level=%d gear=%d choices=%d"),int(boundary->campaign.chapter),
                boundary->xp,boundary->need,boundary->level,int(boundary->talents),int(boundary->campaign.size)));
            StopQA();
        }
        return;
    }
    if(frame==3){
        Check(FCompanyNet::TrialCampaign(Book.Folder),TEXT("Host 2013 to 2014, pending hand, halt and next map on disk"));
        Check(!d.Serial&&Book.Log.receipts.empty(),TEXT("Isolated clean profile"));
        d.Profile.pilots=511;d.Profile.mastery[6]=6000;d.Profile.talents[6]=1;
        d.Profile.coins=670;
        flight::start(d.other,d.Profile,719,0);flight::beginAct(d.other);d.otherActive=1;
        for(int i=0;i<12;++i)rack6.deposit(0,uint16(1|(4<<6)));
        ui.campaign=true;ui.pilot=6;ui.seed=917;ui.lobby.study=1;
        Handle(Action::Start);
        Check(d.Active&&r.campaign.chapter==1&&!r.campaign.cleared&&r.talents==1,
            TEXT("Start creates a single seeded campaign"));
        for(int id:{47,5,47}){
            ++r.level;++r.act.offered;r.choice[0]=id;r.choice[1]=2;r.choice[2]=3;
            r.gift=flight::Normal;r.reward=true;flight::choose(r,0);
        }
        r.level=r.act.offered=7;r.need=78;r.xp=77.5f;
        r.act.started=r.act.taken=r.act.done=494;
        r.act.patrol=50;r.p=flight::land(r.act).sites[4].p;
        r.hp=60;r.power.cooldown=3;
    }
    if(frame==6){
        Check(r.act.live[4]==1&&r.campaign.size==3&&r.nEnemies>0,TEXT("Staged guardian and a twice-chosen card"));
        for(int i=0;i<r.nEnemies;++i)if(r.enemies[i].type==20)r.enemies[i].hp=0;
    }
    if(frame==10){
        auto disk=MakeUnique<FLedger>();
        const bool read=disk->Open(true);
        Check(read&&r.act.won()&&r.reward&&r.level==8&&!r.campaign.cleared&&disk->Data.Run.reward&&
            disk->Data.Run.choice[0]==r.choice[0]&&disk->Log.receipts.empty()&&disk->Data.Run.xp==r.xp,
            TEXT("Interrupted before deposit, last-hit offer and exact XP persisted"));
        ui.index=0;Handle(Action::Choose);
    }
    if(frame==15){
        const auto* lot=Receipt(r);
        Check(lot&&r.campaign.halt()&&!r.route.ending&&d.Active&&!ui.deliveryFailed&&ui.page==Page::Halt&&
            lot->mask()==510&&Book.Log.waiting()==4&&d.Profile.coins==670+r.coins,
            TEXT("Eight copies, four in reserve, no conversion and no early ending"));
        if(!lot||ui.deliveryFailed){StopQA();return;}
        auto disk=MakeUnique<FLedger>();
        const bool read=disk->Open(true);
        Check(read&&disk->Data.Run.campaign.size==4&&disk->Log.waiting()==4&&
            flight::bankAct(disk->Data.Run,disk->Data.collection,disk->Log,0)==0&&disk->Data.Serial==d.Serial,
            TEXT("Receipt and mutation survive re-read and replay"));
        TArray<uint8> data6;
        bool intact=FFileHelper::LoadFileToArray(data6,*Book.Path(d.Serial%2))&&data6.Num()>int32(sizeof(FVoyage));
        if(intact){
            data6.Last()^=1;
            intact=!FLedger::DecodeLedger(data6,disk->Data,disk->Log);
            data6.Pop();
            intact&=!FLedger::DecodeLedger(data6,disk->Data,disk->Log);
        }
        Check(intact,TEXT("Reject corrupted and truncated personal reserves"));
        journalCopy6=lot->finds[3].stamp.serial;
        chosenCell6=rack6.locate(journalCopy6);
        Check(chosenCell6==15,TEXT("Boss copy has a stable serial"));
        if(chosenCell6<0){StopQA();return;}
        journalFunds6=d.Profile.coins;journalRevision6=rack6.wardrobe.revision;
        journalMissing6=r.tick;
        Shot(TEXT("stop"));
    }
    if(frame==23)pointer6(913,418);
    if(frame==27){
        Check(ui.page==Page::Armory&&ui.back==Page::Halt&&ui.outfitHero==r.pilot,TEXT("Armory from the stop"));
        ui.selectedItem=chosenCell6;ui.focus=1;
    }
    if(frame==32)Shot(TEXT("gear"));
    if(frame==36)Key(EKeys::J);
    if(frame==39){
        Check(ui.readingBuild&&ui.selectedItem==chosenCell6,TEXT("Journal during gear comparison"));
        Key(EKeys::Gamepad_DPad_Down);
    }
    if(frame==41)Key(EKeys::Gamepad_DPad_Down);
    if(frame==45)Shot(TEXT("powers"));
    if(frame==48)Key(EKeys::Right);
    if(frame==52){Check(ui.buildAct==1,TEXT("Filter by act"));Shot(TEXT("origin"));}
    if(frame==55)Key(EKeys::Right);
    if(frame==59){
        Check(ui.buildLine==flight::gearSlotOf(rack6.at(chosenCell6).index),TEXT("Forecast opens on the inspected item"));
        Shot(TEXT("forecast"));
    }
    if(frame==63)Key(EKeys::Gamepad_FaceButton_Right);
    if(frame==67){
        Check(ui.page==Page::Armory&&!ui.readingBuild&&ui.selectedItem==chosenCell6&&ui.focus==1&&
             d.Profile.coins==journalFunds6&&rack6.wardrobe.revision==journalRevision6&&r.tick==journalMissing6,
             TEXT("Return to exact comparison, no charge, no simulation tick"));
        Key(EKeys::Enter);
    }
    if(frame==71){
        const int slot=flight::gearSlotOf(rack6.at(chosenCell6).index);
        Check(rack6.equipped(r.pilot,slot)==chosenCell6&&ui.lobby.proposal.copies[slot]==journalCopy6&&
            !r.campaign.copies[slot],TEXT("Wear this boss copy, only in the proposal"));
        Key(EKeys::Escape);
    }
    if(frame==78)pointer6(1050,487);
    if(frame==83){
        Check(ui.page==Page::Armory&&ui.vaultTab==1,TEXT("Forge available at the stop"));
        ui.selectedItem=chosenCell6;ui.smithOp=2;ui.smithLine=-1;
        journalRevision6=rack6.wardrobe.revision;
        journalFunds6=d.Profile.coins;
    }
    if(frame==86)Key(EKeys::Enter);
    if(frame==89){
        Check(ui.pendingShop==3&&ui.offerPrice==170,TEXT("Quote for rerolling the active item"));
        Shot(TEXT("quote"));
    }
    if(frame==90)Key(EKeys::Escape);
    if(frame==92){
        Check(ui.pendingShop<0&&d.Profile.coins==journalFunds6&&rack6.wardrobe.revision==journalRevision6,
              TEXT("Cancelled quote does not roll, spend or change the revision"));
        Key(EKeys::Enter);
    }
    if(frame==95)Key(EKeys::Enter);
    if(frame==98){
        const int slot=flight::gearSlotOf(rack6.at(chosenCell6).index);
        const auto& stamp=rack6.wardrobe.items[chosenCell6];
        Check(journalFunds6-d.Profile.coins==170&&rack6.wardrobe.revision==journalRevision6+1&&
            stamp.serial==journalCopy6&&!FMemory::Memcmp(&stamp.traits,&ui.lobby.proposal.imprint.slots[slot],sizeof(stamp.traits)),
            TEXT("One charge, one revision, actual traits retained in the proposal"));
        Key(EKeys::Escape);
    }
    if(frame==108)pointer6(1251,416);
    if(frame==113){
        Check(ui.page==Page::Tree&&ui.treeHero==r.pilot,TEXT("Tree for the same hero"));
        ui.index=96;Handle(Action::Train);ui.index=1;Handle(Action::Train);
        Check(d.Profile.talents[6]==2&&ui.lobby.proposal.skills.talents==2&&r.talents==1,TEXT("Branch refunded and reassigned once"));
    }
    if(frame==116)Key(EKeys::Gamepad_Special_Left);
    if(frame==121){
        Check(ui.readingBuild&&ui.page==Page::Tree,TEXT("Journal during redistribution"));
        Shot(TEXT("talents"));
    }
    if(frame==123)Key(EKeys::J);
    if(frame==127)Key(EKeys::Escape);
    if(frame==134)pointer6(1195,333);
    if(frame==141){
        Check(ui.page==Page::Armory&&ui.vaultTab==3&&ui.reserveCount==4,TEXT("Full Vault, four protected arrivals"));
        Shot(TEXT("reserve"));
    }
    if(frame==145){
        Check(rack6.work(0,true,d.Profile.coins),TEXT("Explicitly dismantled one duplicate on test profile"));
        ui.collection=d.collection;
        Key(EKeys::K);
    }
    if(frame==150){
        auto* lot=Receipt(r);
        Check(lot&&Book.Log.waiting()==3&&rack6.locate(lot->finds[4].stamp.serial)==0&&
              rack6.at(0).piece==lot->finds[4].copy.piece&&rack6.wardrobe.items[0].traits.lines[0]==lot->finds[4].stamp.traits.lines[0],
              TEXT("Recovered exact reserved copy into the free slot"));
        Key(EKeys::Escape);
    }
    if(frame==158){
        Check(ui.page==Page::Halt&&r.tick==journalMissing6&&r.campaign.size==4&&d.Active&&!ui.deliveryFailed,TEXT("Frozen halt retains the four choices"));
        Handle(Action::Suspend);
        Check(ui.suspended&&d.Active&&!InFlight,TEXT("Suspend without finishing"));
        StopQA();
    }
}
