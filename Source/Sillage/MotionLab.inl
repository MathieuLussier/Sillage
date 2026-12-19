// Included inside FSky. The normal game uses only the roster invalidation.
// Synthetic scenes never call Save(), grant loot or open a party transport.
bool motionStudy=false,motionPerf=false,motionTrace=false,motionProfile=false;
bool motionTiming=false,motionCapture=false;
bool motionBatch=false;
int motionCase=0,motionCrowd=0,motionQuality=2,motionMask=0,motionPlace=0;
int motionKills=0,motionFires=0,motionHits=0,motionCues=0;
double motionPrevious=0;
sillage::motion::Scene motionScene;
sillage::probe::Study motionProbe;
TMap<int,int> motionActions;
TArray<double> motionWall,motionStage,motionGame,motionRender,motionRhi,motionGpu,motionDraw,motionMemory;

void RefreshMotionRoster(){
    const auto& c=ui.lobby;
    const int place=ui.inCamp()?(ui.page==Page::Lobby?1:3):c.playing&&InFlight?2:0;
    const int mask=place==3?1:place?c.mask:0;
    if(place==motionPlace&&mask==motionMask)return;
    // The same class, same seat and similar position do not establish actor
    // continuity across a launch or a disconnect. Unaffected seats keep gait.
    const int changed=place==motionPlace?(mask^motionMask):15;
    for(int i=0;i<4;++i)if(changed&(1<<i))Stage.party[i]={};
    motionPlace=place;motionMask=mask;
}
void OpenMotionStudy(){
    const auto* cmd=FCommandLine::Get();
    motionPerf=motionStudy&&FParse::Param(cmd,TEXT("MotionPerf"));
    motionBatch=motionStudy&&!motionPerf&&FParse::Param(cmd,TEXT("MotionAll"));
    motionTiming=motionPerf||(actReel&&FParse::Param(cmd,TEXT("MeasureRun")));
    motionTrace=(motionStudy&&!motionPerf)||(peerTest&&FParse::Param(cmd,TEXT("MotionTrace")));
    if(motionTrace)motionProbe.events.Reserve(1024);
    if(!motionStudy)return;
    FParse::Value(cmd,TEXT("MotionCase="),motionCase);
    FParse::Value(cmd,TEXT("MotionQuality="),motionQuality);
    FParse::Value(cmd,TEXT("MotionCrowd="),motionCrowd);
    motionProfile=!motionPerf&&FParse::Param(cmd,TEXT("MotionProfile"));
    motionCapture=!motionPerf&&FParse::Param(cmd,TEXT("MotionCapture"));
    if(motionPerf&&!motionCrowd)motionCrowd=1;
    if(!motionPerf)motionCrowd=0;
    if(motionBatch){
        motionCase=0;motionProfile=false;motionCapture=false;
        if(auto* cap=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))cap->Set(0.f,ECVF_SetByCode);
    }
    motionQuality=FMath::Clamp(motionQuality,0,2);
    if(motionCrowd<0||motionCrowd>flight::MaxEnemies||motionCase<0||motionCase>=sillage::motion::Count){
        Check(false,TEXT("Unknown motion fixture"));motionCase=0;motionCrowd=0;
    }
    ui.quality=motionQuality;
    // Preserve the player's setup. Only scratch options are used in this run.
    d.Options=sail::Settings{};d.Options.shake=0;d.Options.master=84;
    d.Options.music=31;d.Options.effects=85;
    if(!motionBatch)Log(FString::Printf(TEXT("MOTION case=%d seed=603711 quality=%d crowd=%d legacy=%d profile=%d combat=%d capture=%d"),
        motionCase,motionQuality,motionCrowd,int(FParse::Param(cmd,TEXT("LegacyMotion"))),
        int(motionProfile),int(FParse::Param(cmd,TEXT("MotionCombat"))),int(motionCapture)));
}
void BeginMotionTrace(float dt){
    sillage::probe::active=&motionProbe;
    motionProbe.team=peerTest!=0;
    motionProbe.frame=frame;motionProbe.dt=dt;motionProbe.section=sillage::motion::Live;
    motionProbe.tick=Current().seconds*60+Current().tick;
}
void ObserveMotion(const flight::Run& world,bool effectsChanged){
    namespace p=sillage::probe;
    motionProbe.tick=world.seconds*60+world.tick;
    if(motionProbe.team){
        const auto& c=ui.lobby;
        const int present=c.playing&&InFlight?c.mask:0;
        if(present!=motionProbe.mask)p::Event(TEXT("roster"),0,present,float(c.seat));
        for(int i=0;i<4;++i)if(present&(1<<i)){
            const auto& a=c.party[i].pose;
            const uint32 counters[]={a.shots,a.casts,a.skill.uses};
            for(int n=0;n<3;++n){
                auto& serial=motionProbe.sequence[i][n];
                const bool first=(motionProbe.mask&(1<<i))==0;
                if(first||counters[n]!=serial)
                    p::Event(first?TEXT("join"):TEXT("count"),p::Hero(i),n+1,float(counters[n]));
                serial=counters[n];
            }
        }
        motionProbe.mask=present;
    }
    if(effectsChanged)for(int i=0;i<world.nFx;++i){
        const auto& f=world.fx[i];
        if(f.kind==flight::Fire)++motionFires;
        if(f.kind==flight::Impact||f.kind==flight::Critical)++motionHits;
        if(f.kind==flight::Kill||f.kind==flight::Major)++motionKills;
        const bool hit=f.kind==flight::Impact||f.kind==flight::Critical;
        if(hit||f.kind==flight::Fire||f.kind==flight::PowerCast||f.kind==flight::PetStrike||
           f.kind==flight::Kill||f.kind==flight::Major||f.kind==flight::Hurt||f.kind==flight::Dash)
            p::Event(TEXT("fx"),hit?p::Foe(int(f.b.y)):0,f.kind,f.value);
    }
    // Emit edges at the tick submitted for rendering, once per change.
    for(int i=0;i<world.nEnemies;++i){
        const auto& e=world.enemies[i];
        const int old=motionActions.FindRef(e.uid);
        const int now=(e.warn>0?1:0)|(e.rush>0?2:0);
        if(now!=old){
            p::Event(TEXT("warning"),p::Foe(e.uid),now,e.warn);
            if(now)motionActions.Add(e.uid,now);else motionActions.Remove(e.uid);
        }
    }
}
void SampleMotionStats(double begin){
    const double now=FPlatformTime::Seconds();
    motionStage.Add((now-begin)*1000);
    if(motionPrevious)motionWall.Add((now-motionPrevious)*1000);
    motionPrevious=now;
    // Last completed samples, including GPU pipeline latency. No fence,
    // screenshots, per-frame logging or time spent waiting for timestamp queries.
    if(GGameThreadTime)motionGame.Add(FPlatformTime::ToMilliseconds(GGameThreadTime));
    if(GRenderThreadTime)motionRender.Add(FPlatformTime::ToMilliseconds(GRenderThreadTime));
    if(GRHIThreadTime)motionRhi.Add(FPlatformTime::ToMilliseconds(GRHIThreadTime));
    if(const auto cycles=RHIGetGPUFrameCycles())motionGpu.Add(FPlatformTime::ToMilliseconds(cycles));
    if(GNumDrawCallsRHI[0]>0)motionDraw.Add(GNumDrawCallsRHI[0]);
    if(motionStage.Num()%24==1)motionMemory.Add(double(FPlatformMemory::GetStats().UsedPhysical)/1048576.);
}
void FinishMotionStudy(){
    namespace p=sillage::probe;
    if(Stage.castRig){
        Log(FString::Printf(TEXT("PALETTE rows=%d capacity=%d overflow=%d"),Stage.castRig->peakRows,
            FMovingCast::Rows,Stage.castRig->overflow));
        Check(Stage.castRig->overflow==0,TEXT("No palette fallback"));
    }
    if(motionTiming){
        Log(FString::Printf(TEXT("MACHINE gpu=%s viewport=%dx%d peakMiB=%llu"),*GRHIAdapterName,
            int(ui.output.X),int(ui.output.Y),uint64(FPlatformMemory::GetStats().PeakUsedPhysical>>20)));
        auto stats=[&](const TCHAR* metric,TArray<double>& values){
            const int n=values.Num();
            if(!n){Log(FString::Printf(TEXT("PERF metric=%s n=0 unavailable"),metric));return;}
            values.Sort();
            Log(FString::Printf(TEXT("PERF metric=%s n=%d p50=%.4f p95=%.4f max=%.4f"),
                metric,n,values[n/2],values[n*95/100],values.Last()));
        };
        stats(TEXT("wall_ms"),motionWall);stats(TEXT("stage_ms"),motionStage);
        stats(TEXT("game_ms"),motionGame);stats(TEXT("render_ms"),motionRender);
        stats(TEXT("rhi_ms"),motionRhi);stats(TEXT("gpu_ms"),motionGpu);
        stats(TEXT("draw_calls"),motionDraw);stats(TEXT("working_set_MiB"),motionMemory);
    }
    if(!motionTrace)return;
    p::active=nullptr;
    const auto& study=motionProbe;
    for(int group=0;group<3;++group)for(int k=0;k<sillage::motion::Sections;++k){
        const auto& row=study.phase[group][k];
        if(!row.contacts)continue;
        Log(FString::Printf(TEXT("SOLE group=%d phase=%s support=%d pairs=%d slip_mm_s=%.5f below_mm=%.5f above_mm=%.5f"),
            group+1,p::Label(k),row.contacts,row.samples,row.slip*1000,row.penetration*1000,row.lift*1000));
        if(row.restarts)Log(FString::Printf(TEXT("REBASE group=%d phase=%s pairs=%d max_step_mm=%.5f"),
            group+1,p::Label(k),row.restarts,row.jump*1000));
    }
    FString events=TEXT("frame,tick,kind,actor,id,value\n");
    for(const auto& e:study.events){
        if(FCString::Strcmp(e.what,TEXT("voice"))==0)++motionCues;
        events.Appendf(TEXT("%d,%d,%s,%llu,%d,%.6f\n"),e.frame,e.tick,e.what,e.actor,e.id,e.value);
    }
    const FString file=motionBatch?FString::Printf(TEXT("motionBatch%02d.csv"),motionCase):FString(TEXT("motion.csv"));
    Check(FFileHelper::SaveStringToFile(events,*(Book.Folder/file),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("Motion chronology"));
    Log(FString::Printf(TEXT("MOTION trace=%d overflow=%d invalid=%d fires=%d hits=%d kills=%d voices=%d"),
        study.events.Num(),study.overflow,study.invalid,motionFires,motionHits,motionKills,motionCues));
    if(motionStudy){
        Check(!study.invalid&&!study.overflow,TEXT("Motion trace integrity"));
        if(motionScene.combat)Check(motionFires&&motionHits&&motionCues&&r.casts&&r.skill.uses,TEXT("Motion combat events"));
    }
}
void MotionCamera(FMinimalViewInfo& v)const{
    namespace motion=sillage::motion;
    if(motionProbe.follow&&motionProbe.subject){
        const double range=motionCase==motion::Pond?1.45:motionCase==motion::Glow||motionCase==motion::Lamp?1.2:2.75;
        const FVector centre=motionProbe.focus*100;
        v.Location=centre+FVector(-range*86,-range*15,range*52);
        v.Rotation=(centre-v.Location).Rotation();v.FOV=67;return;
    }
    if(motionCase==motion::Obstacle){
        const auto& face=motionScene.dir;
        const auto& at=motionScene.at;
        const FVector centre(at.x*100,at.y*100,105);
        v.Location=centre+FVector(-3*face.x-3*face.y,-3*face.y+3*face.x,1.48)*100;
        v.Rotation=(centre-v.Location).Rotation();v.FOV=79;return;
    }
    const bool large=motionCase==21||motionCase==68||motionCase==42||
        (motionCase>=motion::Champion&&motionCase<motion::Bird)||(motionCase>=25&&motionCase<=35)||motionCase==sillage::motion::Entrance||
        (motionCase>=47&&motionCase<=52);
    const auto& point=motionScene.at;
    // Keep the timber fence behind the camera. Film the summoned soldier
    // from the opposite side so its owner never stands between it and us.
    const bool opposite=motionCase==motion::Legion||motionCase==motion::Echo;
    v.Location=FVector(point.x+(opposite?4.5:large?-7.5:-4.5),point.y,large?3.65:1.55)*100;
    v.Rotation=FRotator(-6,opposite?180:0,0);v.FOV=large?86.f:77.f;
}
void MotionCompany(int k){
    auto& c=ui.lobby;c.playing=true;c.mask=15;c.seat=0;
    for(int j=0;j<4;++j){
        auto& actor=c.party[j].pose;
        actor=sail::Avatar::read(r,k/26,k/146);
        actor.p.x+=j%2*1.85f;actor.p.y+=j/2*1.9f;
        for(int i=0;i<5;++i){
            const float a=(5*j+i)*.31416f+k*.02f;
            const flight::V radial{FMath::Cos(a),FMath::Sin(a)};
            actor.skill.minions[i]={{r.p.x+4.4f*radial.x,r.p.y+4.4f*radial.y},
                radial,12-k*flight::Dt,(45-(k+7*i)%45)*flight::Dt};
        }
    }
}
void MotionBoundary(){
    motionProfile=false;
    ui.time=.4f;
    Stage.time=Stage.rumble=0;
    Stage.solo={};for(auto& a:Stage.party)a={};
    Stage.tracks.Reset();Stage.streaks.Reset();Stage.wetPrints.Reset();Stage.marker=0;
    if(Stage.castRig)Stage.castRig->tracks.Reset();
    for(auto& item:Stage.bankLife)item.startled=-1;
    Stage.hostile={};Stage.allied={};
    Stage.Focus=FVector2D(r.p.x+.65f,r.p.y);
    Music.Voices.Reset();Music.Clatter=Music.Alert=0;
    for(auto& t:Music.Cool)t=0;
    motionProbe={};motionActions.Reset();
    motionFires=motionHits=motionKills=motionCues=0;
    Log(FString::Printf(TEXT("MOTION case=%d seed=603711 quality=%d crowd=0 legacy=%d profile=mixed combat=0 capture=12"),
        motionCase,motionQuality,int(FParse::Param(FCommandLine::Get(),TEXT("LegacyMotion")))));
}
void MotionSheet(int k){
    // Six pairs, gameplay and side camera, captured without changing dt.
    // The final pair shows wind-up and release of an attack at rest.
    static constexpr int moments[]={12,35,62,96,115,132,146,183,217,236,277,304};
    for(int j=0;j<12;++j)if(k==moments[j]){
        motionProfile=(j%2)==1&&motionCase!=sillage::motion::BeastPage;
        Shot(*FString::Printf(TEXT("motionBatch%02d_%02d"),motionCase,j));
        break;
    }
}
void MotionFrame(){
    namespace m=sillage::motion;
    const int elapsed=frame-24;
    if(elapsed<0)return;
    const int k=motionBatch?elapsed%(m::Duration+1):elapsed;
    if(motionBatch)motionCase=elapsed/(m::Duration+1);
    if(motionBatch&&motionCase>=m::Count)return;
    if(k==0){
        const bool combat=!motionPerf&&motionCase<9&&FParse::Param(FCommandLine::Get(),TEXT("MotionCombat"));
        motionScene.Begin(r,motionCase,combat,motionCrowd);
        if(motionCase==m::Lamp){
            // The first island may have both lantern positions on roads.
            // Use the same eligibility checks as MarchLife.
            bool found=false;
            for(int site:{0,1,3,5,6,7,8}){
                if(found||flight::dungeon(r.act,site))continue;
                const auto& island=flight::land(r.act).sites[site];
                for(int side:{-1,1}){
                    const float angle=side*(site%2?1.34f:1.73f);
                    const flight::V pos{island.p.x+FMath::Cos(angle)*(island.radius+1.28f),
                                        island.p.y+FMath::Sin(angle)*(island.radius+1.28f)};
                    if(flight::onTrail(r.act,pos,-.65f)||flight::onTrail(r.act,{pos.x+1.5f,pos.y},-.6f))continue;
                    motionScene.at=pos;r.p=pos;found=true;break;
                }
            }
            Check(found,TEXT("Lamp by a free bank"));
        }
        if(motionBatch)MotionBoundary();
        ui.pilot=r.pilot;InFlight=true;ui.page=Page::Play;
        const bool isolate=(motionCase>=10&&motionCase<m::Obstacle||
            motionCase>=m::Reinforcement&&motionCase<m::Procession)&&!motionPerf;
        if(Stage.castRig)Stage.castRig->hideFallen=isolate;
        if(isolate)r.hp=0;
        if(motionCase>=m::Bird){
            static constexpr int groups[]={7,7,8,9,6};
            motionProbe.follow=groups[motionCase-m::Bird];
        }
        if(motionCase==m::BeastPage){ui.page=Page::Beast;ui.beast=20;InFlight=false;motionProfile=false;}
        Music.recordTick=0;Music.recording.Reset();
    }
    if(k>=m::Duration){
        if(k>m::Duration)return;
        if(motionPerf)Check(motionStage.Num()==300&&r.nEnemies==motionCrowd,TEXT("Motion load"));
        else if(motionCapture)Check(Music.recording.Num()==6*32000*4&&
            FFileHelper::SaveArrayToFile(Music.recording,*(Book.Folder/TEXT("motion.pcm"))),TEXT("Motion audio"));
        Check(Stage.loaded==int(FWindStage::Count),TEXT("Motion fixtures rendered"));
        if(!FParse::Param(FCommandLine::Get(),TEXT("LegacyMotion"))){
            bool ready=true;
            for(auto& model:Stage.castRig->models)ready=ready&&model.batch.Mesh!=nullptr;
            Check(ready,TEXT("Motion 49 rig banks available"));
        }
        if(motionBatch){
            FinishMotionStudy();
            Log(FString::Printf(TEXT("BATCH end=%d failed=%d"),motionCase,Ensures));
            if(motionCase+1<m::Count)return;
            motionTrace=false;
        }
        StopQA();return;
    }
    if(motionTrace)BeginMotionTrace(flight::Dt);
    motionProbe.section=motionScene.Tick(r,k);
    // Put one ambient actor on clear ground in this isolated scene. The
    // production living-bank code still drives its jump, flight and fade.
    if(motionCase>=m::Bird&&motionCase<=m::Glow){
        if(k==4){
            Stage.bankLife.Reset();
            const int part=motionCase==m::Bird?FWindStage::Crow:motionCase==m::Pond?FWindStage::Toad:FWindStage::Wisp;
            Stage.bankLife.Add({FVector(r.p.x-2,r.p.y-1.6,.18),1,90,part});
            motionProbe.subject=0;
        }
        if(k>4&&Stage.bankLife.Num()==1){
            auto& detail=Stage.bankLife[0];
            const int period=motionCase==m::Pond?62:165;
            if(k%period<26)detail.startled=0;
        }
        if(k==m::Duration-1)Stage.bankLife.Reset();
    }
    if(motionPerf&&motionCrowd>1)MotionCompany(k);
    if(motionTrace)ObserveMotion(r,true);
    for(int j=0;j<r.nFx;++j){Stage.Burst(r.fx[j]);Music.Effect(r.fx[j],r);}
    if(motionCapture&&k%2==0)Shot(*FString::Printf(TEXT("motion%04d"),k/2));
    if(motionBatch)MotionSheet(k);
    const double begin=motionPerf?FPlatformTime::Seconds():0;
    Stage.Frame(ui,r,d.Options,flight::Dt,16.f/9.f,InFlight);
    if(motionPerf&&k>=60)SampleMotionStats(begin);
    for(const auto& cue:Stage.sounds)Music.Fire(cue.id,cue.pitch,cue.gain,cue.pan);
    Music.Step(r,d.Options,InFlight,false,flight::Dt,false);
}
