// Included inside FSky. The normal game uses only the roster invalidation.
// Synthetic scenes never call Save(), grant loot or open a party transport.
bool motionStudy=false,motionPerf=false,motionTrace=false,motionProfile=false;
bool motionTiming=false,motionCapture=false;
bool motionBatch=false;
bool motionHeroes=false;
bool motionContactTrial=false;
int motionCase=0,motionCrowd=0,motionQuality=2,motionMask=0,motionPlace=0;
int motionKills=0,motionFires=0,motionHits=0,motionCues=0;
int motionStackedHits=0,motionContacts=0,motionWrongHits=0;
double motionPrevious=0;
sillage::motion::Scene motionScene;
sillage::probe::Study motionProbe;
TMap<int,int> motionActions;
TSet<int> motionMuted;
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
    motionHeroes=motionBatch&&FParse::Param(cmd,TEXT("MotionHeroes"));
    motionContactTrial=motionStudy&&!motionPerf&&!motionBatch&&FParse::Param(cmd,TEXT("MotionContacts"));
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
    motionProbe.bends.Reset();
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
            if(motionPerf){
                FString sequence;
                for(const double value:values)sequence+=FString::Printf(TEXT(" %.4f"),value);
                Log(FString::Printf(TEXT("SAMPLES %s%s"),metric,*sequence));
            }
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
    if(study.skinHero>=0){
        const auto captured=FString::Printf(TEXT("motionBatch%02d.skin"),motionCase);
        Check(study.skin.Num()>0&&FFileHelper::SaveArrayToFile(study.skin,*(Book.Folder/captured)),
              TEXT("Motion skin rows"));
    }
    Log(FString::Printf(TEXT("MOTION trace=%d overflow=%d invalid=%d fires=%d hits=%d kills=%d voices=%d"),
        study.events.Num(),study.overflow,study.invalid,motionFires,motionHits,motionKills,motionCues));
    if(motionStudy){
        Check(!study.invalid&&!study.overflow,TEXT("Motion trace integrity"));
        if(motionScene.combat){
            Check(motionFires&&motionHits&&motionCues&&r.casts&&r.skill.uses,TEXT("Motion combat events"));
            if(motionStackedHits)Log(FString::Printf(TEXT("MOTION stacked contacts=%d"),motionStackedHits));
            Check(!motionStackedHits,TEXT("One active contact per victim"));
            Check(motionContacts>0,TEXT("Motion damage cues present"));
            Check(!motionWrongHits,TEXT("Contact origin, axis, target and lifetime"));
        }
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
    // Exclude nearby mushrooms from the diagnostic side view. The player
    // camera and the combat at this same site retain all foreground props.
    if(motionProbe.combatProfile)v.PerspectiveNearClipPlane=145.f;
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
    Stage.ResetEffects();Stage.wetPrints.Reset();Stage.marker=0;
    if(Stage.castRig)Stage.castRig->tracks.Reset();
    for(auto& item:Stage.bankLife)item.startled=-1;
    Stage.hostile={};Stage.allied={};
    Stage.Focus=FVector2D(r.p.x+.65f,r.p.y);
    Music.Voices.Reset();Music.Clatter=Music.Alert=0;
    for(auto& t:Music.Cool)t=0;
    motionProbe={};motionActions.Reset();
    if(motionHeroes&&FParse::Param(FCommandLine::Get(),TEXT("MotionSkinTrace"))&&
       !FParse::Param(FCommandLine::Get(),TEXT("LegacyMotion")))motionProbe.skinHero=motionCase;
    motionFires=motionHits=motionKills=motionCues=0;
    Log(FString::Printf(TEXT("MOTION case=%d seed=603711 quality=%d crowd=0 legacy=%d profile=mixed combat=%d capture=12"),
        motionCase,motionQuality,int(FParse::Param(FCommandLine::Get(),TEXT("LegacyMotion"))),
        int(motionCase<9&&FParse::Param(FCommandLine::Get(),TEXT("MotionCombat")))));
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
// -MotionStudy -MotionContacts: two seats, opposite impulses, one reused UID.
// Run through Burst and Frame, including the real bounded effect queue.
void ContactTrialInput(int k){
    using namespace flight;
    auto& c=ui.lobby;
    c.playing=true;c.mask=3;c.seat=0;
    r.p=motionScene.centre;
    for(int i=0;i<2;++i){
        c.party[i].pose=sail::Avatar::read(r,0,0);
        c.party[i].pose.p.y+=i?4.f:-4.f;
    }
    auto& e=r.enemies[0];
    sillage::motion::Unit(e,10,1);
    e.p={r.p.x,r.p.y+2};e.clock=2;e.age=5;
    r.nEnemies=1;r.nFx=0;
    if(!k){
        r.fx[r.nFx++]={Impact,e.p,{0,1},{0,1},25};
        r.fx[0].owner=0;
        // Burst is also used by tests without a world, meshes or a cast.
        auto bare=MakeUnique<FWindStage>();
        bare->BeginEffects(ui,r);
        bare->Burst(r.fx[0]);
        bare->Burst({Kill,e.p,{1,0},{1,deathMark(1,0)},e.r});
        Check(bare->streaks.Num()==2&&bare->streaks.Last().model==-1&&
            bare->streaks.Last().facing==180,TEXT("Contact without scene or previous facing"));
    }
    if(k==212||k==232||k==252){
        // Two steps before a single Frame: lethal hit on a removed victim,
        // reset of age, or the same victim viewed from the other seat.
        c.seat=k==252?1:0;
        if(k==212)r.nEnemies=0;
        Fx old(Critical,e.p,{0,1},{0,1},25);
        old.owner=0;
        r.nFx=1;r.fx[0]=old;
        Stage.BeginEffects(ui,r);
        Stage.Burst(old);
        r.nEnemies=1;
        if(k==232)e.age=0;
        r.fx[0]={Impact,e.p,{1,1},{0,-1},25};
        r.fx[0].owner=1;
        r.fx[0].family=MinionHit;
    }
    // Guest catch-up: A was drawn with two critical marks. The next visible
    // state C has the same ages and breeds, but a break was observed for UID 1.
    if(k>=270&&k<295){
        c.host=false;
        const int t=(k-270)%20;
        r.nEnemies=2;r.enemies[1]=e;
        r.enemies[1].uid=257;r.enemies[1].p.y-=4;
        if(t>=2)Swap(r.enemies[0],r.enemies[1]);
        if(!t||k==272)for(int i=0;i<2;++i){
            const auto& victim=r.enemies[i];
            auto& f=r.fx[r.nFx++];
            f={t?Impact:Critical,victim.p,{t?1.f:0.f,float(victim.uid)},{0,t?-1.f:1.f},25};
            f.owner=t?1:0;f.family=t?MinionHit:PhysicalHit;
        }
    }
    if(k<32||k>=192)return;
    const int test=(k-32)/20,t=(k-32)%20;
    if(t>=2){
        if(test==0||test==2)e.age=0;
        if(test==1||test==3)e.breed=3;
        if(test==4)e.type=2;
        if(test==5&&t==2)r.nEnemies=0;
    }
    auto strike=[&](bool ally){
        Fx f(ally?Impact:Critical,e.p,{ally?1.f:0.f,1},{0,ally?-1.f:1.f},25);
        f.owner=ally?1:0;f.family=ally?MinionHit:PhysicalHit;
        r.fx[r.nFx++]=f;
    };
    const int cap=motionQuality==0?66:motionQuality==1?122:190;
    auto saturate=[&](){
        // Higher rank than Impact. Keep the filler outside the camera.
        for(int i=0;i<cap;++i)r.fx[r.nFx++]={Heal,{300,300}};
    };
    if(test==6&&!t)saturate();
    if(!t)strike(false);
    if(test==7&&t==1)saturate();
    if((t==2&&test>=2&&test!=5)||(test==5&&t==3)||(test>=6&&t==9))strike(true);
}
void CheckContactTrial(int k){
    if(k==272||k==273||k==292||k==293){
        const bool quiet=k>=292;
        const auto* target=Stage.tracks.Find(1);
        const auto* neighbor=Stage.tracks.Find(257);
        const float age=(1+k%2)*flight::Dt;
        int targetMarks=0,neighborMarks=0;
        for(const auto& w:Stage.streaks){
            const int uid=sillage::contact::victim(w.fx);
            if(uid==257&&w.fx.c.y==1)++neighborMarks;
            if(uid==1&&w.fx.c.y==-1)++targetMarks;
        }
        Check(Stage.streaks.Num()==(quiet?1:2)&&neighborMarks==1&&targetMarks==int(!quiet)&&
            neighbor&&neighbor->response.axis.y==1&&motionProbe.bends.Contains(257)&&
            FMath::IsNearlyEqual(neighbor->response.age,age+2*flight::Dt)&&
            target&&motionProbe.bends.Contains(1)==!quiet&&
            (quiet?target->response.rank<0:target->response.axis.y==-1&&target->response.age==age),
            *FString::Printf(TEXT("Contact guest prior draw %d"),k));
    }
    if(k==212||k==232||k==252){
        const auto* pose=Stage.tracks.Find(1);
        Check(pose&&pose->response.uid==1&&pose->response.axis.y==-1&&
            pose->response.age==flight::Dt&&motionProbe.bends.Contains(1)&&
            Stage.streaks.Num()==1&&Stage.streaks[0].fx.c.y==-1,
            *FString::Printf(TEXT("Contact two steps before frame %d"),k));
    }
    if(!k){
        const auto* first=Stage.tracks.Find(1);
        Check(first&&first->response.uid==1&&motionProbe.bends.Contains(1)&&Stage.streaks.Num()==1,
            TEXT("Contact trial first frame"));
    }
    if(k<32||k>=192)return;
    const int test=(k-32)/20,t=(k-32)%20;
    if(t!=0&&t!=2&&!(t==1&&test==7)&&!(t==3&&test==5)&&!(test>=6&&(t==8||t==9)))return;
    const auto* pose=Stage.tracks.Find(1);
    int marks=0;
    float axis=0;
    for(const auto& w:Stage.streaks)if(sillage::contact::victim(w.fx)==1){++marks;axis=w.fx.c.y;}
    const auto body=pose?pose->response:sillage::contact::Response{};
    const bool full=test==6||(test==7&&t>=1);
    const bool gone=test==5&&t==2;
    const bool quiet=(test<2&&t==2)||gone||(test>=6&&t==8);
    const bool ally=(test>=2&&test<=5&&t>=2&&!gone)||(test>=6&&t==9);
    const float expected=ally?-1.f:1.f;
    const bool active=pose&&body.uid==1&&body.strength>0&&body.axis.y==expected&&
        FMath::IsNearlyEqual(body.age,(ally?1:t+1)*flight::Dt);
    const int cap=motionQuality==0?66:motionQuality==1?122:190;
    Log(FString::Printf(TEXT("CONTACT k=%d test=%d t=%d queue=%d marks=%d axis=%.0f body=%d y=%.0f age=%.5f strength=%.3f"),
        k,test,t,Stage.streaks.Num(),marks,axis,body.uid,body.axis.y,body.age,body.strength));
    const bool cue=(full||quiet)&&!gone?marks==0:marks==1&&axis==expected;
    Check(cue&&(quiet?!body.uid&&body.rank<0:active)&&motionProbe.bends.Contains(1)==!quiet&&
        (!gone||!pose)&&(!full||Stage.streaks.Num()==cap),
        *FString::Printf(TEXT("Contact trial %d at %d"),test,t));
}
void MotionFrame(){
    namespace m=sillage::motion;
    const int elapsed=frame-24;
    if(elapsed<0)return;
    const int k=motionBatch?elapsed%(m::Duration+1):elapsed;
    if(motionBatch)motionCase=elapsed/(m::Duration+1);
    const int batchCount=motionHeroes?9:int(m::Count);
    if(motionBatch&&motionCase>=batchCount)return;
    if(k==0){
        const bool combat=!motionPerf&&motionCase<9&&FParse::Param(FCommandLine::Get(),TEXT("MotionCombat"));
        motionScene.Begin(r,motionCase,combat,motionCrowd);
        motionProbe.combatProfile=combat&&motionProfile;
        if(combat&&r.pilot==5&&FParse::Param(FCommandLine::Get(),TEXT("MotionCarnage")))r.path=1;
        motionStackedHits=motionContacts=motionWrongHits=0;
        motionMuted.Reset();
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
            static_assert(FMovingCast::Total==49);
            int historicalRigs6=0,activeRigs6=0,unexpectedRigs6=0;
            if(Stage.castRig){
                for(int rigSlot6=0;rigSlot6<FMovingCast::Ensemble;++rigSlot6){
                    if(!Stage.castRig->models[rigSlot6].batch.Mesh)continue;
                    if(rigSlot6<FMovingCast::Guardians)++historicalRigs6;
                    else if(flight::chapterActive((rigSlot6-FMovingCast::Guardians)%flight::ChapterEntries))
                        ++activeRigs6;
                    else ++unexpectedRigs6;
                }
            }
            Log(FString::Printf(TEXT("MOTION_RIGS original=%d chapter=%d expected=%d unexpected=%d"),
                historicalRigs6,activeRigs6,3*flight::chapterStage(),unexpectedRigs6));
            Check(historicalRigs6==FMovingCast::Total,TEXT("Motion 49 rig banks available"));
            Check(activeRigs6==3*flight::chapterStage()&&!unexpectedRigs6,TEXT("Motion exact chapter rig set"));
        }
        if(motionBatch){
            FinishMotionStudy();
            Log(FString::Printf(TEXT("BATCH end=%d failed=%d"),motionCase,Ensures));
            if(motionCase+1<batchCount)return;
            motionTrace=false;
        }
        StopQA();return;
    }
    if(motionTrace)BeginMotionTrace(flight::Dt);
    motionProbe.section=motionScene.Tick(r,k);
    if(motionCase<9&&!motionScene.combat&&!motionPerf&&FParse::Param(FCommandLine::Get(),TEXT("MotionActions"))){
        // Separate posed fixture for the authored fall, rise and guard.
        // No damage or cast claim. The Combat fixture uses actual step().
        if(k>=129&&k<138)r.flash=(138-k)*flight::Dt;
        if(k==143)r.hp=0;
        if(k==176)r.hp=r.maxHp;
        if(k==181){r.nFx=0;--r.casts;}
        if(k==200){++r.casts;r.fx[r.nFx++]={flight::PowerCast,r.p,{}, {float(r.pilot+1),0},2};}
        if(r.pilot==5){
            r.power.ticks=k>=200&&k<320?uint16(319-k):0;
        }
        // Ramp the same layer used for a shield raised in combat.
        Stage.solo.balance.studyGuard=k<23?FMath::Max(0.f,1-FMath::Abs(k-12)/11.f):0.f;
    }
    if(motionContactTrial)ContactTrialInput(k);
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
    if(motionContactTrial&&k>=270&&k<295){
        sillage::contact::GuestContacts guest;
        guest.hasReplacements=guest.replaced[1]=k==272||k==292;
        BeginPartyEffects(r,r.nFx!=0,guest);
    }else Stage.BeginEffects(ui,r);
    for(int j=0;j<r.nFx;++j){Stage.Burst(r.fx[j]);Music.Effect(r.fx[j],r);}
    // Check admission before Frame advances the clock. A weaker repeat on
    // step nine must not prolong a response that expires during this draw.
    TMap<int,const flight::Enemy*> living;
    if(motionScene.combat){
        for(int i=0;i<r.nEnemies;++i){
            const auto& e=r.enemies[i];
            if(e.hp>0)living.Add(e.uid,&e);
        }
        for(int j=0;j<r.nFx;++j){
            const int uid=sillage::contact::victim(r.fx[j]);
            if(!uid||!living.Contains(uid))continue;
            const auto* target=Stage.tracks.Find(uid);
            if(!target||target->response.rank<0)++motionWrongHits;
        }
    }
    if(motionCapture&&k%2==0)Shot(*FString::Printf(TEXT("motion%04d"),k/2));
    if(motionBatch)MotionSheet(k);
    const double begin=motionPerf?FPlatformTime::Seconds():0;
    Stage.Frame(ui,r,d.Options,flight::Dt,16.f/9.f,InFlight);
    if(motionContactTrial)CheckContactTrial(k);
    if(motionScene.combat){
        TSet<int,DefaultKeyFuncs<int>,TInlineSetAllocator<16>> victims;
        for(const auto& wave:Stage.streaks){
            const auto& f=wave.fx;
            const int uid=sillage::contact::victim(f);
            if(!uid)continue;
            ++motionContacts;
            if(victims.Contains(uid))++motionStackedHits;
            victims.Add(uid);
            if(wave.t>=sillage::contact::Duration)++motionWrongHits;
            if(wave.t==flight::Dt){
                motionMuted.Remove(uid);
                // New marks must have a damage event in this exact step.
                bool found=false;
                for(int j=0;j<r.nFx&&!found;++j){
                    const auto& hit=r.fx[j];
                    found=sillage::contact::victim(hit)==uid&&hit.kind==f.kind&&hit.owner==f.owner&&
                        hit.p.x==f.p.x&&hit.p.y==f.p.y&&hit.c.x==f.c.x&&hit.c.y==f.c.y;
                }
                if(!found)++motionWrongHits;
            }
            const auto* enemy=living.FindRef(uid);
            if(!enemy)continue; // The last mark may outlive its victim.
            if(enemy->warn>0||enemy->rush>0)motionMuted.Add(uid);
            const auto* target=Stage.tracks.Find(uid);
            const bool expected=!motionMuted.Contains(uid);
            if(!target||motionProbe.bends.Contains(uid)!=expected){++motionWrongHits;continue;}
            const auto& body=target->response;
            if(expected?(body.uid!=uid||body.axis.x!=f.c.x||body.axis.y!=f.c.y||
                body.strength<=0||body.age!=wave.t):body.uid!=0)++motionWrongHits;
        }
    }
    if(motionPerf&&k>=60)SampleMotionStats(begin);
    for(const auto& cue:Stage.sounds){
        // Observe an enemy warning even if the mixer has no spare voice.
        // The trace stores the request, concurrent voices and cooldown.
        if(motionScene.combat&&cue.id>=FOrchestre::FoeWarn&&cue.id<FOrchestre::FoeFall)
            sillage::probe::Event(TEXT("warningRequest"),Music.Voices.Num(),cue.id,Music.Cool[118]);
        Music.Fire(cue.id,cue.pitch,cue.gain,cue.pan,cue.personal);
    }
    Music.Step(r,d.Options,InFlight,false,flight::Dt,false);
}
