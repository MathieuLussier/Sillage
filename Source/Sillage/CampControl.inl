float sparTime=0;
void CampInput(float dt){
    auto& c=ui.lobby;
    c.campInput={};
    const int me=ui.page==Page::Lobby?c.seat:0;
    if(me>=0&&me<4&&!ui.practice)c.walkers[me].practice={};
    if(!ui.inCamp()||c.table||ui.showDifficulty){
        if(me>=0&&me<4)c.walkers[me].practice={};
        ui.practice.Reset();sparTime=0;return;
    }
    if(me<0||me>=4)return;
    auto& walker=c.walkers[me];
    if(!walker.placed)walker.move(me,{},0);
    const bool active=!QA&&FSlateApplication::Get().IsActive();
    if(ui.practice){
        auto& test=*ui.practice;
        flight::Input in;
        auto down=[&](FKey key){return ui.key==key||(active&&Controller->IsInputKeyDown(key));};
        in.cast=down(d.Options.key(sail::Power));
        in.skill=down(EKeys::LeftShift)||down(EKeys::RightShift);
        sparTime+=dt;
        if(in.cast||in.skill)sparTime=FMath::Max(sparTime,flight::Dt);
        while(sparTime>=flight::Dt){
            sparTime-=flight::Dt;
            if(in.cast||in.skill)ui.demoMode=0;
            flight::demonstrate(test,ui.demoMode,in);
            flight::spar(test,walker.p,haven::sites[haven::Dummy],in);
            walker.practice.record(test);
        }
        return;
    }
    if(active)c.campInput=Sample().move;
    if(haven::gap(c.campInput,{})>.001f){c.destination=-1;ui.demoMode=0;}
    if(c.destination>=0&&c.destination<haven::Total&&haven::nearby(walker.p)!=c.destination){
        auto dest=haven::sites[c.destination],p=walker.p;
        const float length=FMath::Max(.01f,FMath::Sqrt(haven::gap(dest,p)));
        flight::V v{(dest.x-p.x)/length,(dest.y-p.y)/length};
        // Route around the two freestanding props instead of pushing into them.
        for(int i=haven::Map;i<=haven::Dummy;++i)if(i!=c.destination){
            auto o=haven::sites[i];
            float along=(o.x-p.x)*v.x+(o.y-p.y)*v.y,side=(o.x-p.x)*v.y-(o.y-p.y)*v.x;
            const float radius=i==haven::Map?1.55f:1.02f;
            if(along>0&&along<length&&along<radius+1.f&&FMath::Abs(side)<radius){
                float lateral=(side<0?-1.f:1.f)*FMath::Clamp((radius-FMath::Abs(side))/.8f,.1f,1.f);
                v={.55f*v.x-lateral*v.y,.55f*v.y+lateral*v.x};
                break;
            }
        }
        c.campInput=v;
    }
    if(!Net.wire)walker.move(me,c.campInput,dt);
}
