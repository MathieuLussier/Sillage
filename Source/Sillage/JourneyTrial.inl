// End-to-end campaign proof. Every change to the run goes through the same
// menu, host command, choice and movement paths as ordinary play.
// Separate from the injected close-of-combat tests in CampaignTrial.inl.
struct FJourneyProof {
    bool enabled=false,opened=false,joined=false,sent=false,fast=false,unchanged=false,load=false,reopen=false;
    bool complete=false,streets=false;
    int streetShot=0;
    int step=0,began=0,until=0,act=0,priorOffer=0,combat=0,last=-1,guard=0;
    int cell=-1,lane=0,slot=0,fee=0,op=0,funds=0,stops=0,found=0;
    uint32 serial=0,revision=0,seed=917,visit=0;
    double beganAt=0,stopAt=0,choosingAt=0,menus=0,rest=0;
    TArray<float> crowd,quiet;
    int castAt=0,procAt=0;
    int band=-1,picture=-5,sampleAct=0,imageGaps=0;
    float imagePeak=0,separation=-1;
    double sampleAt=0;
    FString spacing;
    int traversal=0,sampleTime=-1,measured=0,scope=0,branch=0;
    int traceAct=0,liveAct=0,omenWait=0,groundAct=0,receiptWait=0,fallAct=0,saluteAct=0;
    double oldMenus=0,readAtRest=0,restPages=0,resultPages=0;
    int readRoom=0;
    int readAt=0,readTime=0,readChoices=0,readAct=0;
    uint32 readSerial=0;
    flight::Preparation plan{};
    flight::Inscription beforeCraft{};
    TUniquePtr<flight::Run> prior;
} travel;
void BeginJourney(){
    travel.enabled=QA&&FParse::Param(FCommandLine::Get(),TEXT("Journey"));
    if(!travel.enabled)return;
    // Request only a world seed. The normal independent draw chooses
    // every successive region, boss, encounter, reward and hand.
    FParse::Value(FCommandLine::Get(),TEXT("JourneySeed="),travel.seed);
    FParse::Value(FCommandLine::Get(),TEXT("UntilStop="),travel.until);
    FParse::Value(FCommandLine::Get(),TEXT("JourneyVisit="),travel.visit);
    if(!peerTest)FParse::Value(FCommandLine::Get(),TEXT("JourneyExplore="),travel.scope);
    travel.fast=!peerTest&&FParse::Param(FCommandLine::Get(),TEXT("JourneyFast"));
    travel.streets=peerTest&&FParse::Param(FCommandLine::Get(),TEXT("SplitRoutes"));
    travel.unchanged=FParse::Param(FCommandLine::Get(),TEXT("KeepKit"));
    travel.load=FParse::Param(FCommandLine::Get(),TEXT("ContinueJourney"));
    travel.reopen=FParse::Param(FCommandLine::Get(),TEXT("InspectVault"));
    travel.beganAt=FPlatformTime::Seconds();
    ui.lobby.study=flight::RandomCrossing;
    if(peerTest)d.Options.french=peerTest%2;
    else if(FParse::Param(FCommandLine::Get(),TEXT("JourneyLarge")))ui.access.text=2;
    if(!peerTest&&!travel.fast)if(auto* limiter=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
        limiter->Set(60.f,ECVF_SetByCode);
    Log(FString::Printf(TEXT("JOURNEY seed=%u peer=%d normalRules=1 fast=%d resume=%d openVault=%d noEdit=%d visit=%u explore=%d delay=%d"),
        travel.seed,peerTest,int(travel.fast),int(travel.load),int(travel.reopen),int(travel.unchanged),
        travel.visit,travel.scope,int(FParse::Param(FCommandLine::Get(),TEXT("SimLag")))));
    Log(FString::Printf(TEXT("JOURNAL controls=4 language=%s size=%d"),d.Options.french?TEXT("fr"):TEXT("en"),int(ui.access.text)));
}
void TravelShot(const TCHAR* name){
    const FString tag6=FString::Printf(TEXT("A%d-%s"),travel.act,name);
    travel.picture=frame;Shot(*tag6);
}
// Sample the previous rendered pose. A menu transition by itself
// proves neither the guardian identity nor a visible fall.
void JourneyCurtain(const flight::Run& h){
    if(FScreenshotRequest::IsScreenshotRequested())return;
    if(travel.fallAct==travel.act){
        // An unobscured fall alone could also mean the celebration was
        // removed. Observe the same world after the handoff to the party.
        if(travel.saluteAct==travel.act||Stage.closingTime6<(ui.finale()?1.58f:1.25f))return;
        travel.saluteAct=travel.act;
        Log(FString::Printf(TEXT("SALUTE act=%d ruler=%d seconds=%.6f crown=%.6f final=%d"),
            travel.act,h.campaign.ruler()+1,Stage.closingTime6,Stage.crownScale6,int(ui.finale())));
        TravelShot(TEXT("salute"));
        return;
    }
    if(Stage.curtainRuler6!=h.campaign.ruler()||Stage.curtainPose6<.46f||Stage.curtainPose6>.82f)return;
    travel.fallAct=travel.act;
    Log(FString::Printf(TEXT("CURTAIN act=%d ruler=%d pose=%.6f final=%d crown=%.6f"),
        travel.act,Stage.curtainRuler6+1,Stage.curtainPose6,int(ui.finale()),Stage.crownScale6));
    TravelShot(TEXT("fall"));
}
void TravelPointer(double x,double y){
    ui.mouse=TourPoint(x,y);
    Key(EKeys::LeftMouseButton);
}
void FinishTravel(bool success,const TCHAR* detail){
    if(travel.complete)return;
    travel.complete=true;
    Check(success,detail);
    Log(FString::Printf(TEXT("TRAVEL completed=%d stopCount=%d menus=%.3fs rests=%.3fs total=%.3fs clocks=2 haltJournal=%.3fs resultJournal=%.3fs"),
        int(success),travel.stops,travel.menus,travel.rest,FPlatformTime::Seconds()-travel.beganAt,
        travel.restPages,travel.resultPages));
    if(Net.wire)LeaveParty(true);
    StopQA();
}
void JourneyLedger(const flight::Run& h){
    auto disk=MakeUnique<FLedger>();
    bool durable=disk->Open(true)&&disk->Data.Serial==d.Serial&&disk->Log.sound(disk->Data.collection.rack);
    const int challenge6=h.rules.challenge;
    Check(durable&&challenge6>=0&&challenge6<4&&h.route.active&&
          disk->Data.records[1][challenge6]>=h.campaign.cleared&&
          ui.records[1][challenge6]==disk->Data.records[1][challenge6],
          TEXT("Completed act recorded with the receipt, including a final card"));
    for(int act6=1;act6<=h.campaign.cleared;++act6){
        const auto* lot=disk->Log.find(h.campaign.id,act6,h.act.seat);
        durable&=lot&&(lot->mask()&16)&&lot->mask()==h.campaign.secured(act6);
        if(!lot)continue;
        for(int site6=1;site6<flight::SiteCount;++site6){
            const auto& item=lot->finds[site6-1];
            const auto& expected=h.campaign.spoils[act6-1][site6-1];
            durable&=item.copy.index==expected.index&&item.copy.piece==expected.piece;
            if(!item.copy.piece)continue;
            const int where=disk->Data.collection.rack.locate(item.stamp.serial);
            durable&=bool(item.held)==(where<0);
            Log(FString::Printf(TEXT("PARCEL act=%d owner=%d site=%d serial=%u model=%d held=%u"),act6,h.act.seat,
                site6,item.stamp.serial,int(item.copy.index),item.held));
        }
    }
    Check(durable,TEXT("Every receipt and copy read from the same durable ledger"));
    if(travel.scope){
        const auto& area6=h.act;
        const int mandatory6=travel.scope==2?510:190;
        int caches6=0,events6=0;
        for(int i6=0;i6<flight::supplyCount(area6);++i6)caches6+=int(bool(area6.beat[0]&(1<<i6)));
        for(int i6=0;i6<flight::encounterCount(area6);++i6)events6+=int(bool(area6.beat[0]&flight::encounterFlag(i6)));
        const bool chamber6=(area6.beat[0]&flight::chamberFlag(7))!=0;
        Log(FString::Printf(TEXT("VISIT act=%d scope=%d sites=%d secured=%d supplies=%d events=%d chamber=%d"),
            h.campaign.chapter,travel.scope,area6.done,h.campaign.secured(h.campaign.chapter),caches6,events6,int(chamber6)));
        Check((h.campaign.secured(h.campaign.chapter)&mandatory6)==mandatory6&&
              (travel.scope!=2||(events6==flight::encounterCount(area6)&&caches6==flight::supplyCount(area6)&&chamber6)),
              TEXT("Optional itinerary, loot and personal marks completed before the gate"));
    }
}
void JourneyStop(const flight::Run& h){
    auto& j=travel;auto& c=ui.lobby;auto& rack=d.collection.rack;
    const int act6=h.campaign.cleared;
    if(!j.stopAt){
        j.stopAt=FPlatformTime::Seconds();j.began=frame;++j.stops;
        j.prior=MakeUnique<flight::Run>(h);
        j.plan=c.proposal;
        JourneyLedger(h);
        Check(!h.reward&&!h.route.ending&&h.act.offered==h.level&&h.campaign.halt()&&
            h.campaign.size&&ui.page==Page::Halt&&(h.campaign.secured(act6)&16),TEXT("Stop after final XP, all choices and boss loot"));
        const auto* lot=Receipt(h);
        if(!lot){FinishTravel(false,TEXT("Receipt unavailable"));return;}
        j.serial=lot->finds[3].stamp.serial;j.cell=rack.locate(j.serial);
        j.slot=flight::gearSlotOf(lot->finds[3].copy.index);
        j.step=lot->edits;
        Log(FString::Printf(TEXT("STOP act=%d t=%d:%d level=%d xp=%.9g need=%.9g choices=%d copy=%u shards=%d balance=%d"),
            act6,h.seconds,h.tick,h.level,h.xp,h.need,h.campaign.size,j.serial,h.campaign.rewardAt(act6),d.Profile.coins));
        const bool held6=j.cell<0&&lot->finds[3].held&&j.serial!=0;
        if(held6)Check(j.unchanged&&j.scope>0,TEXT("Boss copy held in reserve on long route"));
        if((j.cell<0&&!held6)||Ensures){FinishTravel(false,TEXT("Stop inspection"));return;}
    }
    const int t=frame-j.began;
    if(t==8)TravelShot(TEXT("stop"));
    if((j.until==act6||act6==flight::playableActs())&&t>=116){
        if(t==116){
            if(peerTest)Check(c.received==act6,TEXT("Personal receipt acknowledged after save"));
            if(!peerTest)Handle(Action::Suspend);
            if(peerTest)FFileHelper::SaveStringToFile(TEXT("ok"),*(Book.Folder/FString::Printf(TEXT("Stop%d-%u.ok"),act6,j.visit)));
        }
        if(t<125)return;
        if(peerTest==1)for(int member6=2;member6<=partySize;++member6){
            const FString path=FPaths::ProjectSavedDir()/FString::Printf(TEXT("BancEssai/Peer%d/Stop%d-%u.ok"),member6,act6,j.visit);
            if(!IFileManager::Get().FileExists(*path))return;
        }
        FinishTravel(!Ensures,TEXT("Saved at the preview boundary without final victory"));return;
    }
    // An already saved Forge purchase belongs to this halt. Do not
    // spend it again after reopening the process.
    if(!j.unchanged&&!(j.load&&j.stops==1&&j.step)){
        // The boss may drop a common item with no trait slots. The parcel
        // still proves its deposit. Use only this same owner's fresh lot,
        // prioritising the boss if its normal Forge quote permits an edit.
        if(t==14){
            const auto* freshStop6=Receipt(h);
            if(!freshStop6){FinishTravel(false,TEXT("Missing fresh lot"));return;}
            j.fee=0;
            for(int depotSite6:{4,1,2,3,5,6,7,8}){
                const auto& find6=freshStop6->finds[depotSite6-1];
                if(!find6.copy.piece||find6.held)continue;
                const int candidateCell6=rack.locate(find6.stamp.serial);
                if(candidateCell6<0)continue;
                // The paid group route must demonstrate a change on every
                // account. Add to a vacant line, otherwise remove one:
                // rerolling a full piece may legitimately leave it identical.
                // Preserve the solo reroll witness and its actual receipt.
                for(int trialOrdinal6:{1,peerTest?3:4,peerTest?4:3,2}){
                    const int freshCost6=rack.craftPrice(candidateCell6,trialOrdinal6,-1);
                    if(!freshCost6||freshCost6>d.Profile.coins)continue;
                    j.serial=find6.stamp.serial;j.cell=candidateCell6;
                    j.slot=flight::gearSlotOf(find6.copy.index);
                    j.fee=freshCost6;j.op=trialOrdinal6;
                    Log(FString::Printf(TEXT("OUTFIT act=%d owner=%d site=%d serial=%u slot=%d grade=%d op=%d price=%d"),
                        act6,h.act.seat,depotSite6,j.serial,j.slot,flight::grade(find6.copy.piece),j.op,j.fee));
                    break;
                }
                if(j.fee)break;
            }
            if(!j.fee){FinishTravel(false,TEXT("No affordable trait edit in this fresh lot"));return;}
            TravelPointer(931,419);
        }
        if(t==20){
            Check(ui.page==Page::Armory&&ui.outfitHero==h.pilot,TEXT("Opened this hero’s armory"));
            // These fresh profiles have one page. Never write the selected
            // item or the comparison focus to make the check pass.
            if(j.cell<0||j.cell>=16){FinishTravel(false,TEXT("Unexpected inventory page"));return;}
            TravelPointer(1189+97.75*(j.cell%4),358+96*(j.cell/4));
        }
        if(t==21)ui.mouse=TourPoint(1189+97.75*(j.cell%4),358+96*(j.cell/4));
        if(t==22)Key(EKeys::C);
        if(t==23){
            Check(ui.selectedItem==j.cell&&ui.focus==1&&ui.dragCell<0&&
                !FMemory::Memcmp(j.plan.copies,c.proposal.copies,sizeof(j.plan.copies))&&!c.confirmed,
                TEXT("Pointer selected the exact copy, comparison changed no slot"));
            TravelShot(TEXT("compare"));
        }
        if(t==24)Key(EKeys::J);
        if(t==28){Check(ui.readingBuild&&ui.selectedItem==j.cell,TEXT("Journal open during comparison"));TravelShot(TEXT("build"));}
        if(t==30)Key(EKeys::Gamepad_DPad_Right);
        if(t==33){Check(ui.buildAct==1,TEXT("Visible history from I"));TravelShot(TEXT("history"));}
        if(t==35)Key(EKeys::Gamepad_FaceButton_Right);
        if(t==39){Check(ui.selectedItem==j.cell&&ui.focus==1&&!ui.readingBuild,TEXT("Selection and focus restored"));Key(EKeys::Enter);}
        if(t==43){
            Check(c.proposal.copies[j.slot]==j.serial,TEXT("Newly received copy selected for departure"));
            Key(EKeys::Escape);
        }
        if(t==51)TravelPointer(1060,488);
        if(t==57){
            Check(ui.page==Page::Armory&&ui.vaultTab==1,TEXT("Entered the Forge"));
            j.funds=d.Profile.coins;j.revision=rack.wardrobe.revision;
            if(rack.craftPrice(j.cell,j.op,-1)!=j.fee||j.funds<j.fee){
                FinishTravel(false,TEXT("Forge quote changed during consultation"));return;
            }
            j.beforeCraft=rack.wardrobe.items[j.cell].traits;
            TravelPointer(1167+106*(j.cell%4),277+114*(j.cell/4));
        }
        if(t==59)TravelPointer(151+215*j.op,761);
        if(t==60)Key(EKeys::Gamepad_Special_Right);
        if(t==61){
            Check(ui.readingBuild&&ui.selectedItem==j.cell&&ui.smithOp==j.op&&ui.smithLine==-1&&
                d.Profile.coins==j.funds&&rack.wardrobe.revision==j.revision&&!c.confirmed,
                TEXT("Journal preserves selected Forge operation without debit"));
            TravelShot(TEXT("quote"));
        }
        if(t==62)Key(EKeys::Gamepad_FaceButton_Right);
        if(t==63||t==71||t==75)Key(EKeys::Enter);
        if(t==65){Check(ui.pendingShop==3&&ui.offerPrice==j.fee,TEXT("Quoted price matches Forge rules"));TravelShot(TEXT("forge"));}
        if(t==67)Key(EKeys::Escape);
        if(t==70)Check(ui.pendingShop<0&&d.Profile.coins==j.funds&&rack.wardrobe.revision==j.revision,TEXT("Cancelled quote without payment or reroll"));
        if(t==79){
            Check(rack.wardrobe.revision==j.revision+1&&d.Profile.coins==j.funds-j.fee&&
                !FMemory::Memcmp(&rack.wardrobe.items[j.cell].traits,&c.proposal.imprint.slots[j.slot],sizeof(rack.wardrobe.items[j.cell].traits)),
                TEXT("Confirmed exactly one Forge mutation and debit"));
            const bool modifiedLines6=FMemory::Memcmp(&j.beforeCraft,&rack.wardrobe.items[j.cell].traits,sizeof(j.beforeCraft))!=0;
            Check(ui.receiptCount&&ui.receipts[0].copySerial==j.serial&&ui.receipts[0].delta==-j.fee&&
                ui.receipts[0].sameValues==(j.op==4&&!modifiedLines6),TEXT("Receipt shows actual Forge outcome"));
            if(!modifiedLines6&&j.op==4&&!peerTest)
                Log(TEXT("REROLL Same trait values after payment, no new inscription"));
            else Check(modifiedLines6,TEXT("New inscription differs from the paid item's original traits"));
            Log(FString::Printf(TEXT("PAID act=%d owner=%d serial=%u before=%d after=%d cost=%d"),
                act6,h.act.seat,j.serial,j.funds,d.Profile.coins,j.fee));
            Key(EKeys::Escape);
        }
        if(t==87)TravelPointer(1235,414);
        if(t==90){
            Check(ui.page==Page::Tree&&ui.treeHero==h.pilot,TEXT("Edit this hero’s tree"));
            const uint32 occupied6=d.Profile.talents[h.pilot]&7u;
            j.lane=occupied6&1?0:occupied6&2?1:occupied6&4?2:(act6-1)%3;
            TravelPointer(157,390+128*j.lane);
        }
        if(t==92&&!d.Profile.talents[h.pilot])Key(EKeys::Gamepad_FaceButton_Bottom);
        if(t==94){
            Check(ui.focus==j.lane&&c.proposal.skills.talents==(1u<<j.lane),TEXT("Existing talent selected before refund"));
            Key(EKeys::Gamepad_LeftTrigger);
        }
        if(t==96){
            Check(!d.Profile.talents[h.pilot]&&!c.proposal.skills.talents,TEXT("Branch points actually returned"));
            Key(EKeys::Gamepad_DPad_Right);
        }
        if(t==98)Key(EKeys::Enter);
        if(t==100){
            Check(ui.focus==(j.lane+1)%3&&c.proposal.skills.talents==(1u<<((j.lane+1)%3)),
                  TEXT("Spent a real point and refunded the previous branch"));
            TravelShot(TEXT("branch"));
        }
        if(t==101)Key(EKeys::Gamepad_Special_Left);
        if(t==103){Check(ui.readingBuild,TEXT("Journal while editing tree"));TravelShot(TEXT("tree"));}
        if(t==104)Key(EKeys::Gamepad_DPad_Down);
        if(t==106){
            Check(ui.readingBuild&&ui.buildAct==0&&ui.buildLine==1&&!c.confirmed,
                  TEXT("Current and planned technique with no confirmation"));
            auto sample6=MakeUnique<flight::Run>(h);
            flight::previewPreparation(*sample6,c.proposal);
            Log(FString::Printf(TEXT("PREVIEW act=%d oldPower=%.9g newPower=%.9g oldShift=%.9g newShift=%.9g focus=%d nextFocus=%d"),
                act6,flight::powerDelay(h),flight::powerDelay(*sample6),flight::techniqueDelay(h),
                flight::techniqueDelay(*sample6),flight::focusRanks(h),flight::focusRanks(*sample6)));
            TravelShot(TEXT("technique"));
        }
        if(t==107)Key(EKeys::J);
        if(t==109){
            Check(!ui.readingBuild&&!c.confirmed&&ui.focus==(j.lane+1)%3&&
                  c.proposal.skills.talents==(1u<<ui.focus),TEXT("Journal returned to the new branch without confirming"));
            Key(EKeys::Escape);
        }
    }
    if(t==112){
        Check(ui.page==Page::Halt&&h.tick==j.prior->tick&&h.seconds==j.prior->seconds&&h.hp==j.prior->hp&&
            h.xp==j.prior->xp&&h.need==j.prior->need&&h.level==j.prior->level,TEXT("No time, healing or XP during preparation"));
        j.plan=c.proposal;
        Check(flight::admissible(h,j.plan),TEXT("Valid confirmed plan"));
        TravelShot(TEXT("prepared"));
    }
    if(t==116){
        if(Ensures){FinishTravel(false,TEXT("Preparation failed"));return;}
        TravelPointer(1120,825);
    }
    if(t==123&&peerTest&&c.stop)Check(c.confirmed,TEXT("Ready confirmed locally"));
    if(t>1700)FinishTravel(false,TEXT("No common departure after readiness"));
}
bool JourneyBoot(){
    auto& j=travel;
    auto& c=ui.lobby;
    if(j.complete)return false;
    if(frame<8)return false;
    if(j.reopen){
        if(frame==8){
            bool all=Book.Log.receipts.size()==flight::ActCount&&d.Profile.runs==1&&!d.Active;
            for(const auto& lot:Book.Log.receipts)for(const auto& item:lot.finds)
                if(item.copy.piece)all&=item.held||d.collection.rack.locate(item.stamp.serial)>=0;
            Check(all&&Book.Log.sound(d.collection.rack),TEXT("Cold launch with four durable lots and one victory"));
            TravelPointer(1440,675);
        }
        if(frame==16){
            Check(ui.page==Page::Armory&&ui.vaultTab==3,TEXT("Vault open after process restart"));
            TravelShot(TEXT("vault"));Key(EKeys::Escape);
        }
        if(frame==24)TravelPointer(315,273);
        if(frame==32)Key(EKeys::Enter);
        if(frame==40)FinishTravel(!Ensures&&InFlight&&r.campaign.chapter==1&&!r.campaign.size&&r.level==1&&
            !r.campaign.cleared&&Book.Log.receipts.size()==flight::ActCount&&r.campaign.id!=Book.Log.receipts.front().id,
            TEXT("Fresh game without inherited powers or duplicate deposits"));
        return false;
    }
    if(!peerTest){
        if(!j.opened){
            if(frame==9)TravelShot(TEXT("home"));
            if(frame==12)TravelPointer(315,273);
            if(!j.load){
                if(frame==17)Check(ui.page==Page::Pilots,TEXT("Play solo from home"));
                if(frame>=18&&frame<32&&ui.page==Page::Pilots&&ui.pilot!=journeytest::players[0]&&!(frame%2))Key(EKeys::Right);
                if(frame==34){ui.seed=j.seed;TravelShot(TEXT("start"));}
                if(frame==37)TravelPointer(1350,855);
            }
            // A cold resume after the last receipt can finish directly
            // inside Action::Resume, without ever re-entering combat.
            if(InFlight||(j.load&&ui.page==Page::Results&&r.campaign.final()&&!d.Active))j.opened=true;
            if(frame>90&&!j.opened)FinishTravel(false,TEXT("Start from the solo menu"));
            return false;
        }
        return true;
    }
    if(!j.opened){
        if(!j.sent){
            c.pilot=journeytest::players[peerTest-1];
            c.campaign=true;c.wantPublic=false;c.resume=j.load&&peerTest==1;
            if(peerTest==1)Handle(Action::Local);
            else{
                if(!FFileHelper::LoadFileToString(c.code,*LobbyFile())||c.code.IsEmpty())return false;
                Handle(Action::Join);
            }
            j.sent=true;
        }
        if(c.playing){j.opened=true;return true;}
        if(!Net.wire||FPlatformTime::Seconds()-j.beganAt>135){
            Log(Net.error);FinishTravel(false,TEXT("Local lobby unavailable"));return false;
        }
        if(c.pending||c.mask==0)return false;
        if(peerTest==1&&!j.joined){
            j.joined=FFileHelper::SaveStringToFile(c.code,*LobbyFile());
            if(j.joined)Log(TEXT("LISTEN"));
        }
        if(!c.ready&&!(frame%8))TravelPointer(1051,852);
        if(c.mask==(1<<partySize)-1&&peerTest==1){
            for(int i=0;i<partySize;++i)if(!c.party[i].ready)return false;
            if(!j.began){j.began=frame;TravelShot(TEXT("start"));}
            if(frame-j.began==5)TravelPointer(1351,852);
        }
        return false;
    }
    if(!c.playing){Log(Net.error);FinishTravel(false,TEXT("Lost active party"));return false;}
    return true;
}
// Real wall-clock intervals between PlayerTicks. Keep simulation time,
// menu time and capture stalls separate. Match consecutive samples to
// one load band within the same act instead of measuring frame deltas
// clamped by the fixed-step driver.
void JourneyFrameTime(const flight::Run& shown,double now6){
    auto& j=travel;
    const int chapter6=shown.campaign.chapter;
    const int band6=shown.nEnemies<=2&&shown.nShots<=3&&shown.nZones==0?0:
        shown.nEnemies>=12?1:-1;
    const bool live6=ui.page==Page::Play&&!ui.readingBuild&&!ui.pickOpen&&
        !shown.reward&&!shown.dead&&!shown.route.ending&&!shown.campaign.halt()&&
        !ui.farewell()&&flight::guardianShot(shown)<0&&band6>=0&&chapter6==j.act;
    if(live6&&j.band==band6&&j.sampleAct==chapter6&&j.measured!=chapter6&&j.sampleAt>0){
        const float ms6=float((now6-j.sampleAt)*1000.);
        if(frame>j.picture+2){
            (band6?j.crowd:j.quiet).Add(ms6);
        }else{
            ++j.imageGaps;j.imagePeak=FMath::Max(j.imagePeak,ms6);
        }
    }
    j.band=live6?band6:-1;j.sampleAt=now6;j.sampleAct=chapter6;
    const auto& seats6=ui.lobby;
    if(peerTest!=1||!seats6.host||!seats6.playing||seats6.mask!=(1<<partySize)-1||
        shown.reward||shown.campaign.halt()||shown.route.ending||chapter6!=j.act||
        journeytest::distance2(shown.p,seats6.party[0].pose.p)>.0001f)return;
    for(int left6=0;left6<partySize;++left6)for(int right6=left6+1;right6<partySize;++right6){
        const auto& p6=seats6.party[left6].pose;
        const auto& q6=seats6.party[right6].pose;
        if(p6.hp<=0||q6.hp<=0)continue;
        const float distance6=journeytest::distance2(p6.p,q6.p);
        if(distance6>j.separation){
            j.separation=distance6;
            j.spacing=FString::Printf(TEXT("SPACING act=%d t=%d:%d first=%d second=%d ax=%.5f ay=%.5f bx=%.5f by=%.5f metres=%.5f"),
                j.act,shown.seconds,shown.tick,left6,right6,p6.p.x,p6.p.y,q6.p.x,q6.p.y,FMath::Sqrt(distance6));
        }
    }
}
void LogJourneyFrames(){
    auto& j=travel;
    for(int i=0;i<2;++i){
        auto& samples6=i?j.crowd:j.quiet;
        if(!samples6.Num())continue;
        samples6.Sort();
        const int n6=samples6.Num();
        Log(FString::Printf(TEXT("FRAME_MS act=%d band=%s samples=%d p50=%.4f p95=%.4f peak=%.4f quality=%d"),
            j.act,i?TEXT("crowd"):TEXT("quiet"),n6,samples6[(n6-1)/2],samples6[(n6*95-1)/100],
            samples6.Last(),int(ui.quality)));
        samples6.Reset();
    }
    Log(FString::Printf(TEXT("CAPTURE_MS act=%d excluded=%d peak=%.4f"),j.act,j.imageGaps,j.imagePeak));
    j.imageGaps=0;j.imagePeak=0;
    if(!j.spacing.IsEmpty()){Log(j.spacing);j.spacing.Reset();}
    j.separation=-1;
}
void MeasureJourney(const flight::Run& h,double now6){
    auto& j=travel;
    const int instant6=60*h.seconds+h.tick;
    if(j.sampleTime<0)j.sampleTime=j.load?instant6:0;
    const int elapsed6=FMath::Max(0,instant6-j.sampleTime);
    j.sampleTime=instant6;
    // Interval classification based on the last confirmed sight. A distant
    // patrol in a different part of the map does not imply local combat.
    bool close6=flight::guardianShot(h)>=0;
    for(int i=0;i<h.nEnemies&&!close6;++i)
        close6=journeytest::distance2(h.p,h.enemies[i].p)<196.f;
    for(int i=0;i<h.nZones&&!close6;++i){
        const auto& z=h.zones[i];
        close6=(flight::timedDamage(z)||z.kind==flight::Beam||z.kind==flight::Drain)&&journeytest::boundary(z,h.p)<3;
    }
    (close6?j.combat:j.traversal)+=elapsed6;
    // A journal opened at a halt is already inside REST. Neither those
    // pages nor the results screen belong to the following act's menu time.
    const int reading6=ui.readingBuild?(h.campaign.halt()?1:h.campaign.final()?2:0):0;
    if(reading6!=j.readRoom){
        if(j.readRoom==1)j.restPages+=now6-j.readAtRest;
        if(j.readRoom==2)j.resultPages+=now6-j.readAtRest;
        j.readAtRest=now6;j.readRoom=reading6;
    }
    const bool deciding6=h.reward||(ui.readingBuild&&!reading6);
    if(deciding6&&!j.choosingAt)j.choosingAt=now6;
    if(!deciding6&&j.choosingAt){j.menus+=now6-j.choosingAt;j.choosingAt=0;}
    if(j.stopAt||!(h.campaign.halt()||h.campaign.final())||j.measured==j.act)return;
    j.measured=j.act;LogJourneyFrames();
    Log(FString::Printf(TEXT("TIMES act=%d travel=%.3f combat=%.3f choiceReal=%.3f samples=confirmed nearby=14m step=%d moveSteps=%d combatSteps=%d"),
            j.act,j.traversal/60.,j.combat/60.,j.menus-j.oldMenus,instant6,j.traversal,j.combat));
    j.oldMenus=j.menus;j.traversal=j.combat=0;
    int raised6=0;
    for(int k=0;k<h.campaign.size;++k){
        const auto& pick6=h.campaign.journal[k];
        if(pick6.kind!=flight::ChoiceEntry::Card)continue;
        Log(FString::Printf(TEXT("HISTORY act=%d source=%d level=%d power=%d rank=%d current=%d"),
            pick6.chapter(),pick6.source(),int(pick6.level),int(pick6.id),int(pick6.rank),h.stack(pick6.id)));
        if(pick6.chapter()!=1)continue;
        for(int n=k+1;n<h.campaign.size;++n){
            const auto& later6=h.campaign.journal[n];
            if(later6.kind==pick6.kind&&later6.id==pick6.id&&later6.chapter()>1&&later6.rank>pick6.rank&&
                h.stack(pick6.id)>=later6.rank){raised6=pick6.id+1;break;}
        }
    }
    Log(FString::Printf(TEXT("UPGRADED act=%d power=%d active=%d"),j.act,raised6-1,h.stack(raised6-1)));
    if(h.campaign.final()&&!peerTest&&!j.unchanged)
        Check(raised6>0,TEXT("Power chosen in I raised later and active in IV"));
}
// Observe a real solo activation, after Step assigned the delay. Never
// trigger an ability or grant a bonus to obtain a measurement.
void JourneyBattle(int before6,float lock6){
    const int map6=r.campaign.chapter;
    if(!map6||map6>flight::ActCount||r.campaign.halt()||r.route.ending)return;
    if(r.modLock>lock6&&travel.procAt!=map6){
        travel.procAt=map6;
        Log(FString::Printf(TEXT("RUNE act=%d t=%d:%d lock=%.9g enemies=%d"),map6,r.seconds,r.tick,r.modLock,r.nEnemies));
    }
    if(r.casts<=before6||travel.castAt==map6||r.nEnemies<=0||r.pilot!=3||r.power.ticks!=26)return;
    // Some hits immediately reduce the cooldown. Do not misclassify
    // a simultaneous proc or a free cast as a baseline duration.
    const float delay6=flight::powerDelay(r);
    if(r.power.cooldown!=delay6||delay6<=0)return;
    travel.castAt=map6;
    const auto critical6=flight::criticalSources(r);
    int focus6=r.perks[56];
    for(int i6=25;i6<=34;++i6)focus6+=r.perks[i6];
    Log(FString::Printf(TEXT("BATTLE act=%d cast=%d t=%d:%d enemies=%d ticks=%d cd=%.9g tree=%d max=%.9g crit=%.9g helmet=%.9g amulet=%d sigil=%d charm=%d set=%d cloak=%d meta=%d mastery=%d rank=%d"),
        map6,r.casts,r.seconds,r.tick,r.nEnemies,int(r.power.ticks),r.power.cooldown,r.talents,r.maxHp,
        critical6.talent,critical6.helmet,flight::roll(r.gear.pieces[5]),int(bool(r.route.sigils&4)),
        int(r.charm==3),int(flight::setCount(r.gear,3)>=2),int(flight::design(r.gear.cloak)==8),
        int(bool(r.meta[12])),focus6,r.rankValue(27)));
    for(int i6=0;i6<flight::Slots;++i6){
        const auto& ink6=r.imprint.slots[i6].lines;
        Log(FString::Printf(TEXT("WEARING act=%d slot=%d copy=%u item=%d traits=%d,%d,%d,%d,%d,%d"),
            map6,i6,r.campaign.copies[i6],int(r.gear.pieces[i6]),int(ink6[0]),int(ink6[1]),int(ink6[2]),int(ink6[3]),int(ink6[4]),int(ink6[5])));
    }
}
void JourneyTick(){
    if(!JourneyBoot())return;
    auto& j=travel;auto& c=ui.lobby;
    const auto& h=peerTest?Net.Confirmed():r;
    const auto& route6=h.campaign;
    if(Ensures||ui.deliveryFailed||ui.page==Page::Dead||c.saveError){
        Log(FString::Printf(TEXT("INTERRUPTED page=%d time=%d health=%.2f source=%d sites=%d save=%d deposit=%d"),
             int(ui.page),h.seconds,h.hp,h.lastHit,h.act.done,int(c.saveError),int(ui.deliveryFailed)));
        FinishTravel(false,TEXT("Campaign interrupted"));return;
    }
    const double now=FPlatformTime::Seconds();
    if(now-j.beganAt>6600){FinishTravel(false,TEXT("Route timeout"));return;}
    if(route6.chapter!=j.act){
        if(j.prior){
            const auto& old=*j.prior;
            Check(old.campaign.chapter+1==route6.chapter&&old.campaign.id==route6.id&&old.seed==h.seed&&
                old.pilot==h.pilot&&old.level==h.level&&old.need==h.need&&old.xp==h.xp&&
                old.campaign.size==route6.size&&!FMemory::Memcmp(old.campaign.journal,route6.journal,sizeof(route6.journal)),
                TEXT("Same hero, exact XP, next threshold, all power choices"));
            Check(!FMemory::Memcmp(route6.copies,j.plan.copies,sizeof(route6.copies))&&
                !FMemory::Memcmp(&h.gear,&j.plan.gear,sizeof(h.gear))&&h.talents==int(j.plan.skills.talents)&&
                !FMemory::Memcmp(&h.imprint,&j.plan.imprint,sizeof(h.imprint)),TEXT("Real copies, trait rolls and talents in the next map"));
            Log(FString::Printf(TEXT("REST act=%d elapsed=%.3fs"),j.act,now-j.stopAt));
            j.rest+=now-j.stopAt;j.stopAt=0;j.prior.Reset();j.fee=0;
        }
        j.act=route6.chapter;
        Check(flight::valid(h)&&h.seed==j.seed&&h.pilot==journeytest::players[peerTest?peerTest-1:0]&&
            (!peerTest||route6.roster==(1<<partySize)-1),TEXT("Normal draw with agreed roster"));
        Log(FString::Printf(TEXT("ENTRY act=%d peer=%d seat=%d seed=%u region=%d guardian=%d t=%d:%d level=%d xp=%.9g need=%.9g choices=%d tree=%d"),
            j.act,peerTest,h.act.seat,h.seed,route6.region,route6.guardian,h.seconds,h.tick,h.level,h.xp,h.need,route6.size,h.talents));
        j.last=-1;
    }
    JourneyFrameTime(Current(),now);
    MeasureJourney(h,now);
    if(j.scope&&!route6.halt()&&!route6.final()){
        const auto task6=journeytest::detour(h,j.scope);
        const int key6=task6.site*100+task6.kind*10+task6.number;
        if(j.branch!=key6){
            j.branch=key6;
            Log(FString::Printf(TEXT("DETOUR act=%d scope=%d site=%d goal=%d step=%d t=%d:%d"),
                j.act,j.scope,task6.site,task6.kind,task6.number,h.seconds,h.tick));
        }
    }
    if(j.last!=h.act.done||frame%1800==0){
        j.last=h.act.done;
        Log(FString::Printf(TEXT("PATH act=%d t=%d:%d sites=%d live=%d hp=%.1f x=%.2f y=%.2f kills=%d lvl=%d offers=%d"),
            j.act,h.seconds,h.tick,j.last,h.nEnemies,h.hp,h.p.x,h.p.y,h.kills,h.level,route6.size));
    }
    if(route6.halt()){
        if(ui.farewell()){
            JourneyCurtain(h);
            return;
        }
        JourneyStop(h);return;
    }
    if(route6.final()&&ui.page==Page::Results){
        if(!j.stopAt){
            j.stopAt=now;
            JourneyLedger(h);
            Check(h.route.ending&&d.Profile.runs==1&&Book.Log.receipts.size()==flight::ActCount,TEXT("Single ending after four deposits"));
            Log(FString::Printf(TEXT("BALANCE seat=%d earned=%d goals=%d account=%d"),
                h.act.seat,h.coins,peerTest?0:ui.closingShards,d.Profile.coins));
            TravelShot(TEXT("farewell"));j.found=0;
        }
        // The first shot is a world view. Wait for the local UI, including
        // its cinematic and a complete draw of the actual results panel.
        if(ui.finale()){JourneyCurtain(h);return;}
        if(++j.found==4)TravelShot(TEXT("results"));
        if(j.found==8){j.readSerial=d.Serial;Key(EKeys::J);}
        if(j.found==10){
            Check(ui.readingBuild&&route6.size&&ui.page==Page::Results,TEXT("Cumulative journal from the last screen"));
            TravelShot(TEXT("journal"));
        }
        if(j.found==12)Key(EKeys::Gamepad_FaceButton_Right);
        if(j.found==15)Check(!ui.readingBuild&&ui.page==Page::Results&&d.Serial==j.readSerial&&d.Profile.runs==1,
                            TEXT("Results still open, no second finish or credit"));
        if(j.found>=16&&now-j.stopAt>(peerTest==1?7.:4.))FinishTravel(!Ensures,TEXT("Full adventure without injected progress"));
        return;
    }
    if(c.finished||h.route.ending){FinishTravel(false,TEXT("Early end"));return;}
    if(j.streets&&partySize==2&&j.act==2&&ui.page==Page::Play&&!ui.pickOpen&&!h.reward&&
       !h.dead&&c.mask==3&&!FScreenshotRequest::IsScreenshotRequested()){
        const auto& hostPose6=c.party[0].pose;
        const auto& guestPose6=c.party[1].pose;
        const int streetMilestone6=journeytest::streetMilestone(h,hostPose6.p,guestPose6.p);
        if(streetMilestone6==j.streetShot+1&&hostPose6.hp>0&&guestPose6.hp>0){
            const auto& ways6=flight::land(h.act).sites;
            j.streetShot=streetMilestone6;
            Log(FString::Printf(TEXT("STREETS act=2 step=%d t=%d:%d seat=%d region=%d done=%d started=%d ax=%.5f ay=%.5f bx=%.5f by=%.5f hpA=%.2f hpB=%.2f x1=%.5f y1=%.5f x2=%.5f y2=%.5f x3=%.5f y3=%.5f"),
                streetMilestone6,h.seconds,h.tick,h.act.seat,h.campaign.region,h.act.done,h.act.started,
                hostPose6.p.x,hostPose6.p.y,guestPose6.p.x,guestPose6.p.y,hostPose6.hp,guestPose6.hp,
                ways6[1].p.x,ways6[1].p.y,ways6[2].p.x,ways6[2].p.y,ways6[3].p.x,ways6[3].p.y));
            TravelShot(streetMilestone6==1?TEXT("separate"):TEXT("together"));return;
        }
    }
    // Observe the previous draw instead of inferring the sign from the seed.
    if(Stage.omenChapter6==j.act&&ui.page==Page::Play&&!h.reward&&!h.dead&&
       !(h.act.started&16)&&frame>=j.omenWait&&!FScreenshotRequest::IsScreenshotRequested()){
        // Keep the very first submitted terrain as well as a settled sign.
        // A missing floor on entry must remain diagnosable.
        if(j.groundAct!=j.act&&Stage.tracePieces6>=4){
            // In the accelerated editor study the camera moves eight
            // simulation steps per draw. Twelve such draws clear the fork.
            j.groundAct=j.act;j.omenWait=frame+(j.fast?2:12);TravelShot(TEXT("opening"));
        }
        const bool trace6=j.traceAct!=j.act&&Stage.tracePieces6>=4&&frame>=j.omenWait;
        const bool live6=j.liveAct!=j.act&&Stage.livePieces6>=4&&Stage.omenStrength6>.68f&&frame>=j.omenWait;
        if(trace6||live6){
            if(trace6)j.traceAct=j.act;else j.liveAct=j.act;
            j.omenWait=frame+6;
            Log(FString::Printf(TEXT("OMEN act=%d kind=%d site=%d pieces=%d t=%d:%d"),
                j.act,trace6?1:2,trace6?0:Stage.omenSite6,trace6?Stage.tracePieces6:Stage.livePieces6,h.seconds,h.tick));
            TravelShot(trace6?TEXT("trace"):TEXT("sign"));
        }
    }
    // A guest presents a short history behind the confirmed host step.
    // Never timestamp a picture from a snapshot that has not been drawn.
    const auto& visible6=Current();
    const bool sameView6=visible6.campaign.chapter==j.act&&visible6.campaign.id==route6.id;
    if(!j.guard&&sameView6&&(visible6.act.started&16)){
        j.guard=j.act;j.found=0;j.receiptWait=0;TravelShot(TEXT("entry"));
    }
    if(j.guard&&!(h.act.started&16)){j.guard=0;j.found=0;}
    if(j.guard==j.act&&sameView6&&!(visible6.act.done&16)){
        const float proofWindow6=flight::guardianShot(visible6);
        if(!(j.found&1)&&proofWindow6>=flight::Entrance*.5f){j.found|=1;TravelShot(TEXT("arena"));}
        if(proofWindow6<0)for(int guardTrace6=0;guardTrace6<visible6.nEnemies;++guardTrace6){
            const auto& guardCase6=visible6.enemies[guardTrace6];
            if(guardCase6.type!=20)continue;
            const int scenePass6=guardCase6.phase?4:2;
            if(!(j.found&scenePass6)&&guardCase6.age>flight::Entrance){
                int announced6=0;float due6=60;
                for(int mark6=0;mark6<visible6.nZones;++mark6){
                    const auto& area6=visible6.zones[mark6];
                    if(area6.source!=20||area6.time<=0)continue;
                    // An active drain still has time left on the ground,
                    // but its attack window has already closed.
                    const float lead6=area6.kind==flight::Drain?flight::drainDelay(area6):area6.time;
                    if(lead6<=0)continue;
                    ++announced6;
                    due6=FMath::Min(due6,lead6);
                }
                if(!announced6||FScreenshotRequest::IsScreenshotRequested()){++j.receiptWait;break;}
                Log(FString::Printf(TEXT("VISIBLE act=%d phase=%d shapes=%d due=%.5f waits=%d display=%d:%d confirmed=%d:%d"),
                    j.act,int(guardCase6.phase),announced6,due6,j.receiptWait,
                    visible6.seconds,visible6.tick,h.seconds,h.tick));
                j.found|=scenePass6;j.receiptWait=0;
                TravelShot(guardCase6.phase?TEXT("second"):TEXT("first"));
            }
            break;
        }
    }
    // A solo reader may pause to inspect their decisions. Exercise this
    // only outside offers and cinematic windows, once per travelled act.
    if(!peerTest&&ui.page==Page::Play&&!ui.pickOpen&&!h.reward&&!h.dead&&!(h.act.started&16)&&
        route6.size&&h.level>=2&&!FScreenshotRequest::IsScreenshotRequested()&&
        (j.readAt||(j.readAct!=j.act&&j.traceAct==j.act&&frame>j.omenWait))){
        if(!j.readAt){
            j.readAt=frame;j.readTime=h.seconds*60+h.tick;j.readChoices=route6.size;j.readSerial=d.Serial;
            Key(EKeys::Gamepad_RightThumbstick);
        }
        const int age6=frame-j.readAt;
        if(age6==3){
            Check(ui.readingBuild&&ui.buildAct==0,TEXT("Active powers available during travel"));
            TravelShot(TEXT("powers"));
        }
        if(age6==5)Key(EKeys::Right);
        if(age6==7){
            Check(ui.readingBuild&&ui.buildAct==1&&route6.size==j.readChoices&&
                h.seconds*60+h.tick==j.readTime&&d.Serial==j.readSerial,TEXT("Solo history pauses the world without a save or choice"));
            Log(FString::Printf(TEXT("READ act=%d at=%d choices=%d serial=%u"),j.act,j.readTime,j.readChoices,j.readSerial));
            Key(EKeys::Gamepad_FaceButton_Right);
        }
        if(age6>=8){
            Check(!ui.readingBuild&&ui.page==Page::Play,TEXT("Return to the same game"));
            j.readAt=0;j.readAct=j.act;
        }
        return;
    }
    if(!h.reward||h.dead||flight::guardianShot(h)>=0)return;
    const auto token=flight::handToken(h);
    const int selection=journeytest::pick(h);
    if(j.priorOffer!=int(token)){
        j.priorOffer=int(token);
        Log(FString::Printf(TEXT("OFFER act=%d token=%u group=%d type=%d choice=%d id=%d"),j.act,token,peerTest,h.gift,selection,h.choice[selection]));
        if(h.level==2&&!(j.found&32)){j.found|=32;TravelShot(TEXT("offer"));}
        return;
    }
    if(now-j.choosingAt<.24)return;
    if(peerTest){
        if(c.round==token&&(c.participants&(1<<c.seat))&&!(c.answered&(1<<c.seat)))Net.Choose(selection);
    }else if(ui.pickOpen){ui.index=selection;Handle(Action::Choose);}
}
