// Isolated UI walk-through, compiled into the same package as the QA peers.
// Explicit scene setup here is for layout checks. Full unmodified traversal
// and reward assertions live in QA/FirstAct.cpp.
void ActTour(){
    if(frame==3){
        d.Active=d.otherActive=0;d.Profile.pilots=511;
        ui.page=Page::Home;ui.suspended=false;ui.campaign=true;
        ui.seed=603711;
    }
    if(frame==14)Shot(TEXT("home"));
    if(frame==20){ui.index=1;Handle(Action::PlaySolo);}
    if(frame==26){ui.pilot=5;Handle(Action::Start);}
    if(frame==37){
        Check(r.act.active&&d.Active&&flight::valid(r),TEXT("Act I start from menu"));
        Shot(TEXT("arrival"));
    }
    if(frame==45){
        Handle(Action::Suspend);
        auto backup=MakeUnique<FLedger>();
        Check(backup->Open(true)&&backup->Data.Active&&backup->Data.Run.seed==r.seed&&
            backup->Data.Run.act.active,TEXT("Act I isolated save and reload"));
        Handle(Action::Resume);
        r.p=flight::SitesAct[1].p;
    }
    if(frame==62)Shot(TEXT("relay"));
    if(frame==71)r.xp=r.need;
    if(frame==84){
        Check(ui.page==Page::Draft,TEXT("Act I upgrade"));
        Shot(TEXT("choices"));
    }
    if(frame==93){ui.index=0;Handle(Action::Choose);r.xp=r.need;}
    if(frame==106)Shot(TEXT("passives"));
    if(frame==116){ui.index=0;Handle(Action::Choose);r.p=flight::SitesAct[7].p;}
    if(frame==139)Shot(TEXT("crypt"));
    if(frame==150){
        flight::start(r,d.Profile,91321,5);flight::beginAct(r);
        r.act.started=r.act.done=r.act.taken=494;
        r.p=flight::SitesAct[4].p;
    }
    if(frame==170){
        Check(flight::valid(r)&&r.act.live[4]==1,TEXT("Act I guardian"));
        Shot(TEXT("guardian"));
    }
    if(frame==178)for(int i=0;i<r.nEnemies;++i)r.enemies[i].hp=0;
    if(frame==186){
        Check(ui.page==Page::Results&&r.act.won()&&!d.Active&&d.soloGranted==510,TEXT("Act I sealed the four rewards"));
        int coins=d.Profile.coins;
        Grant(r,0,d.soloGranted);
        Check(d.Profile.coins==coins,TEXT("Act I receipt is idempotent"));
        Shot(TEXT("results"));
    }
    if(frame==195)StopQA();
}
