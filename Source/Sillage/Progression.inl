// Shared by the HUD and simulation. Damage here precedes target-specific modifiers.
static int masteryRank(const Profile& p,int id){
    int rank=0;
    for(int threshold:Ranks)rank+=p.mastery[id]>=threshold;
    return rank;
}
int points(const Profile& p,int id){
    return masteryRank(p,id)-traitSpent(p.talents[id]);
}
bool canTrain(const Profile& p,int id){
    // A hero played in co-op can earn a point before their solo unlock.
    return id>=0&&id<NPilots&&((p.pilots&(1u<<id))||p.mastery[id]>=Ranks[0]);
}
static uint32_t forgeFlags(const int* meta){
    uint32_t flags=0;
    for(int i=0;i<NMeta;++i)if(meta[i])flags|=1u<<i;
    return flags;
}
int Training::forgeCount()const{return bits(forge);}
int Training::learned()const{return traitSpent(talents);}
Training training(const Profile& p,int id){
    if(id<0||id>=NPilots)return {};
    return {forgeFlags(p.meta),uint32_t(p.talents[id]),uint32_t(masteryRank(p,id))};
}
Training training(const Run& r){
    // A checkpoint stores spent points, never the player's current profile.
    return {forgeFlags(r.meta),uint32_t(r.talents),uint32_t(traitSpent(r.talents))};
}
bool validTraining(Training kit){
    return kit.forge<(1u<<NMeta)&&legalTree(kit.talents)&&
           kit.rank<=MaxTraining&&kit.learned()<=int(kit.rank);
}
void startTrained(Run& run,Training kit,uint32_t seed,int id){
    Profile p{};
    if(id>=0&&id<NPilots&&validTraining(kit)){
        for(int i=0;i<NMeta;++i)p.meta[i]=(kit.forge>>i)&1u;
        p.talents[id]=kit.talents;
    }
    start(run,p,seed,id);
}
bool train(Profile& p,int id,int node){
    if(!canTrain(p,id))return false;
    int& tree=p.talents[id];
    if(node==RefundTraits){tree=0;return true;}
    // 32..52 and 64..84 are schools II and III. A branch can be
    // refunded independently. Old trees keep their low 21 bits.
    if(node>=96&&node<99){
        const int lane=node-96;
        tree&=~(branchBits(lane)|schoolBits(lane,3));return true;
    }
    if(node>=SealFirst&&node<SealFirst+3){
        const int lane=node-SealFirst;
        if(!completeOrigin(tree,lane)||(!sealedBranch(tree,lane)&&points(p,id)<1))return false;
        tree^=schoolBits(lane,3); // A second click refunds only this seal.
        return true;
    }
    if(node<0||node>=96)return false;
    const int book=node/32;node%=32;
    if(node>=TraitCount||points(p,id)<traitCost(node)||(tree&(1<<node)))return false;
    const int lane=node%3;
    if((tree&(1<<lane))&&school(tree,lane)!=book)return false;
    const int wanted=tree|schoolBits(lane,book)|(1<<node);
    if(!legalTree(wanted))return false;
    tree=wanted;
    return true;
}
float enemyLife(int type,int wave){
    static constexpr float life[]={24,28,28,39,14,53,12,50,29,35,38,60,47,39,45};
    float t=std::sqrt(float(lower(100,wave)-1));
    if(type>=20)return 660+315*t+230*t*t;
    if(type>=15)return 185+91*t+48*t*t;
    return life[type]*(1+.25f*t+.115f*t*t);
}
CriticalSources criticalSources(const Run& r){
    return {.08f,r.talent(0)?.05f:0.f,r.meta[15]*.05f,.005f*roll(r.gear.pieces[1]),
        r.pilot==2?.37f:0.f,r.perks[8]?.01f*r.rankValue(8):1.f,
        r.perks[53]&&r.hp<=hpThreshold(r.maxHp,r.rankValue(53))};
}
float critChance(const Run& r,bool manual){
    auto c=criticalSources(r);
    if(c.certain)return 1;
    float chance=c.base+c.dagger+c.talent+c.helmet;
    return lower(1.f,manual?chance+c.manualBonus:chance*c.autoFactor);
}
float resistance(const Run& r){
    return 1-(r.resonance.has(IronHide)?.9f:1.f)*(1-.01f*roll(r.gear.pieces[2]))*(setCount(r.gear,2)>=2?.92f:1.f)*(1-.01f*roll(r.gear.cloak))*(r.armour==Aegis?.82f:1.f)*(r.pending==4?.6f:r.pending==5?1.3f:1.f);
}
float stride(const Run& r){
    static constexpr float speeds[]={8,7,7.7f,8.7f,7.7f,8.1f,7.65f,8.35f,7.85f};
    return speeds[r.pilot]*(r.charm==4?1.12f:1.f)*(1+.01f*roll(r.gear.pieces[3]))*(design(r.gear.cloak)==5?1.10f:1.f)*(1.f+.07f*r.meta[2]+(r.perks[51]&&forcedMarchZone(r)?.22f:0))*
        (r.pending==1?1.32f:r.pending==4?.8f:1.f)*(r.armour==Wings?1.18f:1.f);
}
// Base volley shared by the weapon sheet, telegraphs, trajectory and damage.
// The interval is the mean across a cycle, before the haste multiplier.
AttackProfile attackProfile(const Run& r){
    static constexpr AttackProfile weapons[NPilots]={
        {{2.45f,1.23f},31,23,31,.77f,.40f,1},
        {{2.10f,1.62f},54,12,27,.47f,.58f,5},
        {{},0,51,48,1,.53f,1},
        {{},0,14,24,1.42f,.33f,2},
        {{3.20f,1.48f},63,24,26,.67f,.51f,0},
        {{2.50f,1.47f},37,16,28,.53f,.43f,2},
        {{},0,19,38,.88f,.56f,3},
        {{3.20f,1.65f},34,24,23,.91f,.52f,1},
        {{},0,32,24,1.35f,.48f,1}
    };
    auto w=weapons[r.pilot];
    if(r.pilot==4&&!r.act.active){w.arc={2.3f,1.3f};w.damage=42;w.count=1;}
    if(r.talent(0)){
        if(r.pilot==0)w.arc.x+=.35f;
        if(r.pilot==4||r.pilot==7)w.arc.x+=.4f;
    }
    if(r.talent(3)){
        if(r.pilot==0)w.damage*=1.25f;
        if(r.pilot==1)w.arc.x+=.7f;
        if(r.pilot==3)++w.count;
        if(r.pilot==4)w.damage*=1.30f;
        if(r.pilot==5)w.arc.x+=.3f;
        if(r.pilot>=5)w.damage*=1.15f;
    }
    if(r.pilot==0){
        if(r.signature.strikes==2){
            w.arc.x+=SwordFinishReach;w.arc.y=1.9f;
            w.damage+=SwordFinishDamage;w.centreBonus=SwordFinishDamage;
        }
        if(r.art(4)&&r.shield>0){w.arc.y+=.45f;w.damage*=1+.01f*r.art(4);}
    }
    if(r.pilot==5&&r.signature.strikes==1){
        w.arc.x+=.55f;
        if(r.path!=1)w.arc.y=1.02f;
        w.damage+=14;
    }
    if(r.seal(0))switch(r.pilot){
        case 0:if(r.shield>0)w.damage+=15;break;
        case 1:w.arc.y+=.38f;w.damage+=8;break;
        case 2:w.speed*=1.18f;w.shot+=5;break;
        case 3:w.shot+=3;break;
        case 4:w.arc.x+=.65f;break;
        case 5:if(r.signature.strikes==1)w.damage+=24;break;
        case 6:w.centreBonus+=16;break;
        case 7:w.arc.x+=.45f;w.shot+=6;break;
        case 8:w.centreBonus+=11;break;
    }
    return w;
}
float dodgeDelay(const Run& r){
    float delay=(r.pilot==3?1.12f:1.55f)*(1-.01f*r.rankValue(20))*(r.meta[3]?.92f:1.f)*(r.event==3?.5f:1.f);
    if(r.route.sigils&32)delay*=.68f;
    if(r.armour==Wings)delay*=.8f;
    if(r.pending==1)delay*=1.20f;
    if(r.pending==6)delay*=1.28f;
    return legendary(r.gear,3)?delay*.75f:delay;
}
float missileSpeed(const Run& r){
    return 1.f+r.rankValue(10)*.01f+r.meta[16]*.15f;
}
float shotDamage(const Run& r,float base,bool primary,bool critical){
    if(primary&&r.pilot>=5&&r.talent(3))base*=1.15f;
    return (base+r.meta[4])*(critical&&r.weapon==Fang?1.35f:1.f)*(critical?2.1f:1.f)*(1+.01f*r.rankValue(13))*(r.pending==3?.75f:1.f);
}
float volleyScale(const Run& r,int index,int total,bool solo,int phase){
    const bool core=index==total/2;
    const int extra=r.perks[0],k=r.pilot;
    float multiplier=extra&&(index<extra||index>=total-extra)?.65f:1.f;
    if(core&&wildFen(r.act)){
        if(k==2)multiplier*=1.23f;
        if(solo&&k==2)multiplier*=1.16f;
        if(solo&&(k==3||k==6))multiplier*=1.15f;
    }
    if(core&&k==1&&phase==1)multiplier*=2.5f;
    return multiplier;
}
float attackInterval(const Run& r,int phase){
    const float rhythm=r.pilot==5?(phase==1?1.28f:.72f):r.pilot==0?(phase==2?1.2f:.9f):1.f;
    return rhythm/attackRate(r);
}
float attackRate(const Run& r){
    float rate=1+(r.frenzy>0?.65f:0)+(r.perks[51]&&forcedMarchZone(r)?.01f*r.rankValue(51):0)+(r.perks[52]&&len2(r.velocity)<1?.01f*r.rankValue(52):0);
    if(r.pending==8){
        bool close=false;
        for(int i=0;i<r.nEnemies;++i)if(r.enemies[i].hp>0&&len2(r.enemies[i].p-r.p)<36){close=true;break;}
        rate*=close?2.f:.5f;
    }
    if(r.pilot==5)rate*=1+.85f*(1-r.hp/r.maxHp);
    return rate*(r.resonance.has(Tempo)?TempoFactor:1.f)*(r.charm==5?1.15f:1.f)*(1+.01f*roll(r.gear.pieces[4]))*(legendary(r.gear,4)&&r.hp<=r.maxHp*.5f?1.25f:1.f)/attackProfile(r).period;
}
PowerStats powerStats(const Run& r){
    const int k=r.pilot,b=r.path;
    constexpr float base[]={.44f,.92f,.34f,1.26f,.38f,.42f,.54f,.34f,.27f};
    constexpr int beats[]={4,6,5,1,5,6,4,4,1};
    const auto& def=Powers[k];
    // Early ranks grow gradually. Preview and damage share this curve.
    const float growth=wildFen(r.act)?3.5f*lower(8,r.level)+5.f*higher(0,lower(35,r.level)-8):lower(r.level,35)*5.f;
    float scale=(100+growth)*(1+.2f*r.meta[5]);
    if(r.event==SilenceEvent)scale*=2;
    if(r.pending==3)scale*=3;
    if(r.pending==7)scale*=.7f;
    if(k==1&&r.talent(5))scale*=1.2f;
    if(k==3&&b==2)scale*=1.65f;
    if(k>=5&&r.talent(5))scale*=1.2f;
    if(setCount(r.gear,3)>=4)scale*=1.25f;
    scale*=1+(wildFen(r.act)?.085f:.115f)*focusRanks(r);
    float d=scale*base[k];
    PowerStats s{beats[k],def.ticks,powerDelay(r),powerRadius(r),d,d,0,0};
    if(k==0&&b==1)s.beats=6;
    if(k==1){
        s.finish=scale*1.42f*(b==2?2:1);
        // Preview at current Shield until castArts locks the exact spending.
        if(r.art(1))s.finish+=r.art(1)+6*(r.power.ticks?r.line.ember:lower(r.shield,12.f));
        if(r.talent(11))s.finish+=40;
    }
    if(k==2&&b==2)s.beats=8;
    if(k==3&&b==1)s.beats=2;
    if(k==3&&b==3)s.heal=9;
    if(k==3&&r.talent(4))s.shield=8;
    if(k==4){
        s.heal=b==2?6.f:3.f;
        s.shield=s.heal+(r.talent(4)?3.f:0.f);
        if(b==3)s.finish*=4;
        if(r.talent(11))s.finish+=85;
    }
    if(k==8){s.damage=s.finish=d*(b==2?1.5f:1)*(r.blessed>0?1.6f:1.f);s.ticks=60*skeletonLife(r);if(b==3)s.heal=1;}
    if(k==5){s.beats=feastStrikes(r);if(b==3)s.finish*=3;s.heal=b==2?4.f:2.f;}
    if(k==6){if(b==2)s.beats=6;if(b==3)s.shield=4;}
    if(k==7){s.finish*=b==1?8:4;if(b==3)s.heal=3;}
    if(k==4&&r.spec==1)s.heal+=3;
    if(k==5&&r.spec==1)s.heal+=2;
    if(k==5&&r.spec==2)s.finish*=2;
    if(r.pending==9)s.shield=0;
    return s;
}
// Four ward stones per realm. Their cores intercept hostile shots but let the hero pass.
const Field* fields(int biome){
    static constexpr Field sites[5][4]={
        {{{7,7},1.28f},{{-7,7},1.28f},{{-7,-7},1.28f},{{7,-7},1.28f}},
        {{{4,11},1.55f},{{-4,11},1.55f},{{4,-11},1.55f},{{-4,-11},1.55f}},
        {{{0,6},1.15f},{{0,-6},1.15f},{{13,0},1.45f},{{-13,0},1.45f}},
        {{{10,5},1.32f},{{5,-10},1.32f},{{-10,-5},1.32f},{{-5,10},1.32f}},
        {{{-10,-10},1.6f},{{10,10},1.6f},{{4,-4},1.2f},{{-4,4},1.2f}}
    };
    return sites[biome];
}
bool nearSite(const Run& r){
    const auto* f=fields(r.biome);
    for(int i=0;i<4;++i)if(len2(r.p-f[i].point)<=sq(f[i].radius))return true;
    return false;
}
