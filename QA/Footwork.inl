// The optional pilot produces inputs outside Flight.cpp. Make its turns
// reproducible when the harness is built with the Shipping math options.
#if defined(_MSC_VER)
#pragma float_control(precise, on, push)
#endif
// A second movement policy, for playtests only. At human-scale intervals,
// evaluate eight walking directions using current visible positions, missile
// velocities and active danger areas. No future states or RNG are read.
static V footwork(const Run& h,V route,V last){
    if(guardianShot(h)>=0||!h.nEnemies)return route;
    int site=1;
    while(site<4&&(h.act.done&(1<<site)))++site;
    const V focus=land(h.act).sites[site].p;
    const float centre=len2(h.p-focus);
    if(centre>sq(15.f))return route;
    const bool melee=attackProfile(h).arc.x>0;
    const float ideal=melee?attackProfile(h).arc.x*.78f:h.pilot==2?8.f:5.6f;
    const Enemy* prey=nullptr;
    float best=1.e10f;
    for(int i=0;i<h.nEnemies;++i){
        const auto& e=h.enemies[i];
        if(!targetable(h,e))continue;
        float d=len2(e.p-h.p);
        if(site<4&&h.act.progress[site]>=1&&h.act.origins[i]==site)d-=1000;
        if(e.type>=15)d*=.45f;
        if(d<best){best=d;prey=&e;}
    }
    if(!prey)return route;
    // Close the last few metres on a kiting archer. A hammer cannot
    // clear the objective by circling just beyond its striking distance.
    if(h.pilot==4&&site<4&&h.act.progress[site]>=1&&len2(prey->p-h.p)>sq(prey->r+2.9f)){
        const V pursue=normal(prey->p-h.p);
        if(len2(walkRoom(h,h.p,h.p+pursue,.4f)-h.p)>.6f)return pursue;
        return rot(pursue,(h.seconds/2)%2?1.18f:-1.18f);
    }
    float lowest=1.e10f;
    V choice=route;
    const float speed=stride(h);
    for(int k=-1;k<8;++k){
        const V dir=k==-1?route:angle(k*Tau/8);
        const V end=walkRoom(h,h.p,h.p+dir*(speed*.32f),.4f);
        const V halfway=h.p+(end-h.p)*.5f;
        const float gap=std::sqrt(len2(end-prey->p))-prey->r;
        const float edge=std::sqrt(len2(end-focus));
        float cost=1.7f*std::fabs(gap-ideal)+2.25f*higher(0.f,edge-(site==4?8.5f:4.8f));
        cost+=len2(end-h.p)<1?6:0;
        cost-=dot(last,dir)+dot(route,dir)*1.25f;
        if(edge>10&&site!=4)cost+=3*edge;
        if(h.pilot==4&&site<4&&h.act.progress[site]>=1)cost+=3*higher(0.f,gap-ideal);
        for(int i=0;i<h.nEnemies;++i){
            const Enemy& e=h.enemies[i];
            if(len2(h.p-e.p)>sq(11.f)||!targetable(h,e))continue;
            const bool charging=e.rush>0;
            const float cushion=e.r+(melee?1.f:2.1f);
            const float d2=charging?segment(end,e.p,e.p+e.dir*8):len2(end-e.p);
            if(d2<sq(cushion))cost+=9*(cushion-std::sqrt(d2));
            if(len2(halfway-e.p)<sq(e.r+.48f))cost+=5;
        }
        for(int i=0;i<h.nShots;++i){
            const auto& s=h.shots[i];
            if(!s.hostile||len2(h.p-s.p)>sq(14.f))continue;
            const V at=s.p-h.p;
            const float d=segment({},at,at+s.vel*.32f-(end-h.p));
            if(d<sq(s.r+.7f))cost+=15*(s.r+.7f-std::sqrt(d));
        }
        for(int i=0;i<h.nZones;++i){
            const auto& area=h.zones[i];
            if(area.kind==Shrine||area.kind==Sanctuary){
                if(h.hp<h.maxHp*.8f&&len2(h.p-area.a)<sq(5.f))cost+=2*std::sqrt(len2(end-area.a));
                continue;
            }
            if(area.kind==Vortex)continue;
            const V p=area.kind!=Drain&&area.time<.18f?halfway:end;
            const float d2=area.kind==Beam?segment(p,area.a,area.b):len2(p-area.a);
            const float range=dangerRadius(area)+.4f;
            if(d2<sq(range))cost+=(area.kind==Drain||area.time<.55f?18:7)*(range-std::sqrt(d2)+.25f);
        }
        if(cost<lowest){choice=dir;lowest=cost;}
    }
    return choice;
}
#if defined(_MSC_VER)
#pragma float_control(pop)
#endif
