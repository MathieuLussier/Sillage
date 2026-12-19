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
float critChance(const Run& r,bool manual){
    if(r.perks[53]&&r.hp<=.01f*r.rankValue(53)*r.maxHp)return 1;
    float chance=.08f+r.meta[15]*.05f+(r.talent(0)?.05f:0);
    chance+=.005f*roll(r.gear.pieces[1]);
    if(manual&&r.pilot==2)chance+=.37f;
    if(!manual&&r.perks[8])chance*=.01f*r.rankValue(8);
    return chance;
}
float resistance(const Run& r){
    return 1-(r.resonance.has(IronHide)?.9f:1.f)*(1-.01f*roll(r.gear.pieces[2]))*(setCount(r.gear,2)>=2?.92f:1.f)*(1-.01f*roll(r.gear.cloak))*(r.armour==Aegis?.82f:1.f)*(r.pending==4?.6f:r.pending==5?1.3f:1.f);
}
float stride(const Run& r){
    static constexpr float speeds[]={8,7,7.7f,8.7f,7.7f,8.1f,7.65f,8.35f,7.85f};
    return speeds[r.pilot]*(r.charm==4?1.12f:1.f)*(1+.01f*roll(r.gear.pieces[3]))*(design(r.gear.cloak)==5?1.10f:1.f)*(1.f+.07f*r.meta[2]+(r.perks[51]&&(r.act.active?!onTrail(r.act,r.p,3.5f):len2(r.p)>256)?.22f:0))*
        (r.pending==1?1.32f:r.pending==4?.8f:1.f)*(r.armour==Wings?1.18f:1.f);
}
float attackRate(const Run& r){
    static constexpr float times[]={.4f,.58f,.53f,.33f,.51f,.43f,.56f,.52f,.48f};
    float rate=1+(r.frenzy>0?.65f:0)+(r.perks[51]&&(r.act.active?!onTrail(r.act,r.p,3.5f):len2(r.p)>256)?.01f*r.rankValue(51):0)+(r.perks[52]&&len2(r.velocity)<1?.01f*r.rankValue(52):0);
    if(r.pending==8){
        bool close=false;
        for(int i=0;i<r.nEnemies;++i)if(r.enemies[i].hp>0&&len2(r.enemies[i].p-r.p)<36){close=true;break;}
        rate*=close?2.f:.5f;
    }
    if(r.pilot==5)rate*=1+.85f*(1-r.hp/r.maxHp);
    return rate*(r.resonance.has(Tempo)?1.15f:1.f)*(r.charm==5?1.15f:1.f)*(1+.01f*roll(r.gear.pieces[4]))*(legendary(r.gear,4)&&r.hp<=r.maxHp*.5f?1.25f:1.f)/times[r.pilot];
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
    if(k==1)s.finish=scale*1.42f*(b==2?2:1);
    if(k==2&&b==2)s.beats=8;
    if(k==3&&b==1)s.beats=2;
    if(k==3&&b==3)s.heal=9;
    if(k==3&&r.talent(4))s.shield=8;
    if(k==4){
        s.heal=b==2?6.f:3.f;
        s.shield=s.heal+(r.talent(4)?3.f:0.f);
        if(b==3)s.finish*=4;
    }
    if(k==8){s.damage=s.finish=d*(b==2?1.5f:1);s.ticks=b==1?960:720;if(b==3)s.heal=1;}
    if(k==5){if(b==1)s.beats=8;if(b==3)s.finish*=3;s.heal=b==2?4.f:2.f;}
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
