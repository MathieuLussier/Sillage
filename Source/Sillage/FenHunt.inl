// All decisions are made at 60 Hz by the host. Locked tells are reconstructible
// from dir + clock (reach) + warn (remaining seconds). During a leap, rush is
// the remaining flight time. Neither changing seats nor latency re-aims a tell.
static bool pressureLane(const Run& r,const Enemy& attacker,V target){
    int active=0;
    const int seats=higher(1,marchParty(r,target,10));
    for(int i=0;i<r.nEnemies;++i){
        const auto& ally=r.enemies[i];
        if(ally.uid==attacker.uid||ally.hp<=0||len2(target-ally.p)>sq(14))continue;
        if(ally.warn>0||ally.rush>0)++active;
    }
    for(int i=0;i<r.nZones;++i){
        const auto& z=r.zones[i];
        if(z.kind==Shrine||z.kind==Sanctuary||z.kind==Vortex)continue;
        if((z.kind==Beam?segment(target,z.a,z.b):len2(target-z.a))<sq(z.r+1.4f))++active;
    }
    return active<1+seats;
}
// Prefer a separated hero only within the same clearing. A summoned companion
// may draw a lunge, without losing life or being removed from the owner's army.
static V stalkPrey(const Run& r,const Enemy& e){
    V target=r.p;
    float best=1.e9f;
    for(int i=0;i<(group?4:1);++i){
        if(group&&!(group->connected&(1<<i)))continue;
        const auto& h=group&&i!=group->current?group->heroes[i]:r;
        if(h.dead)continue;
        const float distance=len2(h.p-e.p);
        const float cost=distance+35.f*(marchParty(r,h.p,5.f)-1);
        if(distance<sq(11)&&cost<best&&!crossesWall(r.act,e.p,h.p,.4f)){target=h.p;best=cost;}
        for(const auto& m:h.skill.minions){
            if(m.life<=0)continue;
            const float lure=len2(m.p-e.p);
            if(lure<sq(7)&&lure*.38f<best&&!crossesWall(r.act,e.p,m.p,.4f)){
                target=m.p;best=lure*.38f;
            }
        }
    }
    return target;
}
static int guardPack(Run& r,const Enemy& caster,int limit,bool command){
    int guarded=0;
    for(int i=0;i<r.nEnemies&&guarded<limit;++i){
        auto& ally=r.enemies[i];
        if(ally.uid==caster.uid||ally.hp<=0||ally.type>=15||ally.ward||
           len2(ally.p-caster.p)>sq(6.f)||crossesWall(r.act,caster.p,ally.p,.16f))continue;
        ally.ward=command?96:156;
        if(command&&!ally.breed&&ally.warn==0&&ally.rush==0&&ally.clock>1.3f)
            ally.clock=.85f+.22f*guarded;
        emit(r,Chain,caster.p,0,ally.p);
        ++guarded;
    }
    return guarded;
}
static void fenBadge(Run& r,Enemy& e,float last){
    // Volatile detonates on death. Vampiric needs a connected melee hit.
    if(e.elite<2||e.elite>5)return;
    const float period=e.elite==5?2.85f:e.elite==4?5.75f:4.6f;
    if(int(last/period)==int(e.age/period)||e.warn>0||e.rush>0||len2(r.p-e.p)>sq(15))return;
    if(e.elite!=4&&!pressureLane(r,e,r.p))return;
    switch(e.elite){
    case 2:{
        const V across=side(normal(r.p-e.p));
        for(int sign:{-1,1}){
            const V root=r.p+across*(sign*2.65f);
            if(onTrail(r.act,root,.3f)&&!crossesWall(r.act,e.p,root,.3f))
                monsterZone(r,Mine,root,1.62f,1.42f,e.type);
        }
        break;
    }
    case 3:{
        const V across=side(normal(r.p-e.p));
        const V landing=r.p+across*(e.uid%2?3.f:-3.f);
        if(len2(landing-e.p)<sq(2)||len2(landing-e.p)>sq(12)||!onTrail(r.act,landing,.5f)||
           crossesWall(r.act,e.p,landing,.45f)||nearMarch(r,landing,1.8f))break;
        e.dir=normal(landing-e.p);e.warn=.92f;e.vel={};
        e.clock=std::sqrt(len2(landing-e.p));
        emit(r,Alarm,landing,e.r);
        break;
    }
    case 4:
        if(!guardPack(r,e,2,true))e.ward=90;
        break;
    case 5:
        monsterZone(r,Drain,e.p,1.65f,3.65f,e.type);
        break;
    }
}
static void fenSnap(Run& r,Enemy& e){
    const V end=e.p+e.dir*e.clock;
    const bool rope=e.breed==1;
    const int seat=group?group->current:0;
    if(rope){
        emit(r,Chain,e.p,0,end);
        for(int i=0;i<r.nEnemies;++i){
            auto& ally=r.enemies[i];
            if(ally.uid==e.uid||ally.hp<=0||ally.type>=15||segment(ally.p,e.p,end)>sq(ally.r+.25f))continue;
            // A well-aimed tripline tangles the rest of the pack.
            ally.chill=higher(ally.chill,1.45f);
            if(!ally.breed&&ally.rush>0){ally.rush=ally.warn=0;ally.clock=1.2f;}
        }
    }else emit(r,Pulse,end,2.2f);
    for(int i=0;i<(group?4:1);++i){
        if(group){
            if(!(group->connected&(1<<i)))continue;
            group->select(i);
        }
        if(!r.dead&&(rope?segment(r.p,e.p,end)<=sq(TrapCord):len2(r.p-end)<=sq(TrapFall))&&
           !crossesWall(r.act,e.p,r.p,.05f))hurt(r,rope?15.f:11.f,e.type,6,e.p-r.p,ordinaryMonster(0,e.type));
    }
    if(group)group->select(seat);
}
static void releaseHunt(Run& r,Enemy& e){
    const V end=e.p+e.dir*e.clock;
    count(e.action);
    float reload=2.6f;
    switch(e.breed){
    case 1:case 3:fenSnap(r,e);break;
    case 2:case 8:reload=e.breed==2?3.1f:2.24f;break;
    case 4:{
        // Two forks leave a broad lane between them. Invert on the next
        // footfall so standing still is a decision, not a permanent shelter.
        if(e.action%2){
            for(int sign:{-1,1}){
                const V root=end+side(e.dir)*(sign*2.95f);
                if(onTrail(r.act,root,.25f)&&!crossesWall(r.act,e.p,root,.2f))
                    monsterZone(r,Blast,root,1.84f,1.14f,e.type);
            }
        }else for(int n=-1;n<=1;++n){
            const V root=end+e.dir*(n*2.85f);
            if(onTrail(r.act,root,.25f)&&!crossesWall(r.act,e.p,root,.2f))
                monsterZone(r,Mine,root,1.65f,1.45f+.24f*n,e.type);
        }
        reload=2.27f;
        break;
    }
    case 5:
        if(!guardPack(r,e,2,false))salvo(r,e,3,7.f,.32f);
        reload=3.7f;break;
    case 6:
        if(e.ward&&guardPack(r,e,1,false))e.ward=0;
        else salvo(r,e,2,9.f,.15f);
        reload=2.24f;break;
    case 7:
        monsterZone(r,Drain,end,2.25f,4.4f,e.type);
        reload=3.42f;break;
    }
    e.clock=reload;
}
static void fenHunt(Run& r,Enemy& e,V d,float d2,float delta,float speed){
    if(e.warn>0){
        if(!decay(e.warn,delta))releaseHunt(r,e);
        return;
    }
    if(e.rush>0){
        e.p=e.p+e.dir*(lower(e.rush,delta)*rushSpeed(e.type,r.act.active));
        decay(e.rush,delta);
        return;
    }
    e.dir=d;
    V drift=enemyDrift(e,d,d2,d,true);
    if(decay(e.clock,delta)==0){
        V prey=e.breed==8?stalkPrey(r,e):r.p;
        const float limit=e.breed==3?7.25f:e.breed==7?10.25f:11.5f;
        const float range=std::sqrt(len2(prey-e.p));
        e.clock=.18f+.034f*(e.uid%5);
        if(range<=limit){
            const bool blocked=crossesWall(r.act,e.p,prey,.35f);
            if(blocked)drift=d*1.5f+side(d)*(e.uid%2?2.5f:-2.5f);
            else if((e.breed==5||e.breed==6||pressureLane(r,e,prey))&&
                    (e.breed!=3||e.mark==0)){
                static constexpr float tells[]={0,1.04f,.97f,.94f,.89f,1.23f,.84f,1.04f,.8f};
                e.dir=normal(prey-e.p,d);e.vel={};
                e.warn=tells[e.breed];
                e.clock=range;
                if(e.breed==1||e.breed==2||e.breed==8){
                    const float reach=lower(12.f,range+1.6f);
                    const V end=e.p+e.dir*reach;
                    if(onTrail(r.act,end,.4f)&&!crossesWall(r.act,e.p,end,.4f))e.clock=reach;
                }
                if(e.breed==2||e.breed==7||e.breed==8)e.rush=e.clock/rushSpeed(e.type,r.act.active);
                return;
            }
        }
    }
    e.p=e.p+(drift*speed+e.vel)*delta;
    e.vel=e.vel*.90f;
}
