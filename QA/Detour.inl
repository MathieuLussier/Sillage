// The optional pilot produces inputs outside Flight.cpp. Make its turns
// reproducible when the harness is built with the Shipping math options.
#if defined(_MSC_VER)
#pragma float_control(precise, on, push)
#endif
// Follow the geography from the starting bank. A personal reward on the far
// side of a chamber has to be reached, even by the second visitor.
static Input detour(const Run& h,int site,int frame,int seat){
    auto in=autopilot(h,seat);
    const V centre=land(h.act).sites[site].p;
    const float d2=len2(centre-h.p);
    V target=d2<sq(12.f)?centre:marchWaypoint(h.act,h.p,site);
    if(dungeon(h.act,site)&&hallStep(h.act,site)<2&&len2(chamber(h.act,site,0)-h.p)<sq(40.f))
        target=chamber(h.act,site,hallStep(h.act,site));
    const float phase=frame*Dt*1.32f+seat*1.57f;
    if((h.act.loot&(1<<site))!=0&&d2<sq(19.f))target=h.act.cache[site];
    else if(wideFen(h.act)&&galleryFight(h.act,site)&&hallStep(h.act,site)==2&&h.act.live[site]){
        // Follow the same guard bearings as the "Defeat the guards" task.
        // Waiting at the chest can leave a ranged guard out of hammer reach.
        float nearest=1.e9f;
        for(int j=0;j<h.nEnemies;++j){
            const auto& guard=h.enemies[j];
            if(h.act.origins[j]!=site||guard.hp<=0)continue;
            const float distance=len2(guard.p-h.p);
            if(distance<nearest){nearest=distance;target=guard.p;}
        }
    }
    else if(d2<sq(15.f)&&(h.act.started&(1<<site))&&!(h.act.done&(1<<site))){
        target=centre+angle(phase)*4.1f;
        if(h.act.progress[site]>=1&&in.hasTarget)target=in.target;
    }
    in.move=normal(target-h.p);
    if(d2<196||len2(target-h.p)<64)in.dash=false;
    return in;
}
#if defined(_MSC_VER)
#pragma float_control(pop)
#endif
