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
inline bool gateOpen(const Act& a){return (a.done&8)&&a.next[3]<=0;}
bool onTrail(V point,float margin=0);
V marchWaypoint(const Act& act,V from,int site);
V cryptTrap(int lane);
struct Run;
void beginAct(Run& r,int seat=0);
int actSource(int site);
