// Site actors all use the normal damage, threat, projectile and co-op systems.
// One finite reinforcement budget per pulse. No dormant enemies are erased.
static bool enlist(Run& r,int site,int type,V p,int elite=-1){
    const int at=r.nEnemies;
    r.waiting=1;
    spawn(r,type,p,elite);
    r.waiting=0;
    if(r.nEnemies==at)return false;
    Enemy& foe=r.enemies[at];
    r.act.origins[at]=uint8_t(site);
    if(site)++r.act.live[site];
    if(group)group->attacker[at]=group->igniter[at]=0;
    if(type>=15){
        foe.maxHp=foe.hp=foe.hp*(type>=20?2.25f:1.65f);
    }
    return true;
}
static bool nearMarch(const Run& r,V p,float radius){
    if(!group)return !r.dead&&len2(r.p-p)<=sq(radius);
    for(int i=0;i<4;++i)if(group->connected&(1<<i)){
        const auto& hero=i==group->current?r:group->heroes[i];
        if(!hero.dead&&len2(hero.p-p)<=sq(radius))return true;
    }
    return false;
}
static void collectMarch(Run& r){
    Act& a=r.act;
    // Relay and guardian rewards go to the whole party. Side paths reward exploration.
    for(int seat=0;seat<(group?4:1);++seat){
        auto& bag=group?group->heroes[seat].act:a;
        const auto& h=group&&seat!=group->current?group->heroes[seat]:r;
        for(int i=1;i<SiteCount;++i){
            const int bit=1<<i;
            if(!(a.loot&bit)||(bag.taken&bit))continue;
            if(i>4&&(h.dead||(group&&!(group->connected&(1<<seat)))||len2(h.p-a.cache[i])>6.25f))continue;
            bag.taken|=bit;
            if(!group)a.loot&=~bit;
            emit(r,Spark,a.cache[i],1.5f);
        }
    }
}
static void secureMarch(Run& r,int site,V point){
    auto& a=r.act;
    const int flag=1<<site;
    if(a.done&flag)return;
    a.done|=flag;a.progress[site]=1;
    a.cache[site]=constrainRoom(r,point,.6f);
    a.loot|=flag;
    emit(r,Secret,a.cache[site],2.4f);
    earn(r,site==4?24:site==6?3:8);
    if(site<4){
        r.wave=site+1;
        int old=group?group->current:0;
        for(int j=0;j<(group?4:1);++j){
            if(group)group->select(j);
            if(r.dead){r.dead=false;r.hp=r.maxHp*.4f;r.p=point;r.invuln=2;}
            else heal(r,16.f+5.f*r.meta[10]);
            if(r.perks[50])protect(r,float(r.rankValue(50)));
        }
        if(group)group->select(old);
    }
    if(site==4){
        r.route.completed=1;r.route.ending=1;
        r.nZones=r.nShots=0;
        emit(r,Storm,point,12);
    }else r.xp+=site==6?6.f:site>4?22.f:18.f;
    collectMarch(r);
}
static void marchPulse(Run& r,int site,int amount){
    const auto& place=SitesAct[site];
    static constexpr int types[]={0,1,2,4,5,0,3,9,12,8,10,13,14};
    float offset=random01(r)*Tau;
    for(int j=0;j<amount;++j){
        int type=types[toss(r,lower(13,5+2*r.wave))];
        V p=place.p+angle(offset+Tau*j/amount)*(place.radius-2);
        if(nearMarch(r,p,3))p=place.p+(place.p-p)*.9f;
        enlist(r,site,type,p,site>1&&j==0&&r.act.beat[site]%4==3?1+toss(r,6):-1);
    }
}
static void marchStep(Run& r){
    auto& a=r.act;
    r.waveTime+=Dt;
    decay(r.vault.fury);decay(r.vault.flare);
    collectMarch(r);
    // The road remains alive between objectives, with bounded traffic per group.
    const int players=group?group->count:1;
    if(decay(a.patrol)==0&&!(a.started&16)){
        a.patrol=6.5f;
        for(int j=0;j<(group?4:1)&&r.nEnemies<12+players*3;++j){
            if(group&&!(group->connected&(1<<j)))continue;
            const auto& hero=group&&j!=group->current?group->heroes[j]:r;
            if(hero.dead)continue;
            bool defending=false;
            for(int k=1;k<SiteCount;++k)if((a.started&~a.done&(1<<k))&&len2(hero.p-SitesAct[k].p)<196)defending=true;
            if(defending)continue;
            V p=constrainRoom(r,hero.p+randomPos(r,11),.6f);
            if(!nearMarch(r,p,5))enlist(r,0,toss(r,3),p);
        }
    }
    for(int i=1;i<SiteCount;++i){
        const int bit=1<<i;
        if(a.done&bit)continue;
        if(i>=2&&i<=4&&!(a.done&(bit>>1)))continue;
        V centre=SitesAct[i].p;
        bool close=nearMarch(r,centre,actRadius(i));
        if(a.progress[i]>=1&&!a.live[i]){secureMarch(r,i,centre);continue;}
        if(!close)continue;
        if(!(a.started&bit)){
            a.started|=bit;
            if(i<4||i==7){
                const int old=group?group->current:0;
                for(int seat=0;seat<(group?4:1);++seat){
                    if(group)group->select(seat);
                    if(!r.dead&&len2(r.p-centre)<=sq(SitesAct[i].radius)){
                        if(r.meta[8])r.invuln=higher(r.invuln,1.f);
                        if(r.meta[9])r.frenzy=higher(r.frenzy,3.f);
                    }
                }
                if(group)group->select(old);
                zone(r,Shrine,centre+V{2,3},1.2f,24);
                if(sharedForge(r,13))zone(r,Shrine,centre-V{2,3},1.2f,30);
            }
            if(i==6){secureMarch(r,i,centre);continue;}
            if(i==4||i==5||i==8){
                if(i==4)r.wave=5;
                V origin=centre+V{i==4?5.f:2.f,0};
                if(!enlist(r,i,i==4?20:i==5?16:18,origin)){
                    a.started&=~bit;continue;
                }
                emit(r,Pulse,origin,7);
                continue;
            }
        }
        if(i==4){
            if(decay(a.next[4])<=0){
                const bool furious=r.vault.awakened!=0;
                a.next[4]=furious?6.5f:9.f;
                V dir=angle(.45f*r.waveTime);
                for(int sign:{-1,1}){
                    V from=centre+side(dir)*(sign*4.f);
                    zone(r,Beam,from-dir*15,.85f,1.85f,20,from+dir*15);
                }
                if(furious)for(int j=0;j<6;++j)
                    zone(r,Blast,centre+rot(dir,j*Tau/6)*7,2.45f,2.35f+.18f*j,20);
            }
            continue;
        }
        if(i==5||i==8)continue;
        if(i==7&&decay(a.trap)==0){
            a.lane=(a.lane+1)%3;
            a.trap=3.6f;
            zone(r,Blast,cryptTrap(a.lane),3.5f,1.15f,10);
            if(a.progress[i]>.5f)zone(r,Blast,centre,2.6f,1.8f,10);
        }
        // Progress is retained when the party leaves to rescue a friend.
        const int beats=i==7?8:12+i;
        const float duration=i==7?50.f:76.f+6.f*i;
        if(a.progress[i]<1&&a.live[i]<18){
            if(a.beat[i]<beats&&a.progress[i]*beats>=a.beat[i]){
                // Telegraph the guardian's patterns on the road. The first
                // relay teaches positioning, the second lanes, the third timing.
                if(i==2&&a.beat[i]%3==1){
                    V dir=angle(Tau*a.beat[i]/beats);
                    for(int sign:{-1,1}){
                        V from=centre+side(dir)*(sign*3.2f);
                        zone(r,Beam,from-dir*11,.75f,1.75f,8,from+dir*11);
                    }
                }
                if(i==3&&a.beat[i]%3==2){
                    const float rotation=random01(r)*Tau;
                    for(int j=0;j<6;++j)zone(r,Blast,centre+angle(rotation+j*Tau/6)*5.f,2.f,1.3f+j*.14f,10);
                    zone(r,Blast,centre,2.6f,2.32f,10);
                }
                marchPulse(r,i,4+i%3+(players-1)/2);
                ++a.beat[i];
            }
            a.progress[i]=lower(1.f,a.progress[i]+Dt/duration);
        }
        if(a.progress[i]>=1&&!a.live[i])secureMarch(r,i,centre);
    }
}
