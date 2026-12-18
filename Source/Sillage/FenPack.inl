// The cast of the fen is a property of this expedition. Never touch the loot
// stream or the player's journal. Extra captains draw from the same six ranks
// without replacement. One slot remains for the wandering champion.
static int packAffix(const Act& a,int card){return (a.plan+card*(a.plan%2?1:5))%6;}
static int packBadge(const Act& a,int site,int index){
    if(index||site<1||site>3)return -1;
    const int beat=a.beat[site];
    int card=-1;
    if(beat==4+(a.plan+2*site)%4)card=site-1;
    if(site>1&&a.plan%3>=site-1&&beat==13+(a.plan+site)%3)card=site+1;
    return card<0?-1:packAffix(a,card);
}
// Spawn slots still determine placement and rewards, not the sturdiness of
// the new silhouette. In particular an oak must never inherit a hound's 14 HP.
static float packLife(const Enemy& e){
    if(e.type==6&&e.phase)return 1.48f;
    if(!e.breed||e.breed>8)return 1.f;
    static constexpr float base[]={0,29,28,21,40,25,24,31,22};
    return base[e.breed]/enemyLife(e.type,1);
}
static void initiatePack(const Run& r,int site,Enemy& e){
    // Never turn the Rat King's personal court into human opponents.
    if(e.type==6&&e.elite<0&&(site==2||site==3||site==7)&&(e.uid+r.act.plan)%3!=0){
        e.phase=1;e.r=.47f;
        e.maxHp*=packLife(e);e.hp=e.maxHp;
        return;
    }
    if((site==5&&e.type==16)||(site==8&&e.type==18)||(site==7&&e.type==17)){
        const int which=(site==5?r.act.plan:site==8?r.act.plan/3:r.act.plan/9)%3;
        if(which)e.breed=8+which;
        return;
    }
    // Leave shields, summoners, splitting corpses, event guards, funeral
    // reinforcements and the original ranged captains intact.
    if(e.elite>=0||e.type==3||e.type>=5||(r.act.started&16))return;
    const uint32_t dice=uint32_t(e.uid)*2654435761u+uint32_t(r.act.plan)*2246822519u;
    if((dice>>24)%5!=0)return;
    // The first watch admits only claw, hides, swarms and roots. The two
    // further crossings add supports, leapers and hunting packs.
    const int pool=site==1?4:site==2?6:8;
    const int breed=1+int((dice>>7)%pool);
    int neighbors=0;
    for(int j=0;j<r.nEnemies;++j){
        const auto& other=r.enemies[j];
        if(!other.breed||other.hp<=0||len2(other.p-e.p)>sq(17))continue;
        if(int(other.breed)==breed)return;
        ++neighbors;
    }
    if(neighbors>=1+higher(1,marchParty(r,e.p,21.f)))return;
    static constexpr float radius[]={0,.68f,.72f,.52f,.90f,.57f,.56f,.65f,.50f};
    e.breed=breed;e.r=radius[breed];
    e.maxHp*=packLife(e);e.hp=e.maxHp;
    // Give each shape time to settle before its first tell.
    e.clock=higher(.78f,e.clock);
}
// A party splitting up should neither starve an empty road nor draw an
// unavoidable second wave onto an injured player. Use local pressure only.
static int patrolStrength(const Run& r,const Run& hero){
    int foes=0,threats=0;
    const int seats=higher(1,marchParty(r,hero.p,13));
    for(int j=0;j<r.nEnemies;++j){
        const auto& e=r.enemies[j];
        if(e.hp<=0||len2(hero.p-e.p)>sq(16))continue;
        ++foes;
        if(e.warn>0||e.rush>0||e.type>=15)++threats;
    }
    for(int j=0;j<r.nZones;++j){
        const auto& z=r.zones[j];
        if(z.kind==Shrine||z.kind==Sanctuary)continue;
        if((z.kind==Beam?segment(hero.p,z.a,z.b):len2(hero.p-z.a))<sq(z.r+3))++threats;
    }
    const bool wounded=hero.hp+hero.shield<hero.maxHp*.33f||hero.flash>0;
    if(foes>=3+2*seats||threats>=2+seats||(wounded&&(foes||threats)))return 0;
    return wounded||foes>=seats*2?1:2;
}
// One corpse fuels one shield. It grants no additional XP, objective
// progress, summoning credit or undead body back to the simulation.
static void salvageBone(Run& r,const Enemy& fallen){
    for(int i=0;i<r.nEnemies;++i){
        auto& stitcher=r.enemies[i];
        if(stitcher.breed!=6||stitcher.hp<=0||stitcher.ward||len2(stitcher.p-fallen.p)>sq(6))continue;
        if(crossesWall(r.act,fallen.p,stitcher.p,.15f))continue;
        stitcher.ward=180;
        emit(r,Chain,fallen.p,0,stitcher.p);
        return;
    }
}
