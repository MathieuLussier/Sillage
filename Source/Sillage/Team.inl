// One authoritative arena. Temporarily bind the existing combat routines to
// each adventurer, leaving world timers, loot and wave counters shared.
static void personal(Run& to,const Run& from){
    for(int k=0;k<NPerks;++k)to.perks[k]=from.perks[k];
    for(int i=0;i<NMeta;++i)to.meta[i]=from.meta[i];
    to.talents=from.talents;
    to.resonance=from.resonance;to.signature=from.signature;
    to.rules.spent=from.rules.spent;
    to.line=from.line;to.rules.reserved[0]=from.rules.reserved[0];to.rules.reserved[1]=from.rules.reserved[1];
    for(int k=0;k<6;++k)to.rules.recent[k]=from.rules.recent[k];
    to.route.sigils=from.route.sigils;
    to.charm=from.charm;to.blessed=from.blessed;
    to.spec=from.spec;to.gear=from.gear;to.imprint=from.imprint;to.modLock=from.modLock;to.skill=from.skill;
    to.path=from.path;to.weapon=from.weapon;to.armour=from.armour;to.pending=from.pending;
    to.pilot=from.pilot;to.p=from.p;to.dir=from.dir;to.velocity=from.velocity;
    to.hp=from.hp;to.maxHp=from.maxHp;to.shield=from.shield;to.dead=from.dead;
    to.power=from.power;to.dashCD=from.dashCD;to.dashMax=from.dashMax;
    to.dashDir=from.dashDir;to.dashTime=from.dashTime;to.invuln=from.invuln;
    to.flash=from.flash;to.fire=from.fire;to.frenzy=from.frenzy;to.slow=from.slow;
    to.pulse=from.pulse;to.ward=from.ward;to.grace=from.grace;
    to.attune=from.attune;to.lastHit=from.lastHit;
}
void Team::select(int seat){
    personal(heroes[current],world);
    current=seat;
    personal(world,heroes[seat]);
}
void Team::begin(uint32_t seed,const int* classes,const Training* kits){
    current=connected=answered=automatic=0;count=1;turn=0;
    for(int i=0;i<4;++i){
        startTrained(heroes[i],kits?kits[i]:Training{},seed,classes[i]);
        heroes[i].p=rot({1.3f,0},Tau*i/4);
        scores[i]={};rescues[i]={};
        attacks[i]=spells[i]=0;
        controls[i]={};
    }
    world=heroes[0];
    for(const auto& h:heroes)world.need=lower(world.need,h.need); // One shared first XP threshold.
}
bool Team::moveLoot(int seat,uint32_t order){
    if(seat<0||seat>=4||!(connected&(1<<seat))||world.route.ending||world.campaign.halt())return false;
    return flight::moveLoot(heroes[seat],world.act,order);
}
void Team::view(int seat,Run& dest) const{
    dest=world;
    personal(dest,heroes[seat]);
    dest.campaign=heroes[seat].campaign;
    dest.campaign.ready=world.campaign.ready;
    dest.shards=heroes[seat].shards;
    dest.loot=heroes[seat].loot;
    // Checkpoint validation also builds a view. Keep malformed counts for
    // valid() to reject before indexing FX or adding untrusted currency.
    if(dest.nFx<0||dest.nFx>MaxFx||dest.coins<0||dest.coins>MaxCounter||
       dest.shards.collected<0||dest.shards.collected>MaxCounter)return;
    flight::count(dest.coins,dest.shards.collected);
    int visible=0;
    for(int i=0;i<dest.nFx;++i){
        const auto& fx=dest.fx[i];
        if(fx.kind!=ShardGain||int(fx.owner)==seat)dest.fx[visible++]=fx;
    }
    dest.nFx=visible;
    if(world.act.active){
        const auto& h=heroes[seat];
        dest.act.seat=seat;
        dest.act.offered=h.act.offered;
        dest.act.taken=h.act.taken;
        dest.act.beat[0]=h.act.beat[0];
        dest.act.loot&=~h.act.taken;
        for(int j=0;j<SiteCount;++j)dest.act.quality[j]=h.act.quality[j];
        dest.reward=h.reward&&!world.route.ending;
        dest.gift=dest.reward?h.gift:Normal;
        dest.heat=dest.reward?h.heat:0;
        dest.premium=dest.reward&&h.premium;
        for(int j=0;j<3;++j)dest.choice[j]=dest.reward?h.choice[j]:0;
    }else if(world.reward){
        for(int j=0;j<3;++j)dest.choice[j]=heroes[seat].choice[j];
        dest.heat=heroes[seat].heat;
        dest.premium=world.premium||heroes[seat].premium;
    }
    for(int i=0;i<dest.nEnemies;++i)
        dest.enemies[i].powerHit=(dest.enemies[i].powerHit>>seat)&1;
}
// Level, cost and boss rewards advance once. Only the offers are rolled
// separately, based on the perks and gear each hero already owns.
void Team::deal(bool firstLevel){
    ++turn;
    answered=automatic=0;
    int shown[CardCount]={},classShown[NPilots][ClassCards]={};
    for(int i=0;i<4;++i){
        votes[i]=-1;
        if(world.route.choosing)continue;
        Run draw=world;
        personal(draw,heroes[i]);
        // Boss offers are shared. The Imperial Crown upgrades only its owner's first level.
        heroes[i].premium=draw.premium=world.premium||(firstLevel&&draw.meta[19]);
        if(draw.gift==Normal){
            int allies=0;
            for(int j=0;j<4;++j)if(j!=i&&(connected&(1<<j)))allies|=elements(heroes[j]);
            for(int a=0;a<ClassCards;++a)shown[NPerks+a]=classShown[draw.pilot][a];
            dealCards(draw,shown,allies);
            if((connected&(1<<i))&&!overdrive(draw))for(int perk:draw.choice){
                if(!classArt(perk))++shown[perk];else ++classShown[draw.pilot][perk-NPerks];
            }
        }
        if(draw.gift==Legendary)dealRelics(draw);
        world.rng=draw.rng;
        heroes[i].heat=draw.heat;
        for(int j=0;j<3;++j)heroes[i].choice[j]=draw.choice[j];
        votes[i]=-1;
    }
}
void Team::enterAct(int study){
    if(study==RandomCrossing)study=rolledCrossing(world.seed);
    beginAct(world,0,study);
    for(int i=0;i<4;++i){
        beginAct(heroes[i],i,study);
        votes[i]=-1;
    }
    turn=1;
    personal(world,heroes[0]);
}
void Team::dealPersonal(int seat){
    auto& h=heroes[seat];
    if(h.reward||world.route.ending||(h.act.offered>=world.level&&!outstanding(h.act)))return;
    h.wave=world.wave;
    int allies=0;
    for(int i=0;i<4;++i)if(i!=seat&&(connected&(1<<i)))allies|=elements(heroes[i]);
    h.nFx=0;
    if(!dealActChoice(h,world.level,allies,&world))return;
    votes[seat]=-1;
    emit(world,Level,h.p);
}
int Team::options(int seat)const{
    if(world.route.choosing)return roadCount(world);
    const auto& h=heroes[seat];
    return h.choice[0]==h.choice[1]?1:h.choice[0]==h.choice[2]?2:3;
}
bool Team::vote(int seat,uint32_t round,int slot){
    if((!world.reward&&!world.route.choosing)||turn!=round||seat<0||seat>=4||slot<0||slot>=options(seat)||(answered&(1<<seat)))return false;
    votes[seat]=slot;
    answered|=1<<seat;
    return true;
}
// MSVC 19.44 can move a caller's read of votes[seat] ahead of its
// reset when consecutive preview and redraw commands are inlined.
// Keep the command boundary, including in optimized single-TU builds.
#if defined(_MSC_VER) && !defined(__clang__)
__declspec(noinline)
#endif
bool Team::pick(int seat,uint32_t round,int slot,bool confirm){
    if(world.act.active){
        if(seat<0||seat>=4||!(connected&(1<<seat))||world.route.ending||world.campaign.halt())return false;
        Run& h=heroes[seat];
        if(!h.reward||h.dead||round!=handToken(h))return false;
        // 3..5 pin the corresponding slot. Never infer a redraw from a
        // preview. A delayed command still carries its previous token.
        if(slot>=3&&slot<6&&confirm){
            int allies=0;
            for(int j=0;j<4;++j)if(j!=seat&&(connected&(1<<j)))allies|=elements(heroes[j]);
            if(!redraw(h,slot-3,allies,&world))return false;
            votes[seat]=-1;
            return true;
        }
        if(slot< -1||slot>=options(seat)||(confirm&&slot<0))return false;
        votes[seat]=slot;
        if(!confirm)return true;
        const int oldCoins=h.coins;
        chooseIn(h,slot,world);
        if(h.reward)return false;
        // A premium oath pays only this seat. Team::view combines the
        // shared purse with personally secured shards, never h.coins.
        if(h.coins>oldCoins){
            flight::count(h.shards.collected,h.coins-oldCoins);
            h.coins=oldCoins;
        }
        votes[seat]=-1;
        dealPersonal(seat);
        if(seat==current)personal(world,h);
        return true;
    }
    if(!world.reward||world.route.choosing||round!=turn||seat<0||seat>=4||
       slot< -1||slot>=options(seat)||(slot<0&&confirm))return false;
    votes[seat]=slot;
    if(confirm)answered|=1<<seat;
    else answered&=~(1<<seat);
    return true;
}
void Team::resolve(){
    if(world.route.choosing){
        int votesFor[3]{},total=0;
        const int lanes=roadCount(world);
        for(int vote:votes)if(vote>=0&&vote<lanes){++votesFor[vote];++total;}
        // Abstentions never add weight. No votes in a vault means extract.
        int choice=0;
        if(total){
            int ticket=toss(world,total);
            while(choice+1<lanes&&ticket>=votesFor[choice])ticket-=votesFor[choice++];
        }else if(!world.vault.room)choice=toss(world,lanes);
        automatic=15&~answered;
        takeRoad(world,choice);
        personal(heroes[0],world);
        for(int i=1;i<4;++i){
            Run& h=heroes[i];
            // Off-seat route healing must also obey the group’s curse.
            const uint8_t personalSigils=h.route.sigils;
            h.route=world.route;h.route.sigils=personalSigils;
            if(world.vault.room)arrive(h,i);
            if(world.route.event==0)heal(h,22);
            if(world.route.event==2)protect(h,32);
        }
        return;
    }
    if(!world.reward)return;
    // Keep one deterministic pick for disconnected seats, too. This preserves
    // their progression on reconnect without holding up the connected group.
    for(int i=3;i>=0;--i){
        if(!(answered&(1<<i)))automatic|=1<<i;
        if(votes[i]<0||votes[i]>=options(i))votes[i]=toss(world,options(i));
        Run copy=world;
        personal(copy,heroes[i]);
        for(int j=0;j<3;++j)copy.choice[j]=heroes[i].choice[j];
        copy.heat=heroes[i].heat;
        copy.premium=world.premium||heroes[i].premium;
        heroes[i].premium=false;
        copy.dead=false;
        choose(copy,votes[i]);
        copy.dead=heroes[i].dead;
        if(copy.dead)copy.hp=0;
        personal(heroes[i],copy);
        // Shared coin bonuses, XP and timers are committed exactly once.
        if(!i)world=copy;
    }
}
void Team::rescue(int mask){
    bool used[4]{};
    for(int i=0;i<4;++i){
        auto& mark=rescues[i];auto& patient=heroes[i];
        if(!patient.dead){mark={};continue;}
        if(mark.time<=0)continue;
        if(decay(mark.time)==0){mark.progress=0;mark.helper=-1;continue;}
        int helper=-1;
        if(mask&(1<<i))for(int j=0;j<4;++j){
            const Run& h=heroes[j];
            if(!used[j]&&(mask&(1<<j))&&controls[j].revive&&!h.dead&&!h.dashTime&&
               len2(patient.p-h.p)<=sq(2.9f)){helper=j;break;}
        }
        if(mark.helper!=helper){mark.helper=helper;mark.progress=0;}
        if(helper<0)continue;
        used[helper]=true;
        mark.progress+=Dt;
        if(mark.progress+1.e-5f<2)continue;
        patient.dead=false;patient.hp=patient.maxHp*.4f;patient.invuln=2;
        patient.power.ticks=0;patient.dashCD=0;
        ++scores[helper].rescues;scores[helper].heals+=patient.hp;
        emit(world,Heal,patient.p,patient.hp,{},{0,-11},i,helper);
        mark={};
    }
}
void Team::tick(int mask){
    Run& r=world;
    r.nFx=0;
    if(mask!=connected){
        int n=0;
        for(int i=0;i<4;++i)n+=(mask>>i)&1;
        if(!n)return;
        // The act director scales each encounter by the heroes on that bank.
        // A reconnect must not temporarily apply a second, global multiplier.
        for(int i=0;!r.act.active&&i<r.nEnemies;++i){
            const int type=r.enemies[i].type;
            const float ratio=groupHealth(n,r.act.active,type)/groupHealth(count,r.act.active,type);
            r.enemies[i].hp*=ratio;
            r.enemies[i].maxHp*=ratio;
        }
        count=n;connected=mask;
    }
    if(r.reward||r.route.choosing||r.route.ending)return;
    if(r.campaign.chapter&&r.act.won()){settleVictory(mask);return;}
    int lead=-1;
    for(int i=0;i<4;++i)if((mask&(1<<i))&&!heroes[i].dead){lead=i;break;}
    if(lead<0)return;
    // enterAct resets the shared XP threshold before the seat mask is
    // available. Count a guest Grimoire once, excluding empty seats.
    if(r.act.active&&r.campaign.chapter<=1&&!r.tick&&!r.seconds&&r.level==1){
        for(int i=0;i<4;++i)if(mask&(1<<i))r.need=lower(r.need,heroes[i].need);
    }
    bool aliveBefore[4]{};
    for(int i=0;i<4;++i)aliveBefore[i]=!heroes[i].dead;
    group=this;
    select(lead);
    if(++r.tick==60){r.tick=0;flight::count(r.seconds);}
    const int levelBefore=r.level;
    const bool resting=r.rest>0;
    wave(r);
    if(!resting&&r.rest>0){
        for(int i=0;i<4;++i)if(i!=lead){
            select(i);
            if(r.dead){r.dead=false;r.hp=r.maxHp*.5f;r.invuln=2;}
            else heal(r,4+5.f*r.meta[10]);
            if(r.perks[50])protect(r,float(r.rankValue(50)));
            r.dashCD=0;
        }
    }
    if(!r.reward&&!r.route.choosing&&!r.route.ending&&r.vault.entrance<=0){
        float dt=Dt;
        for(int i=0;i<4;++i)if(mask&(1<<i)){
            select(i);
            if(r.dead)continue;
            pilot(r,controls[i]);
            if(r.slow>0)dt=Dt*.1f;
        }
        foes(r,dt);
        projectiles(r,r.event==7?.43f*dt:dt);
        areas(r,dt);
        select(lead);
        defeat(r);
        select(lead);
        gatherShards(r);
        draft(r);
    }
    select(0);
    group=nullptr;
    for(int i=0;i<4;++i)if(aliveBefore[i]&&heroes[i].dead)rescues[i]={30,0,-1};
    rescue(mask);
    personal(world,heroes[0]);
    if(world.act.active){
        for(int i=0;i<4;++i)dealPersonal(i);
        if(r.campaign.chapter&&r.act.won())settleVictory(mask);
    }else if(world.reward||world.route.choosing)deal(levelBefore==1&&r.level==2);
}
