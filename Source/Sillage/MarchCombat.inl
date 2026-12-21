// Site actors all use the normal damage, threat, projectile and co-op systems.
// One finite reinforcement budget per pulse. No dormant enemies are erased.
static int marchParty(const Run& r,V p,float radius);
#include "FenPack.inl"
// A split group can be fighting two encounters on opposite banks. Rescale each
// front independently, using a stable base per site (never the current wave of
// another player). Keep the fraction already paid when someone joins or leaves.
static float frontHealth(int site,int type,int elite,int players){
    const int depth=site<=3?site:site==4?5:site==5?1:site==8?4:2;
    float life=enemyLife(type,depth);
    if(type==20)life=players==1?7170.f:8980.f;
    else if(type==18)life=4140.f;
    else if(type==17)life=1640.f;
    else if(type==16)life=1920.f;
    else if(type==15)life=815.f;
    else if(site==2&&type==11)life=740.f;
    else{
        if(elite>=0)life*=3.16f;
        if(type==7||type==10||type==11||type==14)life*=1.24f;
    }
    return life*groupHealth(players,true,type);
}
// Before the arena opens the guards belong to its two linked chambers.
// Leash to the gallery, not the far end of the dungeon. A retreat must not
// teleport a guard out of view or turn a side route into a global chase.
static bool galleryFight(const Act& a,int site){
    return dungeon(a,site)&&!(a.started&(1<<site));
}
static ActSite frontArena(const Act& a,int site){
    if(galleryFight(a,site))return {chamber(a,site,1),wideFen(a)?27.f:20.f};
    return land(a).sites[site];
}
static int frontSeats(const Run& r,int site){
    const auto arena=frontArena(r.act,site);
    return higher(1,marchParty(r,arena.p,arena.radius+9.f));
}
static float keeperLife(const Act& a,int type){
    if(!wideFen(a))return 1.f;
    if(windingFen(a)){
        if(type==20)return 1.13f;
        if(type==11||type==15)return 1.32f;
    }
    return type==16?1.15f:type==17?1.51f:type==18?1.10f:1.f;
}
// Health belongs to the local front. Recompute from the same inputs when
// a second party arrives, leaves or resumes, retaining damage as a ratio.
static float frontCapacity(const Act& a,int site,int type,int elite,int seats){
    float base=frontHealth(site,type,elite,seats)*(wildFen(a)?FenLife:1.f)*keeperLife(a,type)*monsterLifeScale(site,type);
    if(!braidedFen(a))return base;
    if(site==6&&twinsDen(a)&&(type==16||type==17))
        base=frontHealth(4,20,-1,seats)*FenLife*keeperLife(a,20)*(type==17?.68f:.64f);
    if(type>=15||(site==2&&type==11)){
        // groupHealth already scales the guardian faster than linearly.
        // Avoid multiplying a large party's last stand into a damage sponge.
        constexpr float scale[]={1.f,1.22f,1.35f,1.47f,1.55f};
        base*=scale[seats];
    }
    return base;
}
// Changes are incremental, authoritative and bounded, never raw client values.
// 1 host lock/unlock, 2 defaults, 3..12 +/- per slider.
bool applyTrial(Run& r,int actor,int action){
    auto& t=r.survey;
    if(!r.act.active||r.act.won()||actor<0||actor>=4||action<1||action>12)return false;
    if(action==1){
        if(actor)return false;
        t.enabled^=1;
    }else if(!t.enabled)return false;
    const auto prior=t;
    if(action==2||(action==1&&!t.enabled))for(int k=0;k<5;++k)t.factor[k]=uint16_t(defaultFactor(r.act,k));
    if(action>=3){
        auto& f=t.factor[(action-3)/2];
        const int next=int(f)+((action&1)?-10:10);
        if(next<50||next>250)return false;
        f=uint16_t(next);
    }
    for(int j=0;j<r.nEnemies;++j){
        auto& e=r.enemies[j];
        const int key=e.type>=15;
        if(t.factor[key]!=prior.factor[key]){
            const float ratio=float(t.factor[key])/prior.factor[key];
            e.maxHp*=ratio;e.hp*=ratio;
        }
    }
    ++t.revision;t.actor=uint8_t(actor);return true;
}
static void resizeFronts(Run& r){
    if(!group)return;
    int seats[SiteCount]{};
    for(int j=0;j<r.nEnemies;++j){
        const int site=r.act.origins[j];
        if(!site)continue;
        if(!seats[site])seats[site]=frontSeats(r,site);
        auto& foe=r.enemies[j];
        const float capacity=frontCapacity(r.act,site,foe.type,foe.elite,seats[site])*packLife(foe)*r.survey.scale(foe.type>=15)*levelLife(r,foe.type,r.level);
        if(foe.maxHp==capacity||foe.maxHp<=0)continue;
        foe.hp=lower(capacity,foe.hp/foe.maxHp*capacity);
        foe.maxHp=capacity;
    }
}
static bool enlist(Run& r,int site,int type,V p,int elite=-1,bool nativeRank=false){
    const int at=r.nEnemies;
    r.waiting=1;
    spawn(r,type,p,elite);
    r.waiting=0;
    if(r.nEnemies==at)return false;
    Enemy& foe=r.enemies[at];
    r.act.origins[at]=uint8_t(site);
    if(site){
        ++r.act.live[site];
        foe.maxHp=foe.hp=frontCapacity(r.act,site,type,elite,frontSeats(r,site))*r.survey.scale(type>=15)*levelLife(r,type,r.level);
    }else if(group){
        // Short-lived patrols and summons only sample their own party at spawn.
        const int seats=higher(1,marchParty(r,foe.p,18));
        foe.maxHp=foe.hp=foe.hp*groupHealth(seats,true,type)/groupHealth(group->count,true,type);
    }
    if(group)group->attacker[at]=group->igniter[at]=0;
    if(type>=15){
        // Signature first. Give co-op bursts room to land without a health gate.
        foe.clock=type==20?2.48f:.48f;
    }else if(site==2&&type==11){
        foe.age=3;foe.r=.89f;foe.clock=.46f;
        foe.action=r.act.beat[site]/6;
        emit(r,Alarm,p,foe.r);
    }
    if(nativeRank&&type==4&&elite<0&&chapter_play::territory(r)>=0){
        foe.arcRole=1;foe.r=.52f;
    }else if(site==5&&type==16&&chapter_play::territory(r)>=0)foe.arcRole=2;
    else if(wideFen(r.act))initiatePack(r,site,foe);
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
            if(glade(a,j))emit(r,Secret,place,11.f);
            else emit(r,Spark,place,1.65f);
            if(braidedFen(a)&&glade(a,j)){
                protect(r,18);r.dashCD=r.skill.cooldown=0;
            }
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
            earnDiscovery(bag,siteDiscovery(a,i));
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
    if(dungeon(a,site)||site==5||site==8||(site==6&&twinsDen(a))){
        if(!(a.started&flag)||a.live[site]||a.progress[site]<1)return;
        if(dungeon(a,site)&&(hallStep(a,site)!=2||a.beat[site]<(site==6?3:sealPacks(a))))return;
        for(int j=0;j<r.nEnemies;++j)
            if(a.origins[j]==site&&r.enemies[j].hp>0)return;
        if(site==5||site==8)point=a.cache[site];
    }
    a.done|=flag;a.progress[site]=1;
    if(dungeon(a,site)){
        // A reward alcove against the far wall, never auto-looted in the seal.
        point=chamber(a,site,2);
        point.y+=point.y<0?-9.15f:9.15f;
        if(braidedFen(a)){
            emit(r,Pulse,chamber(a,site,2),8);
            for(int j=0;j<2;++j)emit(r,Secret,chamber(a,site,j),3);
            a.next[site]=5;
        }
    }else if(site==6&&twinsDen(a)){
        point=land(a).sites[site].p;
        emit(r,Pulse,point,10);
    }
    a.cache[site]=constrainRoom(r,point,.6f);
    a.loot|=flag;
    emit(r,Secret,a.cache[site],2.4f);
    if(site<=3){a.next[site]=GateLift;emit(r,Pulse,point,6.f);}
    earn(r,site==4?24:site==6?3:8);
    if(site<4){
        r.wave=windingFen(a)?1+int(bool(a.done&2))+int(bool(a.done&4))+int(bool(a.done&8)):site+1;
        int old=group?group->current:0;
        for(int j=0;j<(group?4:1);++j){
            if(group)group->select(j);
            if(r.dead){r.dead=false;r.hp=r.maxHp*.4f;r.p=point;r.invuln=2;emit(r,Heal,r.p,r.hp,{},{0,-11});}
            else{
                heal(r,(wildFen(a)?24.f:16.f)+5.f*r.meta[10]);
                if(wildFen(a)){
                    if((!group||group->count==1)&&site==3)heal(r,r.maxHp);
                    protect(r,group&&group->count>1?12.f:20.f*site);
                }
            }
            if(wideFen(a)){
                if(forged(r.meta,0)>=3)protect(r,6);
                if(forged(r.meta,2)>=3)decay(r.skill.cooldown,3);
                if(forged(r.meta,3)>=3)decay(r.power.cooldown,4);
            }
            if(r.perks[50])protect(r,float(r.rankValue(50)));
        }
        if(group)group->select(old);
    }
    if(site==4){
        if(!r.campaign.chapter){r.route.completed=1;r.route.ending=1;}
        r.nZones=r.nShots=0;
        emit(r,Storm,point,12);
    }else r.xp+=objectiveXP(a,site);
    collectMarch(r);
}
static void legacyPulse(Run& r,int site,int amount){
    const auto& place=land(r.act).sites[site];
    // A different formation and read on each front. The first watch teaches
    // side-stepping a charge, the crossing opens ranged lanes and the siege
    // alternates flankers with a shield wall. A seed changes the starting hand.
    static constexpr int ranks[][6]={
        {0,0,2,0,0,2},{5,0,0,2,0,0},{1,0,2,0,1,0},
        {2,0,0,9,0,0},{5,3,0,2,10,0},{9,0,0,2,3,0},
        {1,0,2,0,5,0},{5,0,9,0,5,0},{4,0,1,0,4,2},
        {3,0,6,2,6,0},{6,0,3,0,5,0},{0,6,2,0,6,0}
    };
    const int turn=r.act.beat[site];
    const int formation=(r.act.plan+turn+turn/4)%3;
    const auto& rank=ranks[(site==7?9:3*(site-1))+formation];
    constexpr int captains[]={8,10,12,9,7,14,13};
    const int leader=captains[(r.act.plan+site*5+r.act.beat[site]/3)%7];
    float offset=random01(r)*Tau;
    for(int j=0;j<amount;++j){
        // The second line presses in on foot. Extra archers would fill all
        // escape lanes when four heroes hold the relay together.
        int type=wildFen(r.act)&&j>=6?(j%3?0:6):rank[j%6];
        const float span=formation==0?Tau*j/amount:formation==1?.27f*(j-.5f*amount):Tau*.5f*(j%2)+.28f*(j/2);
        V p=place.p+angle(offset+span)*(lower(12.f,place.radius-2));
        for(int retry=0;retry<6&&nearMarch(r,p,3.35f);++retry)
            p=place.p+rot(p-place.p,2.39f);
        if(j==0&&r.act.beat[site]%3==1)type=leader;
        const int badge=wideFen(r.act)?packBadge(r.act,site,j):
            site>1&&j==0&&r.act.beat[site]%4==3?1+toss(r,6):-1;
        if(wideFen(r.act)&&(badge==1||badge==3))type=badge==1?4:5;
        enlist(r,site,type,p,badge);
    }
}
#include "Tactics.inl"
#include "Encounters.inl"
// Keep the original triggers. F8 patrol size only affects road patrols.
// Extra bodies come from deeper ranks, leaving the entrance open.
static int hallSize(const Act& a,int count){
    return expedition(a)?(count*11+2)/4:count;
}
static bool clearArrival(const Run& r,V p,float radius){
    if(nearMarch(r,p,radius)||!onTrail(r.act,p,.78f))return false;
    for(int j=0;j<r.nEnemies;++j)
        if(r.enemies[j].hp>0&&len2(r.enemies[j].p-p)<sq(r.enemies[j].r+.78f))return false;
    return true;
}
static void hallRank(Run& r,int site,int depth,V key,V forward,int count){
    const auto& a=r.act;
    const int family=hallFamily(a,site);
    int placed=0;
    // Alternate columns across the approach. Extra rows allow for
    // bends, occupied tiles and a player who went ahead of the party.
    for(int n=0;n<72&&placed<count;++n){
        const int col=n%5;
        const float sideStep=(col%2?1.f:-1.f)*((col+1)/2)*1.62f;
        const float along=n<30?6.5f+1.65f*(n/5):4.8f+1.45f*((n-30)/5);
        const V p=key+forward*along+side(forward)*(sideStep+(n>=30?.81f:0.f));
        if(!clearArrival(r,p,3.f)||crossesWall(a,key,p,.48f))continue;
        const int type=placed<5?hallGuard(family,placed,depth):placed%3?0:6;
        const bool nativeRank=site==7&&placed==2&&chapter_play::territory(r)>=0;
        if(!enlist(r,site,nativeRank?4:type,p,-1,nativeRank))break;
        r.enemies[r.nEnemies-1].clock+=.18f*(placed/4);
        ++placed;
    }
}
// Timers next[5] and next[8] are owned by side quests. While the leader
// lives, the unused drop point holds its countdown. Death replaces it
// with the real drop point. Remaining guards must die to unlock that chest.
static void reinforceHunt(Run& r,int site,V centre,int seats){
    auto& a=r.act;
    if(!expedition(a)||a.progress[site]>=1||!seats)return;
    auto& timer=a.cache[site].x;
    if(site==8&&chapter_play::territory(r)>=0){
        // The second component is unused until the real drop is written.
        // Both clocks stop outside the encounter and after the leader falls.
        auto& signal=a.cache[site].y;
        if(decay(signal)==0){
            const float wait=chapter_play::mechanism(r,true,centre,angle(.43f*a.plan));
            signal=wait>0?wait:.5f;
        }
    }
    if(decay(timer)>0)return;
    const int type=site==5?16:18;
    bool leader=false;
    for(int j=0;j<r.nEnemies;++j)
        if(a.origins[j]==site&&r.enemies[j].type==type&&r.enemies[j].hp>0){leader=true;break;}
    if(!leader)return;
    const int cap=6+3*seats;
    const int count=lower(3+seats,cap-a.live[site]+1);
    int placed=0;
    for(int j=0;j<24&&placed<count&&r.nEnemies<MaxEnemies-2;++j){
        const V p=centre+angle(Tau*((j*7)%24)/24.f+.37f*site)*(j%2?8.3f:9.5f);
        if(!clearArrival(r,p,3.8f)||crossesWall(a,centre,p,.54f))continue;
        if(!enlist(r,site,site==8?6:placed%3==0?2:0,p))break;
        r.enemies[r.nEnemies-1].clock+=.14f*placed;
        emit(r,BoneBurst,p,1.1f);
        ++placed;
    }
    timer=placed?6.f/r.survey.scale(3):.5f;
}
// Fire each room only once for the party. An explorer on another branch
// remains in the same simulation. The horde may follow through the arch.
static void wakeHall(Run& r,int site){
    auto& a=r.act;
    const int depth=hallStep(a,site);
    if(depth==2||a.done&(1<<site))return;
    const V key=chamber(a,site,depth);
    const int nearby=marchParty(r,key,5.3f);
    if(!nearby)return;
    const V forward=normal(chamber(a,site,depth+1)-key);
    const int pack=hallSize(a,2+nearby);
    if(r.nEnemies+pack>MaxEnemies-2||r.nZones+4>MaxZones)return;
    a.beat[5]|=1<<(2*(site-6)+depth);
    emit(r,Pulse,key,4);
    if(!depth&&braidedFen(a))emit(r,Secret,key,6);
    if(expedition(a))hallRank(r,site,depth,key,forward,pack);
    else for(int j=0;j<pack;++j){
        V p=key+forward*7.f+side(forward)*((j-(pack-1)*.5f)*1.42f);
        const int type=wideFen(a)?hallGuard(hallFamily(a,site),j,depth):j?site==7?2:0:depth?10:5;
        if(!nearMarch(r,p,2.f))enlist(r,site,type,p);
    }
    if(depth==0)zone(r,Shrine,key,1.75f,8.f);
    else{
        const int previous=group?group->current:0;
        for(int j=0;j<(group?4:1);++j){
            if(group&&!(group->connected&(1<<j)))continue;
            if(group)group->select(j);
            if(!r.dead&&len2(r.p-key)<sq(11.f))protect(r,28);
        }
        if(group)group->select(previous);
    }
    if(depth==1&&site==7&&chapter_play::territory(r)>=0)chapter_play::mechanism(r,false,key,forward);
    else if(depth==1&&wideFen(a))hallTrial(r,hallFamily(a,site),key,forward,depth,true);
    else if(depth==1)for(int j=0;j<3;++j){
        const V mid=key+forward*(3.f+j*3.5f);
        const V across=side(forward)*(j==1?-1.f:1.f);
        zone(r,Beam,mid-across*5.f,.73f,1.5f+j*.63f,11,mid+across*1.6f);
    }
}
// Crossing the road wakes a single formation. No group pause, no waves,
// no extra loot roll. The upper bits live with the shared brazier record.
static void ambushRoad(Run& r){
    auto& a=r.act;
    if((a.started&16)||r.nEnemies>26||r.nZones+2>MaxZones)return;
    for(int route=0;route<10;++route){
        const int kind=roadside(a,route);
        const int flag=roadsideFlag(route);
        if(kind<0||(a.beat[5]&flag))continue;
        const auto p=roadsidePoint(a,route);
        const auto& span=land(a).spans[route*3+1];
        const auto axis=normal(span.axis),right=side(axis);
        for(int i=0;i<(group?4:1);++i){
            if(group&&!(group->connected&(1<<i)))continue;
            const auto& hero=group&&i!=group->current?group->heroes[i]:r;
            const auto to=p-hero.p;
            if(hero.dead||len2(to)>sq(14.f)||len2(to)<sq(5.5f)||dot(hero.velocity,to)<5.f)continue;
            if(crossesWall(a,hero.p,p,.45f))continue;
            const int party=marchParty(r,p,17);
            const auto forward=axis*(dot(to,axis)>0?1.f:-1.f);
            if(r.nEnemies+2+party*2>MaxEnemies)return;
            // A shield line protecting a shrine, a crossfire on the causeway,
            // or a pack of hounds rushing through a staggered minefield.
            constexpr int kinds[][4]={{5,0,5,2},{2,1,2,0},{4,4,0,4}};
            int count=0;
            const int pack=2+party*2;
            for(int j=0;j<pack;++j){
                const auto at=p+right*((j%4-1.5f)*1.52f)+forward*(1.8f*(j/4));
                if(!nearMarch(r,at,4.8f)&&onTrail(a,at,.48f))
                    count+=enlist(r,0,kinds[kind][j%4],at);
            }
            if(!count)continue;
            a.beat[5]|=flag;
            emit(r,Alarm,p,3);
            if(!kind)zone(r,Shrine,p+forward*1.6f,1.8f,14.f);
            if(kind==1)zone(r,Beam,p-right*4.f,.64f,1.85f,2,p+right*4.f);
            if(kind==2)for(int j:{-1,1})zone(r,Mine,p+right*(j*2.4f),1.65f,2.1f+.35f*j,4);
            break;
        }
    }
}
// In a quarter of new marshes the quiet cache becomes an optional pact.
// The second twin joins at half health or after an outright killing blow.
// Until it exists, progress cannot release the chest, even on a full pool.
static void wakeTwins(Run& r,bool interact){
    auto& a=r.act;
    constexpr int site=6,bit=1<<site;
    const auto centre=land(a).sites[site].p;
    if(!(a.started&bit)){
        bool use=false;
        for(int i=0;i<(group?4:1);++i)use|=taleCanUse(r,i,centre,interact,false);
        if(!use||a.started&16){a.next[site]=0;return;}
        a.next[site]=lower(DenHold,a.next[site]+Dt);
        if(a.next[site]<DenHold)return;
    }else{
        if(a.progress[site]>=1||!nearMarch(r,centre,23))return;
        for(int j=0;j<r.nEnemies;++j)if(a.origins[j]==site){
            const auto& e=r.enemies[j];
            if(e.hp>e.maxHp*.55f)return;
        }
    }
    const bool second=(a.started&bit)!=0;
    for(int j=0;j<8;++j){
        const V at=centre+angle(j*(Tau/8)+(second?Tau*.5f:0.f))*7.f;
        if(nearMarch(r,at,3.25f))continue;
        if(!enlist(r,site,second?16:17,at))return;
        a.started|=bit;a.next[site]=0;
        a.progress[site]=second?1.f:.5f;
        emit(r,Alarm,at,3);
        return;
    }
}
static void marchStep(Run& r,bool interact=false){
    if(!group)r.survey.reveal(r.p);
    else for(int j=0;j<4;++j)if(group->connected&(1<<j)){
        const auto& h=group->current==j?r:group->heroes[j];
        if(!h.dead)r.survey.reveal(h.p);
    }
    if(wideFen(r.act))encounterStep(r,interact);
    if(wildFen(r.act)){wakeHall(r,6);wakeHall(r,7);ambushRoad(r);}
    auto& a=r.act;
    r.waveTime+=Dt;
    decay(r.vault.fury);decay(r.vault.flare);
    resizeFronts(r);
    collectMarch(r);
    // The road remains alive between objectives, with bounded traffic per group.
    const int players=group?group->count:1;
    if(decay(a.patrol)==0&&!(a.started&16)){
        a.patrol=(players>1?3.75f:5.5f)/r.survey.scale(3);
        if(wideFen(a))a.patrol*=1.38f-.05f*lower(10,r.level-1);
        for(int j=0;j<(group?4:1)&&r.nEnemies<12+players*3;++j){
            if(group&&!(group->connected&(1<<j)))continue;
            const auto& hero=group&&j!=group->current?group->heroes[j]:r;
            if(hero.dead)continue;
            bool defending=false;
            for(int k=1;k<SiteCount;++k)if((a.started&~a.done&(1<<k))&&len2(hero.p-land(r.act).sites[k].p)<196)defending=true;
            // The two brazier fights already own their finite reinforcements.
            // Do not overlay a fresh road ambush while clearing the gallery.
            for(int k:{6,7})if(galleryFight(a,k)&&hallStep(a,k)>0){
                const auto hall=frontArena(a,k);
                if(len2(hero.p-hall.p)<=sq(hall.radius))defending=true;
            }
            if(defending)continue;
            const int strength=wideFen(a)?patrolStrength(r,hero):2;
            if(!strength)continue;
            const V ahead=normal(hero.velocity,randomPos(r,1));
            V p=walkRoom(r,hero.p,hero.p+rot(ahead,random01(r)*2.f-1.f)*12,.6f);
            if(!nearMarch(r,p,6.7f)){
                const int roll=toss(r,6);
                const int base=strength>1&&(roll>=4||wideFen(a))?2:1;
                const float wanted=base*r.survey.scale(4);
                int amount=int(wanted);
                if(wanted>amount&&random01(r)<wanted-amount)++amount;
                for(int f=0;f<amount&&r.nEnemies<MaxEnemies;++f){
                    const float flank=(f%2?1.f:-1.f)*((f+1)/2)*2.6f;
                    const auto where=f?walkRoom(r,p,p+side(ahead)*flank,.5f):p;
                    if(!nearMarch(r,where,6.3f)&&(!f||len2(where-p)>1.f)&&
                        enlist(r,0,roll==5?4:f?5:roll%3,where))emit(r,BoneBurst,where,1.1f);
                }
            }
        }
    }
    for(int i=1;i<SiteCount;++i){
        const int bit=1<<i;
        if(a.done&bit){if(i<4||(braidedFen(a)&&dungeon(a,i)))decay(a.next[i]);continue;}
        if(i==6&&twinsDen(a)){wakeTwins(r,interact);continue;}
        if((i==4&&!gateOpen(a))||hallStep(a,i)<2)continue;
        if(galleryFight(a,i)&&a.live[i])continue;
        if(!objectiveOpen(a,i))continue;
        V centre=land(r.act).sites[i].p;
        const int local=marchParty(r,centre,i==6?fenRadius(a,i):marchReach(a,i));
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
                        // Once per first seal entry, no reward for leaving and returning.
                        if(i==7&&wideFen(a)&&r.level<=3&&(!group||(group->connected&(1<<seat))))protect(r,18);
                        if(r.meta[9])r.frenzy=higher(r.frenzy,3.f);
                        if(wideFen(a)&&forged(r.meta,1)>=3)r.dashCD=0;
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
                    a.next[4]=Entrance+(windingFen(a)?3.4f:5.8f);
                }
                if(i!=4&&expedition(a))a.cache[i].x=3.f/r.survey.scale(3);
                emit(r,Pulse,origin,7);
                continue;
            }
        }
        if(i==4){
            if(wideFen(a))continue; // The king now calls two finite grave ranks.
            if(decay(a.next[4])<=0){
                const bool furious=r.vault.awakened!=0;
                a.next[4]=furious?9.5f:12.f;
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
                int raised=0;
                for(int j=0;j<r.nEnemies;++j)
                    raised+=!a.origins[j]&&len2(r.enemies[j].p-centre)<sq(18);
                for(int j=0;j<3&&raised+j<5+local;++j){
                    V grave=centre+angle(Tau*j/3)*8.6f;
                    if(enlist(r,0,j==0?2:furious&&j==1?5:0,grave))emit(r,BoneBurst,grave,1.85f);
                }
            }
            continue;
        }
        if(i==5||i==8){reinforceHunt(r,i,centre,local);continue;}
        // Flooded Ossuary. Break the three locks in succession. Each chamber
        // is an open encounter so split parties never have to change scenes.
        if(i==6){
            const int count=hallSize(a,3+local);
            const bool full=expedition(a)?r.nEnemies+count>MaxEnemies-2:r.nEnemies+6+local>=MaxEnemies;
            if(a.live[i]||a.beat[i]>=3||decay(a.next[i])>0||full)continue;
            const int lock=a.beat[i];
            const auto post=centre+angle(Tau*(lock+.25f)/3.f)*4.7f;
            if(wideFen(a)&&r.nZones+4>MaxZones)continue;
            if(!enlist(r,i,lock==0?5:lock==1?11:12,post))continue;
            if(expedition(a)){
                int guards=0;
                for(int n=0;n<48&&guards<count-1;++n){
                    const V p=centre+angle(1.2f*lock+Tau*((n*7)%24)/24.f+(n>=24?.13f:0.f))*(n>=24?9.1f:6.8f);
                    if(!clearArrival(r,p,3.15f)||!enlist(r,i,guards%4==1?2:0,p))continue;
                    r.enemies[r.nEnemies-1].clock+=.16f*(guards/3);
                    ++guards;
                }
            }else for(int n=0;n<2+local;++n)enlist(r,i,n%2?2:0,centre+angle(1.2f*lock+Tau*n/(2+local))*6.2f);
            if(wideFen(a))hallTrial(r,hallFamily(a,i),centre,normal(post-centre),lock,false);
            else zone(r,Beam,post,.78f,1.65f,11,centre+(centre-post));
            ++a.beat[i];a.progress[i]=a.beat[i]/3.f;a.next[i]=.59f;
            continue;
        }
        if(i==7&&cryptKeeper(a)&&!a.beat[i]&&a.progress[i]==0){
            if(!a.live[i]){
                if(!enlist(r,i,17,centre+V{4,0}))continue;
                emit(r,Pulse,centre,6);
            }
            // Let the cry read before the first crypt lock. A held fraction
            // also distinguishes a defeated keeper from one yet to appear.
            a.progress[i]=.001f;
        }
        if(i==7&&cryptKeeper(a)&&!a.beat[i]&&a.live[i]){
            continue;
        }
        if(i==7&&decay(a.trap)==0){
            a.lane=(a.lane+1)%3;
            a.trap=3.6f;
            if(chapter_play::territory(r)>=0){
                const float rest=chapter_play::mechanism(r,false,centre,normal(cryptTrap(a,a.lane)-centre));
                a.trap=rest>0?rest:.5f;
            }else if(wideFen(a))hallTrial(r,hallFamily(a,i),centre,normal(cryptTrap(a,a.lane)-centre),a.lane,false);
            else{
                zone(r,Blast,cryptTrap(r.act,a.lane),3.5f,1.15f,10);
                if(a.progress[i]>.5f)zone(r,Blast,centre,2.6f,1.8f,10);
            }
        }
        // A fixed number of assaults, accelerated on a clean sweep. Only
        // the crypt asks a hero to stand inside a ring, for twelve seconds.
        const int beats=i==7?sealPacks(a):marchPacks(i);
        const int allies=higher(0,local-1);
        const int basePack=(i==1?5:i==2?6:i==3?5:4)+2*allies+(allies>0?1:0)
            -(local==1&&i>=2?1:0);
        const int standard=wildFen(a)?(basePack*14+5)/10+allies:basePack;
        // Fewer opponents in the opening. Pressure then follows the shared
        // level and the stage of this assault, even if the party splits.
        const float ramp=.65f+.035f*lower(10,r.level-1)+.08f*a.beat[i]/beats;
        const int pack=wideFen(a)&&i!=7?higher(3,int(standard*ramp+.5f)):standard;
        // The seal's small ring also carries the family traps. Stagger
        // arrivals there and wait for space before consuming a rank.
        const int liveCap=wideFen(a)&&i==7?10+6*allies:wildFen(a)?20+10*allies:14+6*allies;
        const bool crypt=i==7;
        if(crypt)a.progress[i]=lower(a.beat[i]<beats?.999f:1.f,a.progress[i]+Dt/12.f);
        const bool due=crypt?a.progress[i]*beats>=a.beat[i]:
            decay(a.next[i])==0||(!a.live[i]&&a.next[i]<(local==1?3.45f:4.28f));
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
                for(int j=0;j<5;++j)zone(r,Blast,centre+angle(rotation+j*Tau/6)*5.f,1.86f,1.45f+j*.18f,10);
                zone(r,Blast,centre,2.6f,2.32f,10);
            }
            marchPulse(r,i,pack);
            ++a.beat[i];
            if(!crypt){
                a.progress[i]=float(a.beat[i])/beats;
                // Short supply windows between assaults, never after the last kill.
                a.next[i]=((local==1?6.28f:5.85f)+(a.beat[i]%6==0?1.25f:0.f))/r.survey.scale(3);
                // The returning rank crosses the same ground while remains are fresh.
                if(windingFen(a)&&i==3&&a.beat[i]%6==4)a.next[i]=3.55f/r.survey.scale(3);
                // Only heroes holding this relay get its short reprieve.
                // A lone adventurer cannot be revived. Keep the shield cap.
                if(a.beat[i]%6==0){
                    int previous=group?group->current:0;
                    for(int j=0;j<(group?4:1);++j){
                        if(group&&!(group->connected&(1<<j)))continue;
                        if(group)group->select(j);
                        if(!r.dead&&len2(r.p-centre)<=sq(land(a).sites[i].radius+1.f))
                            protect(r,local==1?24.f:wideFen(a)&&local==2?18.f:12.f);
                    }
                    if(group)group->select(previous);
                }
            }
        }
        if(a.progress[i]>=1&&!a.live[i])secureMarch(r,i,centre);
    }
}
