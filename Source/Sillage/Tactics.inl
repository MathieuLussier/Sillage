// A beat is a spatial offer, never a query about the party's cards. The
// watch opens with a file, the crossing divides, the rampart holds ground.
// Each chapter introduces, combines, then repeats a familiar opportunity.
enum class Approach { File, Wings, Screen, Hook, Return, Crescent };
static Approach approach(const Act& a,int site){
    static constexpr int order[][6]={{0,1,0,3,2,5},{1,2,5,0,3,1},{2,5,3,4,4,0},{3,1,2,5,0,4}};
    const int beat=a.beat[site],step=beat%6;
    const int shift=site==3||!beat?0:(a.plan/3+beat/6)%3;
    return Approach(order[site==7?3:site-1][(step+shift)%6]);
}
struct Front { V axis,flank; Approach shape; };
static Front frontFor(const Act& a,int site){
    auto& map=land(a);
    const auto shape=approach(a,site);
    const int beat=a.beat[site]-(site==3&&a.beat[site]%6==4);
    const V road=normal(map.sites[site].p-map.sites[site==7?1:site==3?1+a.plan%2:0].p);
    const V axis=rot(road,((a.plan*7+beat*11+site)%13-6)*.31f);
    return {axis,side(axis)*((beat+a.plan)%2?-1.f:1.f),shape};
}
struct RankSlot {int type;float depth,offset;};
static RankSlot rankSlot(Approach shape,int j){
    static constexpr RankSlot ranks[][6]={
        {{0,7,0},{0,8.5f,0},{0,10,0},{2,9,6},{0,11.5f,0},{1,13,0}},
        {{0,7,-6},{0,7,6},{2,10,-6},{0,8,7.5f},{1,8,-7.5f},{0,10,6}},
        {{5,7,0},{2,10,0},{0,8,-3},{0,8,3},{5,9,-1.65f},{0,11,2}},
        {{1,8,-3},{0,9,-2},{2,3,10},{0,10,-1},{4,11,-3},{0,12,-2}},
        {{0,7,0},{0,8.5f,-1},{0,8.5f,1},{5,10,0},{0,11.5f,1},{2,11.5f,-1}},
        {{0,8,0},{1,7,4},{0,7,-4},{9,11,0},{3,5,7},{0,5,-7}}
    };
    if(j<6)return ranks[int(shape)][j];
    if(shape==Approach::File&&j==6)return {0,5.5f,0};
    // Foot soldiers extend the two shoulders. Extra seats add no fan of bows.
    const int pair=(j-6)/2;
    return {j%3?0:6,4.f+2.f*(pair%4),(j%2?1.f:-1.f)*(8.f+1.6f*(pair/4))};
}
static V openRank(const Run& r,int site,const Front& front,RankSlot slot,int j){
    const auto& place=land(r.act).sites[site];
    V offset=clip(front.axis*slot.depth+front.flank*slot.offset,place.radius-1.5f);
    // Keep the back of the formation free, even when heroes camp a spawn.
    // First try the requested position, then a bounded fan. Prefer separation
    // from the living pack but never trade terrain or player clearance for it.
    V fallback=place.p+offset;
    float best=-1;
    for(int k=0;k<49;++k){
        const V delta=k?rot(front.axis,(((k*7+j*3)%16)-7.5f)*.19f)*(7.f+2.8f*((k-1)/16)):offset;
        const V point=place.p+delta;
        if(nearMarch(r,point,3.35f)||!onTrail(r.act,point,1.f)||crossesWall(r.act,place.p,point,.66f))continue;
        float gap=1000.f;
        for(int i=0;i<r.nEnemies;++i){
            const auto& other=r.enemies[i];
            if(other.hp>0)gap=lower(gap,len2(other.p-point)/sq(other.r+.74f));
        }
        if(gap>=1)return point;
        if(gap>best){fallback=point;best=gap;}
    }
    return fallback;
}
static void marchPulse(Run& r,int site,int amount){
    if(!windingFen(r.act)){legacyPulse(r,site,amount);return;}
    const auto front=frontFor(r.act,site);
    constexpr int captains[]={8,10,12,9,7,14,13};
    const int beat=r.act.beat[site];
    random01(r); // Preserve the old offset draw. Retries never consume RNG.
    for(int j=0;j<amount;++j){
        auto slot=rankSlot(front.shape,j);
        int type=slot.type;
        if(site==7&&j%3==2)type=6;
        if(site==2&&j==3&&beat%3==0)type=10;
        if(site==3&&front.shape==Approach::Return&&beat%6==4&&j==2)type=1;
        if(!j&&beat%3==1)type=captains[(r.act.plan+site*5+beat/3)%7];
        const int badge=packBadge(r.act,site,j);
        if(badge==1||badge==3)type=badge==1?4:5;
        const V point=openRank(r,site,front,slot,j);
        const int regionCode=chapter_play::territory(r);
        const bool nativeRank=j==1&&site<=3&&regionCode>=0&&(beat+site+regionCode)%4==1;
        if(enlist(r,site,nativeRank?4:type,point,badge,nativeRank)){
            Enemy& e=r.enemies[r.nEnemies-1];
            e.clock+=.13f*(j%3)+.18f*(j/6);
        }
    }
}
