// Offscreen art review only. Keep the retail camera, stage, simulation and HUD.
void AmberStudy(){
    const bool amber=Stage.amberReady;
    auto take=[&](const TCHAR* label){
        Shot(*FString::Printf(TEXT("%s-%s"),amber?TEXT("amber"):TEXT("original"),label));
    };
    auto place=[&](float dx,float dy){
        r.shards.drop({r.p.x+dx,r.p.y+dy},1);
    };
    const bool film=FParse::Param(FCommandLine::Get(),TEXT("AmberFilm"));
    if(frame==25||frame==110||frame==190||frame==310||frame==354){
        const bool fight=frame==190;
        if(fight)Fight(6,false);
        else{
            flight::start(r,{},603711,6);
            flight::beginAct(r);
            r.act.patrol=60;
            if(frame==110)r.p=flight::chamber(r.act,7,2);
            else r.p=flight::land(r.act).sites[0].p;
            r.invuln=60;
        }
        Stage.ResetEffects();
        r.nZones=0;
        InFlight=true;ui.page=Page::Play;ui.quality=2;d.Options.shake=0;
        if(frame==310){
            for(int i=-3;i<=3;++i)for(int j=-5;j<=5;++j)
                if(i||j)place(i*3.35f,j*3.35f);
        }else if(frame==354)place(0,.9f);
        else{
            if(fight){
                place(2.6f,4.95f);place(-2.65f,-4.3f);
            }else if(frame==110){
                place(1.8f,3.2f);place(-1.3f,-3.9f);
            }else{
                place(-2.25f,3.05f);place(2.15f,-3.5f);
            }
            if(fight){
                auto& z=r.zones[r.nZones++];
                z={};z.kind=flight::Blast;z.a={r.p.x-2.8f,r.p.y+2.3f};z.r=1.55f;z.total=z.time=1.45f;
            }
        }
    }
    if(film&&frame>=26&&frame<306&&frame%2==0){
        Shot(*FString::Printf(TEXT("seq-%04d"),(frame-26)/2));
    }
    if(frame==59){
        Check(Stage.amberReady,TEXT("Raw amber meshes ready"));
        take(TEXT("day"));
    }
    if(frame==97)take(TEXT("turn"));
    if(frame==165)take(TEXT("crypt"));
    if(frame==223)take(TEXT("battle"));
    if(frame==245)take(TEXT("spell"));
    if(frame==269)take(TEXT("danger"));
    if(frame==335){
        Log(FString::Printf(TEXT("AMBER piles=%d"),r.shards.size));
        take(TEXT("field"));
    }
    if(frame==360){
        Check(r.coins==1&&!r.shards.size,TEXT("Personal shard pulled once"));
        take(TEXT("gain"));
    }
    if(frame==420)StopQA();
}
