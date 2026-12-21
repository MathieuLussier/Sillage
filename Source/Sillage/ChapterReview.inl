// Targeted visual and timing witnesses. Never used by Journey. Simulated
// casts at 60 Hz, no end-of-run, rewards or filesystem writes to a ledger.
struct FChapterReview {
    chapter_scene::Exercise director;
    struct FSpec { int chapter; uint32 seed; int subject; };
    TArray<FSpec> list;
    TUniquePtr<flight::Run> shadow;
    TArray<float> calm,dense;
    FString prefix,pending;
    int style=0,index=-1,lastCue=0,exercise=0;
    bool enabled=false,done=false;
} review6;
void OpenReview(){
    auto& lab6=review6;
    lab6.enabled=QA&&FParse::Param(FCommandLine::Get(),TEXT("ChapterScene"));
    if(!lab6.enabled)return;
    if(travel.enabled||motionStudy||proof.active||Net.wire||peerTest||d.Serial||d.Active||!Book.Log.receipts.empty()){
        Check(false,TEXT("Use an empty, single-purpose SkyTest folder for the chapter review"));
        lab6.done=true;return;
    }
    FString selected6;
    FParse::Value(FCommandLine::Get(),TEXT("Pairs6="),selected6);
    FParse::Value(FCommandLine::Get(),TEXT("View6="),lab6.style);
    FParse::Value(FCommandLine::Get(),TEXT("Exercise6="),lab6.exercise);
    if(lab6.exercise<0||lab6.exercise>2){
        Check(false,TEXT("Unknown chapter exercise"));lab6.done=true;return;
    }
    TArray<FString> fields6;
    selected6.ParseIntoArray(fields6,TEXT("+"),false);
    const int first6=lab6.exercise==2?6:lab6.exercise;
    const int last6=lab6.exercise==2?13:lab6.exercise==1?5:0;
    for(const auto& field6:fields6){
        FString zone6,seed6;
        if(!field6.Split(TEXT("."),&zone6,&seed6)||!zone6.IsNumeric()||!seed6.IsNumeric())break;
        const int chapter6=FCString::Atoi(*zone6);
        const auto key6=FCString::Atoi64(*seed6);
        if(chapter6<1||chapter6>flight::playableActs()||key6<1||key6>2147483647)break;
        for(int cue6=first6;cue6<=last6;++cue6)
            lab6.list.Add(FChapterReview::FSpec{chapter6,uint32(key6),cue6});
    }
    if(!lab6.list.Num()||lab6.list.Num()!=fields6.Num()*(last6-first6+1)||fields6.Num()>36||lab6.list.Num()>96||lab6.style<0||lab6.style>3){
        Check(false,TEXT("Invalid seed sequence, chapter or camera profile"));
        lab6.done=true;return;
    }
    lab6.shadow=MakeUnique<flight::Run>();
    if(auto* cap6=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))cap6->Set(60.f,ECVF_SetByCode);
    const bool lean6=lab6.style==1||lab6.style==3;
    const bool contrast6=lab6.style==2||lab6.style==3;
    ui.access={};ui.quality=lean6?0:2;
    ui.access.hazardContrast=contrast6?1:0;
    ui.access.palette=contrast6?2:0;
    ui.access.text=lean6?2:0;
    ui.access.reducedMotion=ui.access.reducedFlash=lean6?1:0;
    Log(FString::Printf(TEXT("REVIEW staged=1 pairs=%d view=%d stage=%d quality=%d enhanced=%d palette=%d reduced=%d large=%d crowd=%d"),
        fields6.Num(),lab6.style,flight::chapterStage(),ui.quality,int(ui.access.hazardContrast),
        int(ui.access.palette),int(ui.access.reducedMotion),int(ui.access.text),lean6?4:1));
}
void ReviewReport(){
    // A command-list delta may include time spent encoding the previous
    // picture. Timing excludes the two intervals immediately following a shot.
    for(int i=0;i<2;++i){
        auto& times6=i?review6.dense:review6.calm;
        if(!times6.Num())continue;
        times6.Sort();
        Log(FString::Printf(TEXT("SCENE_MS %s samples=%d p50=%.3f p95=%.3f peak=%.3f"),
            i?TEXT("arena"):TEXT("road"),times6.Num(),times6[times6.Num()/2],times6[times6.Num()*95/100],times6.Last()));
    }
    Check(!d.Serial&&!d.Active&&Book.Log.receipts.empty()&&!d.Profile.runs,TEXT("Review cannot award a campaign victory"));
    review6.done=true;
}
bool ReviewFrame(float delta6){
    using chapter_scene::Cue;
    auto& lab6=review6;
    auto& scene6=lab6.director;
    if(!lab6.pending.IsEmpty()){
        Log(FString::Printf(TEXT("VIEW %s actors=%d trace=%d sign=%d strength=%.3f land=%d glyph=%d/%d companions=%d ground=%d"),
            *lab6.pending,Stage.courtCount6,Stage.tracePieces6,Stage.livePieces6,Stage.omenStrength6,
            Stage.landLoaded,Stage.arcLoaded,Stage.arcExpected,Stage.companionCount6,
            int(Stage.loam&&Stage.loam->IsRegistered()&&Stage.loam->IsRenderStateCreated()&&
                Stage.loam->IsVisible()&&Stage.loam->GetNumSections()==1&&Stage.loam->IsMeshSectionVisible(0))));
        lab6.pending.Reset();
    }
    if(lab6.done){StopQA();return false;}
    if(frame<36)return true;
    if(lab6.index<0||scene6.over){
        if(++lab6.index>=lab6.list.Num()){
            ReviewReport();StopQA();return false;
        }
        auto spec6=lab6.list[lab6.index];
        if(!scene6.stage(r,*lab6.shadow,spec6.seed,spec6.chapter,spec6.subject)){
            Log(FString::Printf(TEXT("REJECT code=%d seed=%u"),scene6.error,spec6.seed));
            Check(false,TEXT("Failed to prepare a valid seed in the current catalogue"));StopQA();return false;
        }
        ui.lobby.playing=false;
        lab6.prefix=FString::Printf(TEXT("R%02d-B%02d"),scene6.place+1,scene6.chief+1);
        if(spec6.subject)lab6.prefix+=FString::Printf(TEXT("-X%02d"),spec6.subject);
        Log(FString::Printf(TEXT("PAIR %s seed=%u chapter=%d plan=%d"),*lab6.prefix,r.seed,scene6.chapter,int(r.act.plan)));
        ui.pilot=r.pilot;ui.campaign=true;ui.suspended=false;ui.page=Page::Play;
        ui.pickHover=ui.pickOpen=false;ui.seenSites=-1;ui.completedSite=-1;ui.noticeUntil=0;
        ui.resetFigures();Stage.ResetEffects();Stage.rumble=0;Stage.time=0;
        InFlight=true;
    }
    if(!scene6.advance(r,*lab6.shadow)){
        Log(FString::Printf(TEXT("REJECT code=%d pair=%s frame=%d"),scene6.error,*lab6.prefix,scene6.age));
        Check(false,TEXT("Missing live gesture or inconsistent last-step result"));StopQA();return false;
    }
    // Same four-avatar projection as the motion lab. This is occlusion
    // stress, never a substitute for a connected, four-client campaign.
    if(lab6.style==1||lab6.style==3){
        MotionCompany(scene6.age%180);
        Net.view=r;ui.lobby.local=true;
        for(int index6=0;index6<4;++index6){
            auto& model6=ui.lobby.party[index6];
            const int hero6=index6?8:r.pilot;
            model6.name=FString::Printf(TEXT("P%d"),index6+1);
            model6.pilot=hero6;
            model6.pose.pilot=hero6;
            if(!index6)model6.pose=sail::Avatar::read(r,0,0);
        }
    }
    Music.Listen(r);
    Stage.BeginEffects(ui,r);
    for(int f6=0;f6<r.nFx;++f6){
        ui.contact(r.fx[f6]);Stage.Burst(r.fx[f6]);Music.Effect(r.fx[f6],r);
    }
    if(frame>lab6.lastCue+2&&scene6.age>15&&delta6>0){
        if(scene6.subject||scene6.age>=chapter_scene::Director::GateTime+5)lab6.dense.Add(delta6*1000);
        else if(scene6.age<chapter_scene::Director::GateTime)lab6.calm.Add(delta6*1000);
    }
    if(scene6.cue==Cue::None)return true;
    if(scene6.cue==Cue::End){
        if(scene6.subject){
            Log(FString::Printf(TEXT("EXERCISE %s id=%d source=%d predicted=%d launch=%d flanks=%d signals=%d zones=%d expired=%d ax=%.5f ay=%.5f bx=%.5f by=%.5f"),
                *lab6.prefix,scene6.subject,scene6.source,scene6.due,scene6.launch,scene6.flanks,scene6.signals,
                scene6.zoneCount,scene6.activeUntil,scene6.origin.x,scene6.origin.y,scene6.end.x,scene6.end.y));
        }
        Log(FString::Printf(TEXT("COMPARE %s damage=%.6f afterDash=%.6f end=%d due=%d phase=%d next=%d"),
            *lab6.prefix,scene6.damage,scene6.evaded,scene6.age,scene6.contactAt,scene6.phaseAt,scene6.replyAt));
        Check(scene6.over&&!r.route.ending&&scene6.damage>0&&!scene6.evaded,TEXT("Matched step at the live boundary"));
        return true;
    }
    if(lab6.index>0&&scene6.cue<Cue::Trace)return true;
    if(FScreenshotRequest::IsScreenshotRequested()){
        Check(false,TEXT("Previous image not rendered before the next cue"));StopQA();return false;
    }
    const TCHAR* form6=scene6.cue==Cue::Dodge?TEXT("last"):scene6.cue==Cue::Impact?TEXT("spent"):TEXT("sample");
    lab6.pending=lab6.prefix+TEXT("-")+UTF8_TO_TCHAR(chapter_scene::name(scene6.cue));
    Log(FString::Printf(TEXT("FRAME %s age=%d role=%s hp=%.3f zones=%d shots=%d shape=%d width=%.3f inside=%.3f px=%.4f py=%.4f"),
        *lab6.pending,scene6.age,form6,r.hp,r.nZones,r.nShots,scene6.kind,scene6.radius,-scene6.margin,r.p.x,r.p.y));
    Shot(*lab6.pending);lab6.lastCue=frame;
    return true;
}
