// Included by FSky. -SkyTest -InputProof replays decisions through the normal
// solo loop at one time step per frame. No serialized Run or grant commands.
// Input.tsv lives in a fresh, isolated QA directory. No plans in this module.
struct FInputProof
{
    struct FPick {int when,first[3],keep,finalIds[3],slot;};
    TArray<flight::V> moves;
    TArray<FPick> picks;
    bool active=false,automatic=false;
    int hero=0,step=0,pick=0,pause=0,finished=0,swings=0,dodging=0,drawn=0,missing=0;
    // Review the inputs consumed by the previous draw exactly once, even
    // when time is stopped on a choice, a hit or a power. A final blow can
    // go straight to the victory tableau, which has no weapon layer.
    int expectedBeat=-1,lastCasts=0,attacks=0,casts=0,skills=0,dashes=0;
    int lastDashes=0,simultaneous=0,atVictory=0,offCamera=0;
    int covered[4]{};
    int contribution[4][5]{};
    struct FOverlap {
        int start=0,slot=0,lead=0,first=-1;
        float peak=0;
        bool hidden=false;
    } window[4];
    uint32 lastUses=0;
    bool verifyPose=false,evading=false,triggerDash=false;
    // Optional local QA capture. Consume the last submitted frame once,
    // even when the UI holds the same simulation step for several draws.
    bool traceSkin=false;
    int recorded=0,unseen=0,ending=0,repeated=0,offStage=0;
    TArray<uint8> skin;
    bool Capture(const FMovingCast& bank,int draw,bool extra){
        const auto& last=bank.submitted;
        const int count=bank.models[hero].count;
        if(last.tick!=bank.frame||count<=0||count>FMovingCast::Bones||
           last.offset<0||last.offset+3*count>bank.rows.Num())return false;
        static_assert(sizeof(FVector4f)==16&&FMovingCast::Clips==12);
        const FVector4f header(2104.f,float(step),float(hero),float(count));
        // One draw may occur without a simulation step during a power
        // or a choice. A foot can lift AND land within that interval.
        const FVector4f display(float(draw),float(bank.frame),float(extra),last.approach);
        auto append=[&](const void* ptr,int size){skin.Append(static_cast<const uint8*>(ptr),size);};
        append(&header,sizeof(header));
        append(last.axes,sizeof(last.axes));
        append(&last.poseInfo,sizeof(last.poseInfo));
        append(last.key,sizeof(last.key));
        append(last.upper,sizeof(last.upper));
        append(&last.origin,sizeof(last.origin));
        append(&display,sizeof(display));
        append(bank.rows.GetData()+last.offset,3*count*16);
        if(extra)++repeated;else ++recorded;
        return true;
    }
    // Optional one-second runs from the game camera. Indices are
    // simulation steps, independent of time spent on a reward screen.
    // The first weapon event depends on the seed, class and target.
    // Use that event as the origin, even if it occurs earlier or later.
    int opening=-1;
    TArray<int> windows;
    bool InWindow() const{
        if(opening>0&&step>opening&&step<opening+180)return true;
        for(int focus:windows)if(step>=focus-36&&step<focus+24)return true;
        return false;
    }
    int at[2]{};
    uint32 seed=0;

    bool Read(const FString& file)
    {
        const auto size=IFileManager::Get().FileSize(*file);
        TArray<FString> lines;
        if(size<20||size>200000||!FFileHelper::LoadFileToStringArray(lines,*file)||lines.Num()>3100)return false;
        for(const FString& line:lines){
            TArray<FString> tokens;
            if(line.Len()>128||line.ParseIntoArrayWS(tokens)<2)return false;
            if(tokens[0]==TEXT("M")){
                if(tokens.Num()!=4||FCString::Atoi(*tokens[1])!=moves.Num()*21)return false;
                // Nine significant decimal digits, read through double so
                // the original 32-bit direction is reproduced exactly.
                const float x=float(FCString::Atod(*tokens[2])),y=float(FCString::Atod(*tokens[3]));
                if(!FMath::IsFinite(x)||!FMath::IsFinite(y)||x*x+y*y>1.001f)return false;
                moves.Add(flight::V{x,y});
            }else if(tokens[0]==TEXT("H")){
                if(tokens.Num()!=10||picks.Num()>=32)return false;
                FPick hand{};
                hand.when=FCString::Atoi(*tokens[1]);hand.keep=FCString::Atoi(*tokens[5]);hand.slot=FCString::Atoi(*tokens[9]);
                if(hand.keep< -1||hand.keep>2||hand.slot<0||hand.slot>2||hand.when<0||hand.when>=57600)return false;
                if(!picks.IsEmpty()&&hand.when<=picks.Last().when)return false;
                for(int i=0;i<3;++i){
                    hand.first[i]=FCString::Atoi(*tokens[2+i]);
                    hand.finalIds[i]=FCString::Atoi(*tokens[6+i]);
                }
                picks.Add(hand);
            }else if(tokens[0]==TEXT("S")&&!seed){
                if(tokens.Num()!=6)return false;
                hero=FCString::Atoi(*tokens[1]);seed=FCString::Atoi(*tokens[2]);
                automatic=tokens[3]==TEXT("1");
                at[0]=FCString::Atoi(*tokens[4]);at[1]=FCString::Atoi(*tokens[5]);
                if(hero<0||hero>=flight::NPilots||seed<1||seed>999999)return false;
                for(int n:at)if(n<1||n>57600)return false;
            }else return false;
        }
        return seed&&!moves.IsEmpty()&&!picks.IsEmpty();
    }
} proof;
void ProofControls(flight::Input& in)
{
    // The built-in playtest driver aims at the closest live target. It
    // produces the same buttons on either side of the comparison.
    in.move=proof.moves[proof.step/21];
    if(proof.automatic)in.cast=in.skill=in.dash=in.manual=false;
}
void ProofStep()
{
    ++proof.step;
    proof.dodging+=r.dashTime>0;
    if(proof.verifyPose)Check(false,TEXT("Input replay expected one simulation step per frame"));
    proof.verifyPose=true;
    proof.expectedBeat=-1;
    proof.triggerDash=!proof.evading&&r.dashTime>0;
    proof.evading=r.dashTime>0;
    proof.lastDashes+=proof.triggerDash;
    for(int i=0;i<r.nFx;++i)if(r.fx[i].kind==flight::Fire){
        if(proof.expectedBeat>=0)Check(false,TEXT("One weapon beat per step"));
        proof.expectedBeat=int(r.fx[i].attack);
        if(!proof.swings++){
            if(proof.opening==0)proof.opening=proof.step;
            Shot(TEXT("opening"));
        }
    }
    if(proof.InWindow())Shot(*FString::Printf(TEXT("inspect-%05d"),proof.step));
    if(proof.step==proof.at[0])Shot(TEXT("point-a"));
    else if(proof.step==proof.at[1])Shot(TEXT("point-b"));
}
void ProofCloseLayer(int index,int end,bool interrupted)
{
    auto& w=proof.window[index];
    if(!w.start)return;
    // Every start contributes once. In particular a numerically positive
    // blend below 0.1 must not count as a dominant weapon stroke.
    const int band=w.peak>=.5f?4:w.peak>=.25f?3:w.peak>=.1f?2:w.peak>0?1:0;
    ++proof.contribution[index][band];
    if(w.hidden)Log(FString::Printf(TEXT("RECOVERY action=%d step=%d lead=%d steps=%d return=%d peak=%.9g cut=%d"),
        index,w.start,w.lead,end-w.start,w.first,w.peak,int(interrupted)));
    w={};
}
bool ProofPose()
{
    if(!proof.verifyPose){
        // Keep these draws out of weapon and input counters. Only the
        // geometric inspection consumes the intervening material rows.
        if(proof.traceSkin&&proof.step>0&&ui.page==Page::Play&&!r.route.ending){
            if(!HeroModelDrawn(0,proof.hero)){
                if(flight::guardianShot(r)<0)return false;
                ++proof.offStage;
            }else if(!Stage.castRig.IsValid()||!proof.Capture(*Stage.castRig,frame-1,true))return false;
        }
        return true;
    }
    proof.verifyPose=false;
    if(proof.traceSkin){
        if(r.route.ending)++proof.ending;
        else if(!HeroModelDrawn(0,proof.hero)){
            if(flight::guardianShot(r)<0)return false;
            ++proof.unseen;
        }else if(!Stage.castRig.IsValid()||!proof.Capture(*Stage.castRig,frame-1,false))return false;
    }
    const bool fired=proof.expectedBeat>=0;
    const bool castNow=r.casts>proof.lastCasts;
    const bool skillNow=r.skill.uses>proof.lastUses;
    proof.lastCasts=r.casts;
    proof.lastUses=r.skill.uses;
    const int actions=int(fired)+int(castNow)+int(skillNow)+int(proof.triggerDash);
    // A competing gesture can completely cover an arm at the instant of
    // release. Follow that same layer until recovery, not the next windup.
    // Upper-body weight is a renderer input, not screen visibility.
    const bool restart[]={fired,castNow,skillNow,proof.triggerDash};
    for(int i=0;i<4;++i){
        auto& w=proof.window[i];
        if(!w.start)continue;
        const auto* bank=Stage.castRig.Get();
        const bool interrupted=r.route.ending||!bank||bank->frame!=bank->submitted.tick||
            !HeroModelDrawn(0,proof.hero);
        if(interrupted||restart[i]||!bank->submitted.key[w.slot]||(!i&&Stage.solo.swing<=0)){
            ProofCloseLayer(i,proof.step,interrupted);
            continue;
        }
        const float weight=bank->submitted.upper[w.slot];
        if(weight>0&&w.first<0)w.first=proof.step-w.start;
        w.peak=FMath::Max(w.peak,weight);
    }
    if(!actions)return true;
    if(r.route.ending){proof.atVictory+=actions;return true;}
    if(flight::guardianShot(r)>=0&&!HeroModelDrawn(0,proof.hero)){proof.offCamera+=actions;return true;}
    const auto& hero=Stage.solo;
    const auto& pose=hero.balance;
    const auto& timing=pose.timing;
    const float touch=proof.hero!=5?.4f:flight::returningBeat(proof.expectedBeat)?.625f:.25f;
    // Movement has already consumed the first 60 Hz increment before rendering.
    const float firstDash=flight::Dt/(r.perks[21]?.2f:.15f);
    if(!HeroModelDrawn(0,proof.hero)||pose.hero!=proof.hero||
       (fired&&(pose.weaponMotion.beat!=proof.expectedBeat||!FMath::IsNearlyEqual(timing.attackPhase,touch,.0001f)||timing.attackWeight<.999f))||
       (castNow&&(hero.gesture<.999f||(proof.hero==5&&(timing.feastWeight<.999f||timing.feastPhase>.0001f||
           timing.carnage!=(flight::feastStrikes(r)==8)))))||
       (skillNow&&(hero.shift<.999f||hero.shifts!=r.skill.uses))||
       (proof.triggerDash&&(!pose.dashing||pose.drive<=0||!FMath::IsNearlyEqual(pose.dodgePhase,firstDash,.0001f)))){
        Log(FString::Printf(TEXT("POSE step=%d hero=%d beat=%d/%d phase=%.4f weight=%.4f cast=%d/%.4f technique=%d/%.4f dash=%d/%.4f"),
            proof.step,pose.hero,proof.expectedBeat,pose.weaponMotion.beat,timing.attackPhase,timing.attackWeight,
            int(castNow),hero.gesture,int(skillNow),hero.shift,int(proof.triggerDash),pose.dodgePhase));
        return false;
    }
    const auto& rig=*Stage.castRig;
    const auto& sent=rig.submitted;
    const auto powerClip=proof.hero==5&&flight::feastStrikes(r)==8?FMovingCast::Carnage:FMovingCast::Cast;
    const auto sample=[&](int slot,float expected,int counter){
        if(!FMath::IsNearlyEqual(sent.key[slot],expected,.001f)){
            Log(FString::Printf(TEXT("SAMPLE step=%d clip=%d read=%.4f wanted=%.4f"),proof.step,slot,sent.key[slot],expected));
            return false;
        }
        auto& w=proof.window[counter];
        w.start=proof.step;w.slot=slot;w.peak=sent.upper[slot];
        w.hidden=w.peak==0;
        if(w.hidden){
            ++proof.covered[counter];
            for(int i=1;i<FMovingCast::Clips;++i)
                if(sent.upper[i]>sent.upper[w.lead])w.lead=i;
        }
        return true;
    };
    if(sent.tick!=rig.frame||
       (fired&&!sample(FMovingCast::Attack,proof.hero==5&&flight::returningBeat(proof.expectedBeat)?21.f:9.f,0))||
       (castNow&&!sample(powerClip,proof.hero==5?1.f:13.f,1))||
       (skillNow&&!sample(FMovingCast::Skill,11.f,2))||
       (proof.triggerDash&&!sample(FMovingCast::Dodge,1+15*firstDash,3)))return false;
    proof.attacks+=fired;proof.casts+=castNow;proof.skills+=skillNow;proof.dashes+=proof.triggerDash;
    proof.simultaneous+=actions>1;
    return true;
}
bool ProofFrame()
{
    auto fail=[this](const TCHAR* why){
        Log(FString::Printf(TEXT("DIVERGENCE step=%d hand=%d ids=%d/%d/%d kills=%d"),proof.step,proof.pick,
            r.choice[0],r.choice[1],r.choice[2],r.kills));
        Check(false,why);StopQA();return false;
    };
    if(!ProofPose())return fail(TEXT("Weapon or ability pose at release"));
    if(frame<18)return true;
    if(frame==18){
        if(d.Serial||d.Active||Book.BadCopies||Net.wire||Marathon||actReel||peerTest||
           !proof.Read(Book.Folder/TEXT("Input.tsv")))return fail(TEXT("Bad input stream or nonempty QA profile"));
        if(!Stage.castRig.IsValid())return fail(TEXT("Hero bank unavailable"));
        Stage.castRig->watchInputs=true;
        proof.traceSkin=FParse::Param(FCommandLine::Get(),TEXT("InputSkin"));
        if(FParse::Param(FCommandLine::Get(),TEXT("WeaponOpening"))){
            if(!proof.traceSkin||!proof.automatic)return fail(TEXT("Weapon opening requires an automatic skin replay"));
            proof.opening=0;
        }
        FString windows;
        if(FParse::Value(FCommandLine::Get(),TEXT("InputClips="),windows)){
            TArray<FString> targets;
            windows.ParseIntoArray(targets,TEXT("-"),false);
            if(targets.IsEmpty()||targets.Num()>6)return fail(TEXT("Too many observation windows"));
            for(const auto& target:targets){
                const int focus=FCString::Atoi(*target);
                if(!target.IsNumeric()||focus<37||focus>57576)return fail(TEXT("Observation step"));
                proof.windows.Add(focus);
            }
        }
        d.Profile.pilots|=1u<<proof.hero;
        ui.campaign=true;ui.pilot=proof.hero;ui.seed=proof.seed;
        Handle(Action::Start);
        if(!InFlight||!r.act.active||r.pilot!=proof.hero||r.seed!=proof.seed)return fail(TEXT("Solo opening"));
        Log(FString::Printf(TEXT("DRIVE hero=%d seed=%u automatic=%d hands=%d"),r.pilot,r.seed,
            int(proof.automatic),proof.picks.Num()));
    }else if(ui.page==Page::Results){
        ++proof.finished;
        if(proof.finished==35||proof.finished==108){
            if(!ui.finale()||!HeroModelDrawn(0,proof.hero))return fail(TEXT("Victory actor"));
            const auto* pose=Stage.castRig->tracks.Find(sillage::probe::Hero(0));
            if(!pose)return fail(TEXT("Victory track"));
            if(proof.finished==35){
                if(!(pose->scale>0.f&&pose->scale<1.f))return fail(TEXT("Arrival scale"));
                Shot(TEXT("arrival"));
            }else{
                if(!FMath::IsNearlyEqual(pose->scale,1.27f,.001f))return fail(TEXT("Final pose scale"));
                Log(FString::Printf(TEXT("TABLEAU hero=%d scale=%.3f"),pose->model,pose->scale));
                Shot(TEXT("victory"));
            }
        }
        if(proof.finished==210){
            if(ui.finale()||ui.showHistory||r.pilot!=proof.hero)return fail(TEXT("Score table"));
            Shot(TEXT("results"));
        }
        if(proof.finished<219)return true;
        if(proof.traceSkin){
            if(proof.recorded<=0||proof.recorded+proof.unseen+proof.ending!=proof.step||
               !FFileHelper::SaveArrayToFile(proof.skin,*(Book.Folder/TEXT("hero.skin"))))
                return fail(TEXT("Input material rows"));
            Log(FString::Printf(TEXT("PALETTE hero=%d rows=%d unseen=%d ending=%d"),
                proof.hero,proof.recorded,proof.unseen,proof.ending));
            Log(FString::Printf(TEXT("DISPLAYS extra=%d hidden=%d"),proof.repeated,proof.offStage));
        }
        for(int i=0;i<4;++i){
            ProofCloseLayer(i,proof.step+1,true);
            const auto& groups=proof.contribution[i];
            Log(FString::Printf(TEXT("WEIGHT action=%d zero=%d below10=%d below25=%d below50=%d majority=%d"),
                i,groups[0],groups[1],groups[2],groups[3],groups[4]));
        }
        Log(FString::Printf(TEXT("COVERED weapon=%d power=%d skill=%d dodge=%d"),
            proof.covered[0],proof.covered[1],proof.covered[2],proof.covered[3]));
        Log(FString::Printf(TEXT("CONTACT weapon=%d power=%d skill=%d dodge=%d overlap=%d final=%d hidden=%d starts=%d"),
            proof.attacks,proof.casts,proof.skills,proof.dashes,proof.simultaneous,proof.atVictory,proof.offCamera,proof.lastDashes));
        if(proof.attacks+proof.casts+proof.skills+proof.dashes+proof.atVictory+proof.offCamera!=
           proof.swings+r.casts+int(r.skill.uses)+proof.lastDashes)return fail(TEXT("Total starts"));
        Log(FString::Printf(TEXT("ARRIVAL %d %d %d %d %d %d %d hands=%d fire=%d drawn=%d missed=%d"),
            proof.step,r.kills,r.casts,int(r.skill.uses),proof.dodging,r.level,int(r.act.won()),proof.pick,proof.swings,proof.drawn,proof.missing));
        Check(r.act.won()&&proof.pick==proof.picks.Num()&&proof.swings&&proof.drawn&&!proof.missing&&
              (!proof.automatic||(!r.casts&&!r.skill.uses&&!proof.dodging)),TEXT("Full input replay"));
        StopQA();return false;
    }else if(ui.page!=Page::Play)return fail(TEXT("Unexpected route"));
    else if(proof.step>0&&flight::guardianShot(r)<0){
        if(HeroModelDrawn(0,proof.hero))++proof.drawn;
        else ++proof.missing;
    }
    if(frame>66000||!proof.moves.IsValidIndex(proof.step/21))return fail(TEXT("Movement exhausted"));
    if(!r.reward){
        if(hold>0&&proof.InWindow())
            Shot(*FString::Printf(TEXT("suspend-%05d-%05d"),proof.step,frame));
        if(proof.pause){
            if(proof.pause!=57)return fail(TEXT("Unexpected choice"));
            ++proof.pick;proof.pause=0;
        }
        return true;
    }
    if(!proof.picks.IsValidIndex(proof.pick))return fail(TEXT("Unexpected hand"));
    const auto& card=proof.picks[proof.pick];
    if(proof.step!=card.when||flight::guardianShot(r)>=0)return fail(TEXT("Hand timing"));
    if(!proof.pause){
        for(int i=0;i<3;++i)if(r.choice[i]!=card.first[i])return fail(TEXT("First offer"));
        if(!ui.pickOpen)return fail(TEXT("Offer hidden"));
    }
    ++proof.pause;
    // Capture one genuine first choice before the driver can select a
    // card or request a redraw. Use the keyboard, then restore the focus
    // by completing a full cycle, within the existing 57-frame window.
    if(proof.opening>0&&!proof.pick&&proof.pause>=8&&proof.pause<=16){
        if(!ui.pickOpen||ui.previewCard>=0)return fail(TEXT("Unexpected first selection"));
        const int phaseInOffer=(proof.pause-8)%3;
        if(phaseInOffer==0){
            Log(FString::Printf(TEXT("DRAFT step=%d ids=%d/%d/%d focus=%d selected=%d french=%d"),proof.step,
                r.choice[0],r.choice[1],r.choice[2],int(ui.focus),int(ui.previewCard),int(d.Options.french)));
            Shot(*FString::Printf(TEXT("draft-%d"),int(ui.focus)));
        }else if(phaseInOffer==1)Key(EKeys::Right);
    }
    auto select=[this](int slot){Key(slot==0?EKeys::One:slot==1?EKeys::Two:EKeys::Three);};
    if(card.keep>=0){
        if(proof.pause==18)select(card.keep);
        if(proof.pause==22){
            if(ui.previewCard!=card.keep)return fail(TEXT("Redraw preview"));
            Key(EKeys::R);
        }
    }
    if(proof.pause==45)select(card.slot);
    if(proof.pause==50){
        if(!ui.pickOpen||ui.previewCard!=card.slot)return fail(TEXT("Selection preview"));
        for(int i=0;i<3;++i)if(r.choice[i]!=card.finalIds[i])return fail(TEXT("Final offer"));
        const TCHAR* family=r.gift==flight::Normal?(flight::overdrive(r)?TEXT("oath"):TEXT("card")):
            r.gift==flight::Attunement?TEXT("passive"):r.gift==flight::Calling?TEXT("calling"):
            r.gift==flight::Evolution?TEXT("path"):TEXT("unknown");
        const auto shown=[&](int slot){return r.gift==flight::Normal&&!flight::overdrive(r)?r.stack(r.choice[slot])+1:1;};
        Log(FString::Printf(TEXT("OFFER %d %d %d %s %d %d %d"),proof.step,r.act.offered,
            int(flight::discovery(r.act)),family,shown(0),shown(1),shown(2)));
        Log(FString::Printf(TEXT("SELECT step=%d ids=%d/%d/%d keep=%d slot=%d"),proof.step,
            r.choice[0],r.choice[1],r.choice[2],card.keep,card.slot));
        Shot(*FString::Printf(TEXT("hand-%02d"),proof.pick));
    }
    if(proof.pause==57)Key(EKeys::Enter);
    if(proof.pause>57)return fail(TEXT("Selection refused"));
    return true;
}
