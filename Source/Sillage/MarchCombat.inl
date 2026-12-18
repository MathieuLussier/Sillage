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
        const float factor=type>=20?2.65f:type==15?1.08f:4.55f;
        // A first-wave detour should also live through one opening combo.
        const float floor=(site==5||site==8)?1480.f*groupHealth(group?group->count:1,true,type):0;
        foe.maxHp=foe.hp=higher(floor,foe.hp*factor);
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
        if(!h.dead&&(!group||(group->connected&(1<<seat))))for(int j=0;j<supplyCount(a);++j){
            const int key=1<<j;
            if(bag.beat[0]&key)continue;
            const V place=supplyAt(a,j);
            if(len2(h.p-place)>sq(1.65f))continue;
            if(group)group->select(seat);
            bag.beat[0]|=key;
            if(j%3==1)r.frenzy=higher(6.f,r.frenzy);
            else if(j%3==2||r.hp>=r.maxHp)protect(r,9);
            else heal(r,12);
            emit(r,Spark,place,1.65f);
            if(haunted(a,j)&&!(a.beat[8]&key)){
                a.beat[8]|=key;
                for(int sign:{-1,1}){
                    const V from=walkRoom(r,place,place+V{3.7f*sign,1.f},.4f);
                    if(enlist(r,0,sign<0?0:2,from))emit(r,BoneBurst,from,1.4f);
                }
            }
        }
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
    if(site<=3){a.next[site]=GateLift;emit(r,Pulse,point,6.f);}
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
    const auto& place=land(r.act).sites[site];
    // Rotating cohorts keep the dead recognisable, with one specialist per front.
    static constexpr int types[]={0,1,2,5,0,0,3,9,12,8,10,13,14};
    constexpr int captains[]={8,10,12,9,7,14};
    const int leader=captains[(r.act.plan+site*7+r.act.beat[site]/3)%6];
    float offset=random01(r)*Tau;
    for(int j=0;j<amount;++j){
        int type=types[toss(r,lower(13,5+2*r.wave))];
        V p=place.p+angle(offset+Tau*j/amount)*(place.radius-2);
        for(int retry=0;retry<6&&nearMarch(r,p,3.35f);++retry)
            p=place.p+rot(p-place.p,2.39f);
        if(site==3&&j%3==1)type=1;
        if(j==0&&r.act.beat[site]%3==1)type=leader;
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
            for(int k=1;k<SiteCount;++k)if((a.started&~a.done&(1<<k))&&len2(hero.p-land(r.act).sites[k].p)<196)defending=true;
            if(defending)continue;
            V p=walkRoom(r,hero.p,hero.p+randomPos(r,11),.6f);
            if(!nearMarch(r,p,5))enlist(r,0,toss(r,3),p);
        }
    }
    for(int i=1;i<SiteCount;++i){
        const int bit=1<<i;
        if(a.done&bit){if(i<4)decay(a.next[i]);continue;}
        if(i==4&&!gateOpen(a))continue;
        if(i>=2&&i<=4&&!(a.done&(bit>>1)))continue;
        V centre=land(r.act).sites[i].p;
        const int local=marchParty(r,centre,i==6?fenRadius(a,i):marchReach(i));
        const bool close=(a.started&bit)?local>0:nearMarch(r,centre,fenRadius(a,i));
        if(a.progress[i]>=1&&!a.live[i]){secureMarch(r,i,centre);continue;}
        if(!close)continue;
        if(!(a.started&bit)){
            a.started|=bit;
            if(i<4||i==7){
                const int old=group?group->current:0;
                for(int seat=0;seat<(group?4:1);++seat){
                    if(group)group->select(seat);
                    if(!r.dead&&len2(r.p-centre)<=sq(land(r.act).sites[i].radius)){
                        if(r.meta[8])r.invuln=higher(r.invuln,1.f);
                        if(r.meta[9])r.frenzy=higher(r.frenzy,3.f);
                    }
                }
                if(group)group->select(old);
                zone(r,Shrine,centre+V{2,3},1.2f,24);
                if(sharedForge(r,13)||(a.plan&&(a.plan>>5)%3==i-1))zone(r,Shrine,centre-V{2,3},1.2f,30);
            }
            if(i==6&&!drownedVault(a)){secureMarch(r,i,centre);continue;}
            if(i==4||i==5||i==8){
                if(i==4)r.wave=5;
                V origin=centre+V{i==4?5.f:2.f,0};
                if(!enlist(r,i,i==4?20:i==5?16:18,origin)){
                    a.started&=~bit;continue;
                }
                if(i==4){
                    a.next[4]=Entrance+5.8f;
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
                // Telegraph burial plots before raising a bounded retinue.
                // They are not guardians. Killing the king ends the encounter.
                if((a.beat[4]&1)==0){
                    for(int j=0;j<3;++j){
                        V grave=centre+angle(Tau*j/3)*8.6f;
                        zone(r,Blast,grave,1.85f,1.62f,20);
                    }
                    a.next[4]=1.72f;a.beat[4]=1;
                    continue;
                }
                a.beat[4]=0;
                for(int j=0;j<3&&r.nEnemies<10+players*3;++j){
                    V grave=centre+angle(Tau*j/3)*8.6f;
                    if(enlist(r,0,j==0?2:furious&&j==1?5:0,grave))emit(r,BoneBurst,grave,1.85f);
                }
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
        // Flooded Ossuary. Break the three locks in succession. Each chamber
        // is an open encounter so split parties never have to change scenes.
        if(i==6){
            if(a.live[i]||a.beat[i]>=3||decay(a.next[i])>0||r.nEnemies+6+local>=MaxEnemies)continue;
            const int lock=a.beat[i];
            const auto post=centre+angle(Tau*(lock+.25f)/3.f)*4.7f;
            if(!enlist(r,i,lock==0?5:lock==1?11:12,post))continue;
            for(int n=0;n<2+local;++n)enlist(r,i,n%2?2:0,centre+angle(1.2f*lock+Tau*n/(2+local))*6.2f);
            zone(r,Beam,post,.78f,1.65f,11,centre+(centre-post));
            ++a.beat[i];a.progress[i]=a.beat[i]/3.f;a.next[i]=.59f;
            continue;
        }
        if(i==7&&cryptKeeper(a)&&!a.beat[i]&&!a.live[i]&&a.progress[i]==0){
            if(!enlist(r,i,17,centre+V{4,0}))continue;
            emit(r,Pulse,centre,6);
        }
        if(i==7&&decay(a.trap)==0){
            a.lane=(a.lane+1)%3;
            a.trap=3.6f;
            zone(r,Blast,cryptTrap(r.act,a.lane),3.5f,1.15f,10);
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
