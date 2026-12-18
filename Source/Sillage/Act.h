#pragma once
// Included inside flight. Static landmarks are shared by simulation, guidance and rendering.
struct ActSite { V p; float radius; };
struct ActPath { int a,b; float radius; };
inline constexpr ActSite SitesAct[]={
    {{-54,0},12},{{-30,-6},13},{{0,5},14},{{27,-3},13},{{54,0},17},
    {{-29,24},12},{{-10,-30},10},{{16,30},14},{{31,-29},11}
};
inline constexpr ActPath PathsAct[]={
    {0,1,7},{1,2,7},{2,3,7},{3,4,7},{1,5,5},{5,2,5},{2,7,5},{7,3,5},{3,8,5}
};
// The broken causeway is deliberately absent from the navigator's graph.
inline constexpr V Backwater[]={{-25,-14},{-24,-24},{-16,-24},SitesAct[6].p};
inline constexpr float FordRadius=1.95f;
inline constexpr V Portcullis={39,-5.f/3};
inline constexpr float GateHalfWidth=2.5f,WallDepth=.72f,WallSpan=14.5f;
inline constexpr float GateLift=1.35f,Entrance=3.f;
inline constexpr int SiteCount=9;
inline constexpr float actRadius(int i){return i<=3?7.f:i==4?12.f:i==6?2.5f:i==7?8.f:10.f;}
inline constexpr int marchPacks(int site){return site==7?5:18;}
inline constexpr float marchReach(int site){return site<=3?SitesAct[site].radius+1:actRadius(site);}
inline constexpr bool watchLeader(int site,int type){
    return (site==2&&type==11)||(site==3&&type==15);
}
struct Act {
    bool active=false;
    // Occupies a former alignment byte. Zero denotes the original road graph.
    uint8_t plan=0;
    int started=0,done=0,loot=0,taken=0;
    float progress[SiteCount]{};
    int live[SiteCount]{};
    V cache[SiteCount]{};
    int quality[SiteCount]{};
    float trap=0, patrol=0, next[SiteCount]{};
    int beat[SiteCount]{}, lane=0,seat=0;
    uint8_t origins[MaxEnemies]{};
    int offered=1; // last personal level dealt
    bool won()const{return active&&(done&16);}
};
// No process-global "current" map. Concurrent runs and reconnect snapshots
// index the same immutable site and road tables using the host's plan.
struct FenLayout {
    ActSite sites[SiteCount]{};
    ActPath paths[sizeof(PathsAct)/sizeof(PathsAct[0])]{};
};
inline const FenLayout& land(const Act& a){
    struct Book {
        FenLayout plans[256]{};
        Book(){
            for(int k=0;k<256;++k){
                auto& m=plans[k];
                for(int i=0;i<SiteCount;++i)m.sites[i]=SitesAct[i];
                int j=0;
                for(auto road:PathsAct)m.paths[j++]=road;
                if(!k)continue;
                // Keep the ford, quay and gate aligned with physical collision.
                m.sites[2].p={float(k%7-3),float(1+(k*13)%9)};
                m.sites[5].p={float(-35+(k*5)%12),float(22+(k*7)%9)};
                m.sites[7].p={float(9+(k*3)%11),float(29+(k*7)%8)};
                m.sites[8].p={float(25+(k*7)%10),float(-27-(k*5)%8)};
                if(k&4)m.paths[4]={0,5,4.8f};
                if(k&8)m.paths[5]={5,7,4.5f};
                if(k&16)m.paths[7]={2,8,4.6f};
                for(int i=4;i<9;++i)m.paths[i].radius=4.25f+((k+i*3)%5)*.38f;
            }
        }
    };
    static const Book book;
    return book.plans[a.plan];
}
inline uint8_t fenPlan(uint32_t seed){
    seed^=seed>>16;seed*=0x7feb352du;seed^=seed>>15;
    return uint8_t(1+seed%255);
}
inline bool drownedVault(const Act& a){return (a.plan&1)!=0;}
inline bool cryptKeeper(const Act& a){return (a.plan&2)!=0;}
inline float fenRadius(const Act& a,int site){
    return site==6&&drownedVault(a)?6.25f:actRadius(site);
}
// Road supplies are per traveller. beat[0] holds seven personal bits.
// beat[8] is the shared ambush mask (that guardian has no assault waves).
inline int supplyCount(const Act& a){return a.plan?3+a.plan%5:0;}
inline bool haunted(const Act& a,int i){return a.plan&&(i+a.plan/5)%supplyCount(a)<1+(a.plan/11)%3;}
inline V supplyAt(const Act& a,int i){
    const auto& map=land(a);
    constexpr int roads[]={1,2,4,5,6,7,8};
    const auto& path=map.paths[roads[(i*3+a.plan)%7]];
    const V p=map.sites[path.a].p,q=map.sites[path.b].p;
    const float k=.42f+.04f*((a.plan+i)%5);
    return {p.x+(q.x-p.x)*k,p.y+(q.y-p.y)*k};
}
inline bool gateOpen(const Act& a){return (a.done&8)&&a.next[3]<=0;}
bool onTrail(const Act& act,V point,float margin=0);
V marchWaypoint(const Act& act,V from,int site);
V cryptTrap(const Act& a,int lane);
struct Run;
void beginAct(Run& r,int seat=0);
int actSource(int site);
