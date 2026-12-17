// The guardian divides the floor. Hold the lit circles together or face a
// telegraphed cascade. A lone survivor can break either single seal.
void ritual(Run& r,Enemy& e){
    auto& m=r.ritual;
    if(e.uid!=m.uid)return;
    if(m.phase==0&&e.hp<=e.maxHp*.72f){
        m.phase=1;m.clock=10;
        m.a=angle(float(e.type-20)*1.21f)*6.3f;m.b=m.a*-1;
        e.rush=e.warn=0;e.vel={};
        emit(r,Alarm,e.p,5);
    }
    if(m.phase!=1)return;
    int living=0;m.occupied=0;
    for(int i=0;i<(group?4:1);++i){
        if(group&&!(group->connected&(1<<i)))continue;
        const auto& h=group&&i!=group->current?group->heroes[i]:r;
        if(h.dead)continue;
        ++living;
        if(len2(h.p-m.a)<sq(2.55f))m.occupied|=1;
        if(len2(h.p-m.b)<sq(2.55f))m.occupied|=2;
    }
    m.need=living>1?2:1;
    m.progress=bits(m.occupied)>=m.need?m.progress+Dt:higher(0.f,m.progress-Dt*2);
    if(m.progress>=1.25f){
        m.stun=5;m.phase=2;m.need=0;
        e.mark=5;emit(r,PowerWave,e.p,7);++r.drops;
    }else if(decay(m.clock)==0){
        m.phase=2;m.need=0;
        // Deny the centre and successive lanes. Rotated per guardian.
        zone(r,Blast,{},5,1.75f,e.type);
        for(int j=0;j<6;++j){
            auto dir=angle(float(e.type)+j*Tau/12);
            beam(r,dir*-20,dir,.88f,1.5f+j*.53f,e.type);
        }
        for(int j=0;j<4;++j)zone(r,Drain,rot(m.a,j*Tau/4),2.6f,6,e.type);
        emit(r,Alarm,e.p,7);
    }
}
