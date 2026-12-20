// Visit the real tree, then open both pairs per lane with F. Training runs
// on a scratch Run. The tree and the active hero must survive the comparison.
void SchoolTrial(int step){
    const int index=step%33,book=step/33%3,hero=step/(33*3)%flight::NPilots;
    if(step==0){
        InFlight=false;inspectOffers=true;ui.page=Page::Tree;ui.last=Page::Tree;
        ui.entered=ui.time-1;ui.measuredSchools.Reset();ui.mouse=TourPoint(20,800);
        ui.studying=false;ui.heldMouse=false;ui.noticeUntil=0;
    }
    ui.access.text=step<33*3*flight::NPilots?0:2;
    const int pair=(index-21)/2;
    const int node=index<21?index:(pair>=3?15:6)+pair%3;
    const bool compare=index>=21&&index%2==0;
    ui.measureSchools=index<21||compare;
    if(!compare){
        ui.treeHero=hero;ui.studyBook=book;ui.studyLane=node%3;
        ui.focus=node;ui.comparing=-1;
        if(index>=21)Key(EKeys::F);
    }else if(ui.comparing!=hero*3+node%3+(pair>=3?3*flight::NPilots:0)||
             ui.studyBook!=book||ui.treeHero!=hero||(book&&ui.samples[0]==ui.samples[1])){
        Check(false,TEXT("School comparison, selected hero and independent endings"));
    }
    if(ui.access.text==2&&book>0){
        // Alternate between both sides of the tree and all three triggers.
        const int choice=hero%6;
        const int first=(choice>=3?15:6)+choice%3;
        if(index==first)Shot(*FString::Printf(TEXT("talent-%d-%d"),hero,book));
        if(compare&&pair==choice)Shot(*FString::Printf(TEXT("compare-%d-%d"),hero,book));
    }
}

// Keep the collection distinct from the inventory of the last run. Level
// exhaustion is a constructed state. The first hand uses the real deal.
uint64 previousDiscoveries=0;
// A legendary ring can supply Burn even when its ordinary counterpart
// cannot. Keep the same pilot, card and preview through both changes.
flight::Arsenal priorChronicleRack;
int priorChronicleCharm=0;
void ChronicleGearTrial(int at){
    auto& rack=ui.collection.rack;
    if(at==0){
        priorChronicleRack=rack;priorChronicleCharm=ui.charm;ui.charm=0;
        rack={};rack.prepare();
        rack.deposit(flight::gearIndex(4,1),uint16(1|(3<<6)),617);
        rack.deposit(flight::gearIndex(4,1),uint16(1|(19<<6)|0x8000),613);
        Check(rack.assign(0,0,4)&&rack.consistent(),TEXT("Ordinary ring prepared for the Chronicles"));
        ui.section=3;ui.focus=35;ui.guideHero=0;ui.guideRank=1;
    }
    if(at==1||at==3||at==5){
        if(!ui.preview){Check(false,TEXT("Live preview missing"));return;}
        const auto& view=*ui.preview;
        const auto stamp=rack.imprint(0);
        Check(view.pilot==0&&view.gear.pieces[4]==rack.kit(0).pieces[4]&&view.imprint.sound(view.gear)&&
            !FMemory::Memcmp(&stamp,&view.imprint,sizeof(stamp)),TEXT("Chronicles read exact equipped copy"));
        Check(flight::soloCandidate(view,35)==(at==3),TEXT("Only the legendary ring unlocks Kindling on this hero"));
        if(at==1)Shot(TEXT("record-ordinary"));
        if(at==3)Shot(TEXT("record-legendary"));
    }
    if(at==2||at==4)Check(rack.assign(0,at==2?1:0,4),TEXT("Switch copy without changing pilot"));
    if(at==6){rack=priorChronicleRack;ui.charm=priorChronicleCharm;}
}
bool CollectionTrial(int n){
    if(n<0)return false;
    if(n==0){
        flight::start(r,{},51479,0);flight::beginAct(r);
        r.level=6;r.act.offered=5;r.pending=2;r.hp=11;r.shield=7;
        for(int i=0;i<flight::NPerks;++i)r.perks[i]=3;
        for(int i=0;i<flight::ClassCards;++i)r.artRank(i)=3;
        flight::step(r,{});
        Check(r.reward&&r.premium&&flight::overdrive(r)&&
            r.choice[0]!=1&&r.choice[1]!=1&&r.choice[2]!=1,TEXT("Saturation offers a new oath instead of the current oath"));
        ui.page=Page::Play;ui.pickOpen=true;ui.previewCard=-1;
        ui.access={};ui.access.reducedMotion=true;ui.focus=1;
        ui.offerAt=ui.time-1;ui.announcedOffer=flight::handNumber(r.act);
        ui.mouse=TourPoint(50,800);ui.noticeUntil=0;
        Shot(TEXT("oath-saturated"));return true;
    }
    if(n<=3){
        // Cover all nine texts, including the first oath with no replacement.
        r.pending=0;r.premium=false;ui.access.text=2;
        for(int j=0;j<3;++j)r.choice[j]=3*(n-1)+j;
        Shot(*FString::Printf(TEXT("oath-%d"),n-1));
        return true;
    }
    if(n==4){
        previousDiscoveries=d.Profile.found;
        d.Profile.found=(uint64(1)<<flight::NPerks)-1;
        flight::start(r,{},19727,4);r.perks[5]=r.perks[45]=r.perks[50]=r.perks[51]=3;
        InFlight=false;ui.pickOpen=false;ui.page=Page::Log;ui.back=Page::Home;
        ui.pilot=0;ui.access={};ui.mouse=TourPoint(48,814);
        return true;
    }
    if(n<=10){
        constexpr int entries[]={45,50,51,25,29,59};
        ui.section=3;ui.focus=entries[n-5];
        Shot(*FString::Printf(TEXT("record-%d"),ui.focus));
        return true;
    }
    if(n<24){
        if(n==11){ui.focus=25;Key(EKeys::Q);}
        if(n==12){
            Check(ui.guideHero==8&&ui.pilot==0&&r.pilot==4,TEXT("Collection changes only the inspected hero"));
            Key(EKeys::Three);
        }
        if(n==13){
            Check(ui.guideRank==3&&ui.preview&&ui.preview->pilot==8,TEXT("Collection rank and Necromancer preview"));
            Key(EKeys::F);Shot(TEXT("record-term"));
        }
        if(n==14){
            Check(ui.lookupRune!=0,TEXT("Collection definition on keyboard"));
            Key(EKeys::Gamepad_LeftShoulder);
        }
        if(n==15){
            Check(!ui.guideHero&&!ui.lookupRune,TEXT("Collection gamepad next hero"));
            Key(EKeys::Gamepad_FaceButton_Top);
        }
        if(n==16){Check(ui.guideRank==1,TEXT("Collection gamepad rank wrap"));Key(EKeys::Gamepad_DPad_Right);}
        if(n==17){Check(ui.focus==26&&ui.padHints,TEXT("Collection gamepad next card"));Shot(TEXT("pad-chronicles"));Key(EKeys::Gamepad_RightShoulder);}
        if(n==18){
            Check(ui.lookupRune!=0,TEXT("Collection definition on gamepad"));
            ui.mouse=TourPoint(1466,151);Key(EKeys::LeftMouseButton);
        }
        if(n==19){
            Check(ui.guideHero==1&&!ui.lookupRune,TEXT("Collection mouse next hero"));
            ui.mouse=TourPoint(1290,572);Key(EKeys::LeftMouseButton);
        }
        if(n==20){
            Check(ui.guideRank==2,TEXT("Collection mouse rank"));
            ui.mouse=TourPoint(50,800);Key(EKeys::E);
        }
        if(n==21){
            Check(ui.guideHero==2&&ui.pilot==0&&r.pilot==4,TEXT("Collection wrap and return"));
            d.Profile.found&=~(uint64(1)<<26);
        }
        if(n==22)Shot(TEXT("record-hidden"));
        if(n==23){
            d.Profile.found|=uint64(1)<<26;
            ui.measuredRecords.Reset();
        }
        return true;
    }
    constexpr int catalogue=flight::NPilots*flight::MaxRank*flight::NPerks;
    constexpr int held=flight::NPilots*flight::CardCount;
    if(n<31){ChronicleGearTrial(n-24);return true;}
    const int sweep=n-31,index=sweep%(catalogue+held);
    ui.access.text=sweep<catalogue+held?0:2;
    if(sweep<2*(catalogue+held)){
        ui.measureRecords=true;
        const bool bag=index>=catalogue;
        const int hero=bag?(index-catalogue)/flight::CardCount:index/(flight::MaxRank*flight::NPerks);
        const int card=bag?(index-catalogue)%flight::CardCount:index%flight::NPerks;
        if(!index){
            flight::start(r,{},19727,4);r.perks[5]=r.perks[45]=r.perks[50]=r.perks[51]=3;
            ui.page=ui.last=Page::Log;ui.section=3;ui.pilot=0;
        }
        if(bag&&!card){
            flight::start(r,{},19727,hero);flight::beginAct(r);
            for(int j=0;j<flight::NPerks;++j)r.perks[j]=3;
            for(int j=0;j<flight::ClassCards;++j)r.artRank(j)=3;
            r.rules.reserved[1]|=3;r.pending=hero+1;
            ui.page=ui.last=Page::Inventory;ui.pilot=hero;
        }
        ui.focus=card;ui.guideHero=hero;
        ui.guideRank=1+index/flight::NPerks%flight::MaxRank;
        if(ui.access.text==2&&((bag&&card==flight::NPerks+hero)||(!bag&&card==25&&ui.guideRank==3))){
            const auto* bank=Stage.castRig.Get();
            Check(bank&&bank->pose.model==&bank->models[hero]&&ui.menuPilot()==hero,
                TEXT("Chronicles or inventory shows the inspected body"));
            Shot(*FString::Printf(TEXT("%s-%d"),bag?TEXT("inventory"):TEXT("collection"),hero));
        }
        return true;
    }
    ui.measureRecords=false;
    const FString file=Book.Folder/TEXT("Records.tsv");
    const bool saved=FFileHelper::SaveStringArrayToFile(
        ui.measuredRecords,*file,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    Check(saved&&ui.measuredRecords.Num()==2*(catalogue+held),
        TEXT("All discovery and inventory descriptions at two sizes"));
    ui.measuredRecords.Reset();
    d.Profile.found=previousDiscoveries;
    return false;
}

// A local render fixture after the real solo victory. Rotate every class
// through every seat, then leave holes in the roster. No transport or grant.
bool VictoryTrial(int n){
    constexpr int parties=flight::NPilots+2;
    const int group=n/4,phase=n%4;
    if(!n){
        Check(!Net.wire&&!InFlight,TEXT("Isolated final lineup"));
        flight::start(Net.view,{},52914,0);flight::beginAct(Net.view);
        auto& act=Net.view.act;
        act.done|=16;act.cache[4]=flight::land(act).sites[4].p;
        ui.lobby=sail::Cabin{};ui.lobby.local=ui.lobby.playing=true;
        ui.page=Page::Results;ui.access={};ui.pickOpen=false;
    }
    if(group>=parties){
        if(!phase){ui.lobby=sail::Cabin{};ui.page=Page::Home;ui.victoryAt=-10;return true;}
        Check(Stage.tableauNear<0,TEXT("Ordinary view restored after lineup"));
        return false;
    }
    ui.victoryAt=ui.time-1.8f;
    const int occupied=group<flight::NPilots?15:group==flight::NPilots?9:13;
    ui.lobby.mask=occupied;
    for(int seat=0;seat<4;++seat){
        auto& member=ui.lobby.party[seat];
        member.pilot=member.pose.pilot=(group+seat*2)%flight::NPilots;
        if(phase==3){
            const bool on=(occupied&(1<<seat))!=0;
            const auto& bank=*Stage.castRig;
            const auto* actor=bank.tracks.Find(sillage::probe::Hero(seat));
            Check(on?(HeroModelDrawn(seat,member.pilot)&&actor&&FMath::IsNearlyEqual(actor->scale,1.27f,.001f)):
                (!actor||actor->tick!=bank.frame),TEXT("Final seat drawn only for its owner"));
        }
    }
    if(phase==3){
        Check(ui.finale()&&Stage.tableauNear>0,TEXT("Final party camera cut"));
        Shot(*FString::Printf(TEXT("victory-party-%02d"),group));
    }
    return true;
}

// Inspect one real drop through each control scheme. Then measure all
// rules, including combinations which cannot occur on this particular item.
int trialTrait=-1;
bool TraitTrial(int at){
    auto& rack=ui.collection.rack;
    if(!at){
        InFlight=false;ui.access={};ui.access.reducedMotion=true;
        ui.page=Page::Armory;ui.pilot=0;ui.atelierEntry=0;ui.mouse=TourPoint(50,800);
        priorChronicleRack=rack;rack={};rack.pages=2;rack.prepare();
        rack.deposit(2,uint16(flight::gearHouseOf(2)|(3<<4)|(17<<6)),108);
        const auto& trait=rack.wardrobe.items[0].traits;
        Check(rack.consistent()&&trait.lines[0]==12*256+16&&trait.lines[3]==78*256+11&&
            trait.lines[5]==30*256+19,TEXT("Three known traits on a rolled weapon"));
        ui.measuredTraits.Reset();
    }
    if(at==3)Shot(TEXT("trait-basic"));
    // QA resets the pointer between ticks. Hold it until the capture.
    if(at==4||at==5)ui.mouse=TourPoint(610,457);
    if(at==5){
        Check(ui.visibleTrait==11&&ui.inspectLine<0&&!ui.gearDetails,
            TEXT("Pointer alone inspects the Chill prefix"));
        Shot(TEXT("trait-hover"));
    }
    if(at==6){ui.mouse=TourPoint(50,800);Key(EKeys::D);}
    if(at==7)Key(EKeys::T);
    if(at==8){
        Check(ui.gearDetails&&ui.inspectLine==0&&ui.visibleTrait==11,TEXT("Keyboard inspects the Chill condition"));
        Shot(TEXT("trait-source"));
    }
    if(at==9){ui.access.text=2;Key(EKeys::Gamepad_FaceButton_Left);}
    if(at==10){
        Check(ui.inspectLine==3&&ui.visibleTrait==77,TEXT("Controller skips empty prefixes to Dodge"));
        Shot(TEXT("trait-dodge"));
    }
    if(at==11)Key(EKeys::T);
    if(at==12){
        Check(ui.inspectLine==5&&ui.visibleTrait==29,TEXT("Keyboard inspects remaining Power Cooldown"));
        Shot(TEXT("trait-power"));
    }
    if(at==13)Key(EKeys::Gamepad_FaceButton_Left);
    if(at==14){
        Check(ui.inspectLine==-1,TEXT("Leaving inspected traits restores item rule"));
        Key(EKeys::Gamepad_FaceButton_Top);
    }
    if(at==15){
        Check(!ui.gearDetails,TEXT("Controller closes the inspection"));
        Key(EKeys::Gamepad_FaceButton_Top);
    }
    if(at==16)Key(EKeys::Gamepad_FaceButton_Left);
    if(at<17)return true;
    constexpr int samples=2*flight::NPilots;
    const int n=at-17;
    if(n==samples){
        ui.measureTraits=false;Key(EKeys::U);return true;
    }
    if(n==samples+1){
        ui.smithOp=5;ui.smithChoice=0;ui.smithLine=ui.inspectLine=-1;
        Key(EKeys::T);return true;
    }
    if(n==samples+2){
        Check(ui.vaultTab==1&&ui.smithLine==0&&ui.inspectLine==0&&rack.canInscribe(0,0),
            TEXT("Inspecting the first T2 proposal without crafting"));
        Shot(TEXT("trait-forge"));return true;
    }
    if(n<2*samples+3){
        const int sample=n<samples?n:n-samples-3;
        ui.measureTraits=true;ui.outfitHero=sample%flight::NPilots;
        ui.access.text=sample<flight::NPilots?0:2;
        return true;
    }
    const int end=n-2*samples-3;
    if(end>6)return VictoryTrial(end-7);
    if(end==1){
        Check(ui.smithLine==94&&ui.visibleTrait==94&&ui.inspectLine==1,
            TEXT("Long affix with the selected technique"));
        Shot(TEXT("trait-long"));return true;
    }
    if(end==2){ui.mouse=TourPoint(155,531);return true;}
    if(end==3){
        Check(ui.visibleTrait==96&&ui.smithLine==94,TEXT("Pointer inspects without replacing the imprint"));
        ui.mouse=TourPoint(155,531);Key(EKeys::Gamepad_FaceButton_Left);return true;
    }
    if(end==4){
        Check(ui.visibleTrait==95&&ui.smithLine==95,TEXT("Controller takes over from a resting pointer"));
        ui.mouse=TourPoint(155,531);Key(EKeys::Gamepad_RightThumbstick);return true;
    }
    if(end==5){
        Check(ui.smithChoice==16&&ui.smithLine<0&&ui.inspectLine<0,TEXT("Next imprint page clears the old row"));
        ui.mouse=TourPoint(155,531);return true;
    }
    if(end==6){
        Check(ui.visibleTrait<0&&rack.canInscribe(0,94),TEXT("No stale proposal or accidental purchase"));
        rack=priorChronicleRack;return true;
    }
    ui.measureTraits=false;
    const FString file=Book.Folder/TEXT("Traits.tsv");
    const bool saved=FFileHelper::SaveStringArrayToFile(
        ui.measuredTraits,*file,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    Check(saved&&ui.measuredTraits.Num()==samples*120*6,
        TEXT("All inspected traits and all proposed imprints at two sizes"));
    ui.measuredTraits.Reset();
    // A long two-line proposal with the actual technique of the Ranger.
    // Three existing traits remove three rows before code 94.
    ui.outfitHero=2;ui.access.text=2;
    ui.smithChoice=15;ui.inspectLine=0;ui.smithLine=-1;
    Key(EKeys::T);
    return true;
}

// Exercise real Key -> HUD -> command handling. No real controller or
// physical timing can be inferred from these injected button presses.
int pinnedCard=-1,trialTreeMask=0,trialTreeTerm=0;
double originalDeadline=0;
void ChoiceInputTrial(int at){
    if(at==0){
        flight::start(r,{},23279,2);flight::beginAct(r);r.xp=r.need;flight::step(r,{});
        InFlight=true;ui.access={};ui.access.reducedMotion=true;ui.page=Page::Play;
        ui.pickOpen=true;ui.focus=0;ui.offerAt=ui.time-1;ui.previewCard=-1;ui.soloDeadline=0;
        ui.announcedOffer=flight::handNumber(r.act);ui.mouse=TourPoint(38,826);
        Check(flight::timedHand(r)&&flight::canRedraw(r),TEXT("Controller hand from level two"));
    }
    if(at==2){
        originalDeadline=ui.soloDeadline;pinnedCard=r.choice[1];
        Key(EKeys::Gamepad_DPad_Right);
    }
    if(at==3){
        Check(ui.focus==1&&ui.padHints&&ui.previewCard==-1,TEXT("Controller focus without selection"));
        Key(EKeys::Gamepad_FaceButton_Bottom);
    }
    if(at==5){
        Check(ui.previewCard==1&&r.reward&&!r.stack(pinnedCard),TEXT("Controller selects before confirming"));
        Shot(TEXT("pad-pin"));Key(EKeys::Gamepad_FaceButton_Right);
    }
    if(at==7){
        Check(ui.previewCard==-1&&ui.pickOpen&&r.reward,TEXT("Controller clears without hiding"));
        Key(EKeys::Gamepad_FaceButton_Bottom);
    }
    if(at==9)Key(EKeys::Gamepad_FaceButton_Top);
    if(at==10){
        Check(!ui.pickOpen&&ui.previewCard==1&&r.reward,TEXT("Controller folds and keeps selection"));
        Shot(TEXT("pad-folded"));
    }
    if(at==11)Key(EKeys::Gamepad_FaceButton_Top);
    if(at==13){
        Check(ui.pickOpen&&ui.previewCard==1&&r.reward&&ui.soloDeadline==originalDeadline,
            TEXT("Controller restores the hand without resetting the clock"));
        Key(EKeys::Gamepad_FaceButton_Left);
    }
    if(at==16){
        Check(flight::redrawn(r.act)&&ui.pickOpen&&ui.previewCard==-1&&r.choice[1]==pinnedCard&&
            ui.soloDeadline==originalDeadline&&r.reward,TEXT("Controller pins one card and redraws two"));
        ui.offerAt=ui.time-.5f;
        Key(EKeys::Gamepad_DPad_Right);
    }
    if(at==17){
        Check(ui.focus==1,TEXT("Controller focuses retained slot"));
        Key(EKeys::Gamepad_FaceButton_Bottom);
    }
    if(at==19){
        Check(ui.previewCard==1&&r.reward,TEXT("Controller retains new preview"));
        Key(EKeys::Gamepad_FaceButton_Bottom);
    }
    if(at==21){
        Check(!r.reward&&r.stack(pinnedCard)==1&&!ui.pickOpen&&!ui.soloDeadline,
            TEXT("Controller confirms exactly one rank"));
        Key(EKeys::Gamepad_Special_Right);
    }
    if(at==23){
        Check(ui.page==Page::Sheet,TEXT("Controller opens sheet after taking a card"));
        Key(EKeys::Gamepad_RightTrigger);
    }
    if(at==25){
        Check(ui.page==Page::Inventory&&ui.back==Page::Sheet&&ui.padHints,
            TEXT("Controller inspects the acquired rank"));
        Shot(TEXT("pad-held"));
    }
    if(at==26)Key(EKeys::Gamepad_FaceButton_Right);
    if(at==28){
        Check(ui.page==Page::Sheet&&ui.back==Page::Play,TEXT("Controller returns to the same sheet"));
        InFlight=false;ui.page=Page::Tree;ui.treeHero=0;ui.pilot=2;ui.back=Page::Home;
        ui.comparing=-1;ui.studying=false;ui.mouse=TourPoint(45,823);
    }
    if(at==30)Key(EKeys::Gamepad_RightShoulder);
    if(at==31)Key(EKeys::Gamepad_DPad_Down);
    if(at==32){
        Check(ui.studyBook==1&&ui.focus==3,TEXT("Controller selects the Dawn branch"));
        Shot(TEXT("pad-tree"));Key(EKeys::Gamepad_FaceButton_Top);
    }
    if(at==33){
        Check(ui.comparing==0&&ui.samples[0]!=ui.samples[1],TEXT("Controller compares both endings"));
        Shot(TEXT("pad-compare"));
    }
    if(at==34)Key(EKeys::Gamepad_FaceButton_Left);
    if(at==35){
        Check(ui.comparing==-1&&ui.treeHero==1&&ui.studyLane==0&&ui.pilot==2,
            TEXT("Controller leaves comparison on hero change"));
        ui.page=Page::Pilots;ui.back=Page::Home;ui.pilot=0;
        ui.inspectPowers=true;ui.showArts=true;ui.guideRank=0;ui.artPage=0;
    }
    if(at==36){
        ui.inspectPowers=true;ui.showArts=true;ui.guideRank=0;ui.artPage=0;
        Key(EKeys::Gamepad_DPad_Right);
    }
    if(at==37){
        Check(ui.guideRank==1&&ui.padHints,TEXT("Controller advances one rank from pilot inspection"));
        Key(EKeys::Gamepad_DPad_Left);
    }
    if(at==38){
        Check(ui.guideRank==0,TEXT("Controller returns to owned rank"));
        ui.inspectPowers=false;ui.showArts=false;ui.page=Page::Play;InFlight=true;Key(EKeys::One);
    }
    if(at==39)Check(!ui.padHints,TEXT("Keyboard restores shortcuts after controller input"));
    if(at==40){
        InFlight=false;ui.page=Page::Pilots;ui.pilot=0;ui.focus=0;
        ui.mouse=TourPoint(29,799);ui.inspectPowers=false;ui.access.text=2;
        trialTreeMask=d.Profile.talents[0];
    }
    if(at==41)Key(EKeys::Gamepad_FaceButton_Top);
    if(at==43){
        Check(ui.page==Page::Sheet&&ui.back==Page::Pilots&&ui.preview&&ui.preview->pilot==0&&r.pilot==2,
              TEXT("Controller opens the selected Knight instead of the previous Ranger"));
        Key(EKeys::Gamepad_FaceButton_Right);
    }
    if(at==45)Key(EKeys::Gamepad_RightTrigger);
    if(at==47){
        Check(ui.page==Page::Tree&&ui.treeHero==0,TEXT("Controller reaches the selected tree"));
        Key(EKeys::Gamepad_RightShoulder);
    }
    if(at==48)Key(EKeys::Gamepad_DPad_Down);
    if(at==49)Key(EKeys::Gamepad_RightTrigger);
    if(at==51){
        trialTreeTerm=ui.lookupRune;
        Check(ui.lookupRune&&ui.studyBook==1&&ui.focus==3&&ui.preview&&ui.preview->pilot==0,
            TEXT("Read one term on the correct hero without switching schools"));
        Shot(TEXT("pad-tree-term"));
    }
    if(at==52)Key(EKeys::L);
    if(at==53){
        Check(ui.lookupRune&&ui.lookupRune!=trialTreeTerm&&!ui.padHints,TEXT("Keyboard cycles the same definitions"));
        Shot(TEXT("key-tree-term"));
    }
    if(at==54)Key(EKeys::Gamepad_FaceButton_Top);
    if(at==55){Check(ui.comparing==0,TEXT("Comparison opened from active term"));Shot(TEXT("compare-clean"));}
    if(at==56){
        Check(ui.comparing==0&&!ui.lookupRune,TEXT("Comparison has an independent list of terms"));
        ui.mouse=TourPoint(615,68);Key(EKeys::LeftMouseButton);
    }
    // SkyTest has no hardware cursor. Keep the pointer in place through
    // button release, then move it away to verify dismissal.
    if(at==57||at==58)ui.mouse=TourPoint(615,68);
    if(at==57)Check(ui.lookupRune&&ui.comparing==0,TEXT("Comparison accepted the click"));
    if(at==58){
        Check(ui.lookupRune&&ui.comparing==0,TEXT("Mouse opens a term without canceling the comparison"));
        Shot(TEXT("compare-term"));
    }
    if(at==59)ui.mouse=TourPoint(45,823);
    if(at==60){
        Check(!ui.lookupRune&&ui.comparing==0,TEXT("Moving the cursor dismisses the term only"));
        Key(EKeys::Gamepad_FaceButton_Top);
    }
    if(at==61){
        Check(ui.comparing<0&&!ui.lookupRune&&ui.studyBook==1&&ui.focus==3&&
            d.Profile.talents[0]==trialTreeMask&&ui.pilot==0&&r.pilot==2,TEXT("Same lane and points after reading terms"));
        Check(QA&&Book.Folder.EndsWith(TEXT("ActTour"))&&trialTreeMask,TEXT("Isolated talent preset study"));
        ui.builds.mask[0][0]=Book.Builds.mask[0][0]=0;
        Key(EKeys::Gamepad_LeftThumbstick);
    }
    if(at==62)Key(EKeys::Gamepad_DPad_Right);
    if(at==63){
        Check(ui.buildKey==1&&ui.focus==3&&ui.studyBook==1,TEXT("Preset navigation keeps the focused talent"));
        Shot(TEXT("pad-save"));
    }
    if(at==64)Key(EKeys::Gamepad_FaceButton_Bottom);
    if(at==66){
        Check(ui.builds.mask[0][0]==trialTreeMask&&d.Profile.talents[0]==trialTreeMask,
            TEXT("Controller saves the inspected Knight without training"));
        Key(EKeys::Gamepad_DPad_Left);
    }
    if(at==67)Key(EKeys::Gamepad_DPad_Left);
    if(at==68){Check(ui.buildKey==6,TEXT("Controller reaches free reset"));Shot(TEXT("pad-reset"));}
    if(at==69)Key(EKeys::Gamepad_FaceButton_Bottom);
    if(at==71){
        Check(ui.buildKey<0&&!d.Profile.talents[0]&&ui.builds.mask[0][0]==trialTreeMask,
            TEXT("Controller reset retains saved talents"));
        Key(EKeys::V);
    }
    if(at==72){Check(ui.buildKey==0&&!ui.padHints,TEXT("Keyboard opens the same slots"));Shot(TEXT("key-apply"));}
    if(at==73)Key(EKeys::Enter);
    if(at==75){
        Check(d.Profile.talents[0]==trialTreeMask&&ui.buildKey==0,TEXT("Keyboard reapplies saved talents"));
        Key(EKeys::Escape);
    }
    if(at==76){
        Check(ui.page==Page::Tree&&ui.buildKey<0&&ui.focus==3,TEXT("Leaving presets keeps the branch"));
        Key(EKeys::One);
    }
    if(at==77)Key(EKeys::Gamepad_FaceButton_Bottom);
    if(at==79){
        Check(d.Profile.talents[0]!=trialTreeMask,TEXT("Learn another talent before replacing"));
        Key(EKeys::Gamepad_LeftThumbstick);
    }
    if(at==80)Key(EKeys::Gamepad_DPad_Right);
    if(at==81)Key(EKeys::Gamepad_FaceButton_Bottom);
    if(at==82){
        Check(ui.overwriteBuild==0&&ui.builds.mask[0][0]==trialTreeMask,
            TEXT("No silent overwrite of an occupied slot"));
        Shot(TEXT("pad-replace"));
    }
    if(at==83)Key(EKeys::Gamepad_DPad_Left);
    if(at==84){
        Check(ui.overwriteBuild<0&&ui.buildKey==0,TEXT("Leaving a slot cancels replacement"));
        Key(EKeys::Gamepad_FaceButton_Bottom);
    }
    if(at==86){
        Check(d.Profile.talents[0]==trialTreeMask&&r.pilot==2&&!r.talents&&ui.treeHero==0,
            TEXT("Controller restores original Knight without changing suspended Ranger"));
        Key(EKeys::Gamepad_FaceButton_Right);
    }
    if(at==87){
        Check(ui.page==Page::Tree&&ui.buildKey<0,TEXT("First Back leaves presets"));
        Key(EKeys::Gamepad_FaceButton_Right);
    }
    if(at==89){
        Check(ui.page==Page::Pilots&&ui.pilot==0,TEXT("Controller closes tree on original hero"));
        InFlight=true;ui.page=Page::Play;ui.access.text=0;Key(EKeys::One);
    }
}

// Isolated rendering fixtures. These deliberately group consecutive IDs
// (including impossible hands) so a rare or gated combination cannot hide
// a missing word. The actual draw and its weights are checked separately.
void OfferTrial(int step){
    constexpr int schoolFrames=2*flight::NPilots*3*33;
    if(step<schoolFrames){SchoolTrial(step);return;}
    step-=schoolFrames;
    constexpr int sets=73,measureFrames=2*flight::NPilots*sets;
    if(step==0){
        ui.measureSchools=false;ui.comparing=-1;
        const FString schoolPath=Book.Folder/TEXT("SchoolText.tsv");
        Check(ui.measuredSchools.Num()==2*flight::NPilots*(3*21+3*12+2*12)&&
              FFileHelper::SaveStringArrayToFile(ui.measuredSchools,*schoolPath,
                  FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),
              TEXT("All talent descriptions, paired choices and advanced trigger outcomes"));
        ui.measuredSchools.Reset();
        inspectOffers=true;
        ui.lobby={};ui.access={};ui.access.reducedMotion=true;ui.noticeUntil=0;
        ui.measuredOffers.Reset();ui.measuredTerms.Reset();ui.measuredLines.Reset();ui.measureOffers=true;
        ui.page=Page::Play;InFlight=true;ui.quality=2;
        ui.mouse=TourPoint(50,800);
    }
    if(step<measureFrames){
        const int hand=step%sets,hero=step/sets%flight::NPilots;
        flight::start(r,{},51691,hero);flight::beginAct(r);
        r.level=r.act.offered=4;r.reward=true;
        ui.pickOpen=true;ui.previewCard=-1;ui.soloDeadline=0;
        ui.offerAt=ui.time-1;ui.announcedOffer=flight::handNumber(r.act);
        ui.access.text=step<measureFrames/2?0:2;
        ui.focus=hand==72&&hero%2==0?0:1;
        if(hand==72){r.shield=60;r.power.cooldown=2.5f;}
        for(int j=0;j<3;++j){
            const int index=hand*3+j;
            const int id=index<216?index%72:index==218?60:index-144;
            const int rank=index<216?index/72:0;
            r.choice[j]=id;
            if(id<flight::NPerks)r.perks[id]=uint8(rank);
            else if(id<flight::ArtEnd)r.artRank(id-flight::NPerks)=uint8(rank);
        }
        if(hand==72&&ui.access.text==2)Shot(*FString::Printf(TEXT("reserve-%d"),hero));
        if(hand==20)Shot(*FString::Printf(TEXT("rules-%d-%d"),hero,int(ui.access.text)));
        if(!ui.access.text){
            if(!hero&&hand<20)Shot(*FString::Printf(TEXT("common-%02d"),hand));
            if(hand>=21&&hand<=23)Shot(*FString::Printf(TEXT("offer-art-%d-%d"),hero,hand-20));
        }
        return;
    }
    if(step==measureFrames){
        ui.measureOffers=false;
        const FString path=Book.Folder/TEXT("CardText.tsv");
        Check(ui.measuredOffers.Num()==3*measureFrames&&FFileHelper::SaveStringArrayToFile(
            ui.measuredOffers,*path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("All ranks inspected in both text sizes"));
        const FString linesPath=Book.Folder/TEXT("CardLines.tsv");
        Check(ui.measuredLines.Num()&&FFileHelper::SaveStringArrayToFile(ui.measuredLines,*linesPath,
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("Recorded word wrapping in drafts and the class guide"));
        const FString termsPath=Book.Folder/TEXT("CardTerms.tsv");
        Check(ui.measuredTerms.Num()&&FFileHelper::SaveStringArrayToFile(ui.measuredTerms,*termsPath,
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("Recorded live glossary and projected definitions"));
        ui.measuredOffers.Reset();ui.measuredTerms.Reset();ui.measuredLines.Reset();
    }
    // Start each inspection on a fresh field. Exercise the real bindings
    // for sheet, details, native abilities, class arts and keyword cycling.
    constexpr int framesEach=24;
    const int hero=(step-measureFrames)/framesEach,at=(step-measureFrames)%framesEach;
    if(hero==8&&at==22){
        ui.page=Page::Play;ui.mouse=TourPoint(45,780);
        r.path=1;r.artRank(8)=3;r.artRank(1)=1;
        r.power.cooldown=0;ui.boneUses=0;ui.boneTime=0;
        flight::Input legionCast{};legionCast.cast=true;
        flight::step(r,legionCast);
    }
    if(hero==flight::NPilots&&at<21){
        if(at==1||at==6){
            const auto army=flight::legionStatus(r);
            const int elapsed=r.seconds*60+r.tick;
            if(at==1){
                Check(army.active==3&&!r.skill.uses&&flight::powerStats(r).ticks==1080&&
                      FMath::Abs(army.expires-(1080-elapsed)/60.f)<.001f,TEXT("Extended Skeletons have the announced lifetime"));
                Shot(TEXT("legion-long"));
            }else{
                Check(army.active==4&&!r.skill.uses&&
                      FMath::Abs(army.expires-(90+reserveTick-elapsed)/60.f)<.001f,TEXT("Extra Skeleton determines next expiry"));
                Shot(TEXT("legion-short"));
            }
        }
        if(at==3){
            // Mix a short auxiliary summon with the live main formation.
            reserveTick=r.seconds*60+r.tick;
            r.skill.minions[3]={flight::V{r.p.x+.5f,r.p.y-1.f},r.dir,1.5f,0};
        }
        if(at==8){
            ui.access.hud=2;ui.access.text=2;
            r.resonance.passives[0]=flight::Tempo;
            r.resonance.passives[1]=flight::IronHide;
        }
        if(at==10)Shot(TEXT("legion-large"));
        if(at==12){
            r.artRank(0)=1;r.shield=0;
            ui.access.hud=0;ui.access.text=0;
        }
        if(at==14)Shot(TEXT("legion-pickup"));
        if(at==16){
            ui.access.hud=1;
            r.pending=9;r.skill.cooldown=3.f;
        }
        if(at==19)Shot(TEXT("legion-wait"));
        return;
    }
    if(hero==flight::NPilots)return;
    if(hero==flight::NPilots+1&&at<17){
        if(at==0||at==10){
            flight::start(r,{},47881,3);flight::beginAct(r);
            ui.page=Page::Play;ui.access={};ui.access.reducedMotion=true;
            ui.resetFigures();r.fire=10;ui.noticeUntil=0;
            flight::Fx other(flight::Impact,r.p,{1,33},{1,0},25);
            other.owner=1;other.attack=flight::OrbPairContact;
            ui.contact(other);
            Check(ui.orbPairAt<0,TEXT("Another seat cannot complete the local pair"));
        }
        if(at==2||at==5||at==12){
            // Use the actual projectile step. Test separate impacts and
            // a complete pair arriving before a single HUD frame.
            r.nEnemies=1;r.nShots=at==12?2:1;
            auto& foe=r.enemies[0];
            if(at!=5){
                foe={};foe.uid=++r.serial;foe.p={r.p.x+2,r.p.y};foe.hp=foe.maxHp=5000;foe.age=10;foe.clock=20;
            }
            for(int j=0;j<r.nShots;++j){
                auto& orb=r.shots[j];
                orb={};orb.p=foe.p;orb.vel={1,0};orb.source=-1;orb.dmg=20;orb.r=.33f;orb.life=1;orb.style=flight::CoreShot;
            }
            flight::step(r,{});
            int paired=0;
            for(int i=0;i<r.nFx;++i){
                const auto& effect=r.fx[i];
                if(!flight::impactNumber(effect))continue;
                ui.contact(effect);
                paired+=effect.attack==flight::OrbPairContact;
            }
            Check(paired==(at==2?0:1)&&(r.line.guard>0)==(at==2)&&
                  (ui.orbPairAt==ui.time)==(at!=2),TEXT("One feedback event per completed orb pair"));
            if(at==12){ui.access.hud=2;r.artRank(2)=1;r.line.ember=3;r.signature.lock=0;}
            Shot(at==2?TEXT("orb-open"):at==5?TEXT("orb-pair"):TEXT("orb-together"));
        }
        if(at==8){
            ui.orbPairAt=ui.time-.25f;
            Shot(TEXT("orb-fade"));
        }
        return;
    }
    if(hero>=flight::NPilots){
        // Two overlapping hands per specialization and evolution, then all
        // passives. This is a layout sweep, independent of drop eligibility.
        const int n=step-measureFrames-framesEach*(flight::NPilots+1)-17;
        if(n>=0&&n<4*flight::NPilots+4){
            const int who=FMath::Min(n/4,flight::NPilots-1),hand=n-4*who;
            flight::start(r,{},51691,who);flight::beginAct(r);
            ui.access={};ui.access.reducedMotion=true;
            ui.page=Page::Play;ui.pickOpen=true;ui.previewCard=-1;ui.soloDeadline=0;
            ui.focus=1;ui.mouse=TourPoint(50,800);
            r.level=r.act.offered=4;r.reward=true;
            r.gift=hand<2?flight::Calling:hand<4?flight::Evolution:flight::Attunement;
            ui.offerAt=ui.time-1;ui.announcedOffer=flight::handNumber(r.act);
            for(int j=0;j<3;++j)r.choice[j]=j+(hand>=4?1+3*(hand-4):hand%2);
            Shot(*FString::Printf(TEXT("variant-%d-%d"),who,hand));
            return;
        }
        const int input=n-4*flight::NPilots-4;
        constexpr int inputFrames=90;
        if(input>=0&&input<inputFrames){ChoiceInputTrial(input);return;}
        if(trialTrait<0&&CollectionTrial(input-inputFrames))return;
        if(TraitTrial(++trialTrait))return;
        ui.page=Page::Home;InFlight=false;ui.access={};StopQA();return;
    }
    const bool pad=hero%2==1;
    if(at==0){
        flight::start(r,{},39781,hero);flight::beginAct(r);
        ui.page=Page::Play;ui.pickOpen=false;ui.previewCard=-1;ui.soloDeadline=0;
        r.perks[8]=2;r.perks[20]=1;r.perks[22]=2;r.perks[46]=1;
        r.shield=12;r.hp-=15;r.frenzy=1;r.dashCD=.6f;
        if(hero==0||hero==1||hero==5)r.signature.strikes=hero==0?2:1;
        if(hero==1){r.artRank(1)=1;r.talents|=1<<11;}
        if(hero==8){r.line.ember=1.2f;r.power.cooldown=4;r.blessed=7;}
        Key(pad?EKeys::Gamepad_Special_Right:EKeys::Tab);
    }
    if(at==3){
        Check(ui.page==Page::Sheet&&!ui.panel&&!ui.statDetails,TEXT("Current hero statistics with keyboard or pad"));
        Shot(*FString::Printf(TEXT("stats-%d"),hero));
    }
    if(at==4)Key(pad?EKeys::Gamepad_FaceButton_Top:EKeys::D);
    if(at==6){
        Check(ui.statDetails,TEXT("Expanded conditional modifiers"));
        Shot(*FString::Printf(TEXT("benefits-%d"),hero));
    }
    if(at==7)Key(pad?EKeys::Gamepad_LeftShoulder:EKeys::P);
    if(at==9){
        Check(ui.panel&&!ui.statDetails&&!ui.showArts,TEXT("Powers after inspecting conditions"));
        Shot(*FString::Printf(TEXT("native-%d"),hero));
    }
    if(at==10)Key(pad?EKeys::Gamepad_FaceButton_Left:EKeys::C);
    if(at==12){
        Check(ui.showArts,TEXT("Class arts from the current fighter"));
        Shot(*FString::Printf(TEXT("arts-%d"),hero));
    }
    if(at==13)Key(pad?EKeys::Gamepad_RightShoulder:EKeys::F);
    if(at==16){
        Check(ui.lookupRune&&ui.showArts,TEXT("Accessible term in the class guide"));
        Shot(*FString::Printf(TEXT("term-%d"),hero));
    }
    if(at==18)Key(pad?EKeys::Gamepad_LeftShoulder:EKeys::P);
    if(at==21)Check(!ui.panel&&!ui.statDetails&&!ui.showArts,TEXT("Back to first view"));
}
