// Shared objectives are sampled once per simulation tick, even in a party.
template<class Visit> void eachLiving(Run& r,Visit visit){
    for(int i=0;i<(group?4:1);++i){
        if(group&&!(group->connected&(1<<i)))continue;
        auto& h=group&&i!=group->current?group->heroes[i]:r;
        if(!h.dead)visit(h);
    }
}
void bankVault(Run& r){
    auto& v=r.vault;
    count(r.drops,v.stake);
    count(r.coins,6*v.stake);
    int earned=v.earned;v={};v.earned=earned;
    r.waveTime=1;r.nZones=r.nShots=0;
    emit(r,Secret,r.p,6);
}
void vaultStep(Run& r){
    auto& v=r.vault;
    bool seeking=false,leaving=false;
    int alive=0;
    v.occupied=0;
    eachLiving(r,[&](const Run& h){
        ++alive;
        for(int j=0;j<4;++j)if(len2(h.p-vaultPad(j))<sq(1.65f))v.occupied|=1<<j;
        if(len2(h.p-vaultChest(r))<sq(1.95f))seeking=true;
        if(len2(h.p-vaultGate(r))<sq(1.85f))leaving=true;
    });
    v.required=alive>1?2:1;
    if(!v.opened){
        v.search=seeking?v.search+Dt:0;
        if(v.search>=.6f){v.opened=1;++v.stake;emit(r,Secret,vaultChest(r),1);}
    }
    if(!v.cleared&&decay(v.trap)<=0){
        v.trap=5.2f-.56f*v.room;
        for(int j=0;j<3;++j)zone(r,Blast,vaultTrap(r,j),1.96f,1.35f,-1);
    }
    if(r.waiting||r.nEnemies)return;
    if(!v.cleared){
        r.nZones=r.nShots=0;v.cleared=1;v.stake+=v.room==3?3:v.room;
        r.event=-1;r.eventTime=0;
        emit(r,Spark,{},4);
    }
    v.quiet=lower(59.f,v.quiet+Dt);
    if(!v.solved){
        int correct=0;
        for(int j=0;j<4;++j)correct+=int(vaultMatch(r,j)&&(v.occupied&(1<<j)));
        v.hold=correct>=v.required?v.hold+Dt:higher(0.f,v.hold-2*Dt);
        if(v.hold>=1.f){
            v.solved=1;v.hold=1;emit(r,PowerWave,vaultGate(r),4);
        }
    }else{
        v.gate=leaving?v.gate+Dt:0;
        if(v.gate>=.55f){
            if(v.room==3)bankVault(r);
            else r.route.choosing=1;
        }
    }
}
void throneStep(Run& r){
    auto& v=r.vault;
    for(int j=0;j<4;++j)if(!(v.broken&(1<<j))){
        V pos=pillar(j);bool shattered=false;
        eachLiving(r,[&](const Run& h){if(h.dashTime>0&&len2(h.p-pos)<sq(1.8f))shattered=true;});
        for(int k=0;k<r.nEnemies;++k){
            auto& e=r.enemies[k];
            if(e.type>=20&&e.rush>0&&len2(e.p-pos)<sq(e.r+1.1f))shattered=true;
        }
        if(!shattered)continue;
        v.broken|=1<<j;emit(r,PowerWave,pos,4);emit(r,Spark,pos,3);
        eachLiving(r,[](Run& h){protect(h,8);});
        for(int k=0;k<r.nEnemies;++k){
            auto& e=r.enemies[k];
            if(e.type>=20)e.mark=higher(e.mark,2.5f);
        }
    }
    if(!v.awakened||decay(v.fury)>0)return;
    for(int k=0;k<r.nEnemies;++k){
        auto& e=r.enemies[k];
        if(e.type<20||e.hp<=0)continue;
        v.fury=6.5f;
        int realm=e.type-20;
        if(realm==0)eachLiving(r,[&](const Run& h){zone(r,Blast,h.p,3.4f,1.45f,e.type);});
        if(realm==1)for(int i=-2;i<=2;++i)beam(r,{-19.f,i*5.f},{1,0},.94f,1.2f+.25f*(i+2),e.type);
        if(realm==2)for(int i=0;i<6;++i)zone(r,Vortex,angle(i*Tau/6)*8.f,2.7f,3.5f,e.type);
        if(realm==3)for(int i=0;i<5;++i)zone(r,Mine,e.p+angle(i*Tau/5)*5,3.f,1.5f+.3f*i,e.type);
        if(realm==4)for(int i=0;i<4;++i){
            V ray=angle(i*Tau/8+r.waveTime*.5f);
            beam(r,ray*-20.f,ray,1.1f,1.65f,e.type);
        }
        break;
    }
}
