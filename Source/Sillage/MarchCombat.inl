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
        // Signature first. Give co-op bursts room to land without a health gate.
        foe.clock=type==20?1.05f:.56f;
        const float factor=type>=20?2.25f:type==15?1.08f:2.2f;
        foe.maxHp=foe.hp=foe.hp*factor;
    }else if(site==2&&type==11){
        foe.age=3;foe.r=.89f;
        foe.maxHp=foe.hp=foe.hp*3.6f;
    }
    return true;
}
static int marchParty(const Run& r,V p,float radius){
    if(!group)return !r.dead&&len2(r.p-p)<=sq(radius);
    int nearby=0;
    for(int i=0;i<4;++i)if(group->connected&(1<<i)){
        const auto& hero=i==group->current?r:group->heroes[i];
        if(!hero.dead&&len2(hero.p-p)<=sq(radius))++nearby;
    }
    return nearby;
}
static bool nearMarch(const Run& r,V p,float radius){
    return marchParty(r,p,radius)!=0;
}
static void collectMarch(Run& r){
    Act& a=r.act;
    const int initialSeat=group?group->current:0;
    // Relay and guardian rewards go to the whole party. Side paths reward exploration.
    for(int seat=0;seat<(group?4:1);++seat){
        auto& bag=group?group->heroes[seat].act:a;
        const auto& h=group&&seat!=group->current?group->heroes[seat]:r;
        for(int i=1;i<SiteCount;++i){
            const int bit=1<<i;
            if(!(a.loot&bit)||(bag.taken&bit))continue;
            if(i>4&&(h.dead||(group&&!(group->connected&(1<<seat)))||len2(h.p-a.cache[i])>6.25f))continue;
            bag.taken|=bit;
            if(i>4){
                if(group)group->select(seat);
                if(i==6)protect(r,22); // A cache can rescue a fragile run.
                if(i==7)heal(r,24);
                if(i==5||i==8)r.frenzy=higher(r.frenzy,14.f);
            }
            if(!group)a.loot&=~bit;
            emit(r,Spark,a.cache[i],1.5f);
        }
    }
    if(group&&group->current!=initialSeat)group->select(initialSeat);
}
static void secureMarch(Run& r,int site,V point){
    auto& a=r.act;
    const int flag=1<<site;
    if(a.done&flag)return;
    a.done|=flag;a.progress[site]=1;
    a.cache[site]=constrainRoom(r,point,.6f);
    a.loot|=flag;
    emit(r,Secret,a.cache[site],2.4f);
    if(site<=3){a.next[site]=1.35f;emit(r,Pulse,point,6.f);}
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
        for(int retry=0;retry<6&&nearMarch(r,p,3.35f);++retry)
            p=place.p+rot(p-place.p,2.39f);
        if(site==3&&j%3==1)type=1;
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
        a.patrol=players>1?3.75f:5.5f;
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
        if(a.done&bit){if(i<4)decay(a.next[i]);continue;}
        if(i>=2&&i<=4&&!(a.done&(bit>>1)))continue;
        V centre=SitesAct[i].p;
        const int local=marchParty(r,centre,marchReach(i));
        const bool close=(a.started&bit)?local>0:nearMarch(r,centre,actRadius(i));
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
                if(i==4){
                    // Crossed lanes lock on the approach immediately. The hero
                    // keeps control and can damage the guardian throughout.
                    a.next[4]=5.8f;
                    const V axis=normal(centre-origin);
                    for(int j:{-1,1}){
                        const V d=rot(axis,.29f*j);
                        zone(r,Beam,centre-d*15,.88f,1.85f,20,centre+d*15);
                    }
                    zone(r,Blast,origin,4.8f,2.32f,20);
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
        // A fixed number of assaults, accelerated on a clean sweep. Only
        // the crypt asks a hero to stand inside a ring, for twelve seconds.
        const int beats=marchPacks(i);
        const int allies=higher(0,local-1);
        const int pack=(i==1?5:i==2?6:i==3?5:4)+2*allies+(allies>0?1:0)
            -(players==1&&i>=2?1:0);
        const int liveCap=14+6*allies;
        const bool crypt=i==7;
        if(crypt)a.progress[i]=lower(a.beat[i]<beats?.999f:1.f,a.progress[i]+Dt/12.f);
        const bool due=crypt?a.progress[i]*beats>=a.beat[i]:
            decay(a.next[i])==0||(!a.live[i]&&a.next[i]<(players==1?3.6f:3.25f));
        const bool leader=(i==2||i==3)&&a.beat[i]%6==0;
        if(a.beat[i]<beats&&due&&a.live[i]+pack<=liveCap&&
           r.nEnemies+pack+int(leader)<=MaxEnemies-2){
            if(leader){
                // Each gate has one keeper. A living keeper bars the next gate.
                bool blocked=false;
                for(int j=0;j<r.nEnemies;++j)
                    if(a.origins[j]==i&&watchLeader(i,r.enemies[j].type))blocked=true;
                if(blocked)continue;
                const V post=centre+angle(Tau*(a.beat[i]/6)/3.f)*6.f;
                enlist(r,i,i==2?11:15,nearMarch(r,post,3)?centre+(centre-post):post);
            }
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
            marchPulse(r,i,pack);
            ++a.beat[i];
            if(!crypt){
                a.progress[i]=float(a.beat[i])/beats;
                // Short supply windows between assaults, never after the last kill.
                a.next[i]=(players==1?6.05f:5.35f)+(a.beat[i]%6==0?1.25f:0.f);
                if(a.beat[i]%6==0&&players==1)protect(r,12);
            }
        }
        if(a.progress[i]>=1&&!a.live[i])secureMarch(r,i,centre);
    }
}
