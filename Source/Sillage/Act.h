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
// Only the act's ordinary enemies and elites. The Crossroads warden
// shares type 11 with ordinary witches but has a boss bar at this site.
inline constexpr bool ordinaryMonster(int site,int type){
    return type>=0&&type<15&&!watchLeader(site,type);
}
inline constexpr float monsterLifeScale(int site,int type){
    return type==20?.95f:ordinaryMonster(site,type)?1.15f:1.f;
}
inline constexpr float MonsterDamageScale=1.10f, KingDamageScale=1.10f;
inline constexpr float EnemyMovement=1.10f;
inline constexpr float rushSpeed(int type,bool act){
    return (type>=15?25.f:21.f)*(act?EnemyMovement:1.f);
}
inline constexpr float ActXPScale=.9f;
inline constexpr float EncounterXP=12.f*ActXPScale;
struct Act {
    bool active=false;
    // Occupies a former alignment byte. Zero denotes the original road graph.
    uint8_t plan=0;
    // Bytes 2-3 were padding in Carnet2 and in the 2005 group checkpoint.
    uint16_t terrain=0;
    int started=0,done=0,loot=0,taken=0;
    float progress[SiteCount]{};
    int live[SiteCount]{};
    V cache[SiteCount]{};
    // The clearing (0) never drops gear. Its unused quality cell preserves
    // the loot table for the entire expedition, including unbanked rewards.
    int quality[SiteCount]{};
    bool legacyLoot()const{return quality[0]==0;}
    float trap=0, patrol=0, next[SiteCount]{};
    int beat[SiteCount]{}, lane=0,seat=0;
    uint8_t origins[MaxEnemies]{};
    int offered=1; // last personal level dealt
    bool won()const{return active&&(done&16);}
};
// No process-global "current" map. Concurrent runs and reconnect snapshots
// index the same immutable site and road tables using the host's plan.
// Act I pressure is intrinsic, leaving the later Curse rules independent.
inline constexpr float FenLife=1.32f,FenDamage=1.25f;
// A/B/C share the same expedition layout. The host's terrain tag travels
// with the existing act snapshot and checkpoint. No process-wide map choice.
inline constexpr uint16_t CrossingBase=0x6fed;
inline constexpr int CrossingPlan=101;
inline constexpr int RandomCrossing=-1;
// Preserve the alpha.24 trial tags. A resumed run keeps its own balance,
// including manual F8 adjustments, regardless of which build reloads it.
inline constexpr uint16_t ExpeditionBase=CrossingBase+3;
// Each province has four *authored* route graphs. Keep both fields in
// snapshots. No reliance on how many other variants have shipped since.
inline constexpr int ProvinceBase=0x7020,ProvinceCount=12,ProvinceRoutes=4;
inline constexpr int ProvinceKeys=ProvinceCount*ProvinceRoutes;
inline constexpr uint8_t provincePlan(int key){
    constexpr uint8_t plans[ProvinceRoutes]={74,53,143,CrossingPlan};
    return plans[key%ProvinceRoutes];
}
inline int provinceKey(const Act& a){
    const int key=int(a.terrain)-ProvinceBase;
    return key>=0&&key<ProvinceKeys&&a.plan==provincePlan(key)?key:-1;
}
inline int province(const Act& a){
    const int key=provinceKey(a);
    return key<0?-1:key/ProvinceRoutes;
}
inline void setProvince(Act& a,int key){
    if(key>=0&&key<ProvinceKeys){a.terrain=uint16_t(ProvinceBase+key);a.plan=provincePlan(key);}
}
inline bool expedition(const Act& a){
    if(provinceKey(a)>=0)return true;
    return a.plan==CrossingPlan&&a.terrain>ExpeditionBase&&a.terrain<=ExpeditionBase+3;
}
inline int crossing(const Act& a){
    const int area=province(a);
    if(area>=0)return 1+area%3;
    if(expedition(a))return a.terrain-ExpeditionBase;
    return a.plan==CrossingPlan&&a.terrain>CrossingBase&&a.terrain<=ExpeditionBase?a.terrain-CrossingBase:0;
}
inline constexpr uint16_t ExpeditionFactors[5]={120,90,130,120,180};
inline int defaultFactor(const Act& a,int key){return expedition(a)?ExpeditionFactors[key]:100;}
inline int sealPacks(const Act& a){return expedition(a)?14:marchPacks(7);}
inline bool braidedFen(const Act& a){return (a.terrain==0x6fed||crossing(a))&&a.plan!=0;}
inline bool windingFen(const Act& a){return braidedFen(a)||(a.terrain==0x6fec&&a.plan!=0);}
inline bool twinsDen(const Act& a){return braidedFen(a)&&a.plan%4==0;}
inline constexpr float DenHold=1.1f;
inline bool wideFen(const Act& a){return windingFen(a)||(a.terrain==0x6feb&&a.plan!=0);}
inline bool wildFen(const Act& a){return wideFen(a)||(a.terrain==0x6fea&&a.plan!=0);}
inline bool secretHall(const Act& a,int site);
struct Bend { int a,b; float radius; V axis; float inverse; };
inline constexpr int FenNodes=40, FenSpans=50;
// Terrain generation owns the transforms, even on a headless host.
// Local X points outwards from the clearing, local Y along the facade.
struct FenFooting { V p,axis,half; };
struct FenLayout {
    FenFooting solids[11]{}; // lodge, two watch posts and up to four arches
    int solidCount=0;
    void placeBuildings(int plan);
    ActSite sites[SiteCount]{},annex[2]{};
    ActPath paths[9]{};
    // The tenth branch leads to the drowned vault. Every bend is a vertex
    // for navigation as well as a physical junction in the playable terrain.
    V node[FenNodes]{};
    Bend spans[FenSpans]{};
    float costs[SiteCount][FenNodes]{};
    int spanCount=34;
    auto roads()const{return std::span<const Bend>(spans,spanCount);}
    void weave(int k,bool wide,bool winding=false,bool braided=false,int area=-1){
        uint32_t state=0x5e4dd32bu+uint32_t(k)*334214467u;
        auto draw=[&](int n){
            state^=state<<13;state^=state>>17;state^=state<<5;
            return int(state%uint32_t(n));
        };
        const float bank=draw(2)?1.f:-1.f;
        const float tide=draw(2)?1.f:-1.f;
        sites[0]={{-156.f-draw(17),float(draw(29)-14)},13};
        sites[1]={{-105.f+draw(15),tide*(10.f+draw(12))},16};
        sites[2]={{-47.f+draw(19),-tide*(7.f+draw(15))},17};
        sites[5]={{-138.f+draw(23),bank*(65.f+draw(17))},15};
        sites[6]={{-104.f+draw(32),-bank*(67.f+draw(16))},12};
        sites[7]={{-50.f+draw(30),bank*(64.f+draw(19))},17};
        sites[8]={{4.f+draw(17),-bank*(59.f+draw(21))},15};
        // Keep the causeway and gate exactly where they were. Broaden
        // bends and push the two outer banks away from the direct path.
        if(wide){
            for(int site:{5,6,7,8}){
                sites[site].p.y*=1.36f;
                sites[site].radius+=3.f;
            }
            sites[5].p.x-=13;
            sites[6].p.x-=8;
            sites[2].radius+=2;
        }
        if(winding){
            // Two distinct banks form a basin. Both first encounters can
            // be entered independently, with a central crossing between them.
            sites[1].p={-108.f+draw(31), bank*(43.f+draw(22))};
            sites[2].p={ -99.f+draw(32),-bank*(45.f+draw(19))};
            sites[5].p={-151.f+draw(23), bank*(99.f+draw(29))};
            sites[6].p={-124.f+draw(19),-bank*(123.f+draw(27))};
            sites[7].p={ -58.f+draw(27), bank*(125.f+draw(24))};
            sites[8].p={ -12.f+draw(29),-bank*(93.f+draw(38))};
        }
        for(int i=0;i<SiteCount;++i)node[i]=sites[i].p;
        paths[4]={draw(2),5,5.5f};
        paths[5]={5,draw(2)?7:2,6.f};
        paths[6]={2,7,7.f};
        paths[7]=draw(2)?ActPath{7,3,6.f}:ActPath{6,8,6.f};
        paths[8]={draw(2)?3:2,8,7.f};
        if(winding){
            // Each optional destination is part of a loop. The lost crypt
            // and the flooded vault are always entered through their porches.
            paths[4]={draw(2)?0:1,5,5.5f};
            const bool alongBank=draw(2)||paths[4].a==1;
            paths[5]={5,alongBank?7:1,5.8f};
            paths[6]={1,7,6.5f};
            paths[7]={draw(2)?7:8,3,6.f};
            paths[8]={2,8,6.5f};
        }
        for(int i=0;i<10;++i){
            const auto path=i==9?ActPath{winding?2:1,6,4.5f}:paths[i];
            auto p=node[path.a],q=node[path.b];
            const float dx=q.x-p.x,dy=q.y-p.y;
            const float length=std::sqrt(dx*dx+dy*dy);
            const int pivot=9+i*2;
            auto bend=[&](float t,float offset){
                return V{p.x+t*dx-offset*dy/length,p.y+t*dy+offset*dx/length};
            };
            float sway=(draw(2)?1.f:-1.f)*(6.f+draw(10));
            if(i==3){
                node[pivot]=Portcullis;
                node[pivot+1]={45.f,Portcullis.y};
            }else{
                if(winding){
                    sway*=i>=4?1.23f:1.12f;
                    if(i==0)sway=bank*(6.f+draw(9)); // open out from the jetty
                    if(i==1)sway=(k&2?1.f:-1.f)*(13.f+draw(11));
                }
                node[pivot]=bend(winding?.23f+.025f*((k+i)%5):.31f,sway);
                const bool arc=draw(3)!=0;
                node[pivot+1]=bend(winding?.61f+.03f*((k+3*i)%6):.68f,sway*(arc?.65f:winding?-.74f:-.38f));
                // Keep the last bend on the approach side of each dungeon arch.
                if(winding){
                    auto approach=[&](int site,int n){
                        if(site!=7&&!(site==6&&(k&1)))return;
                        const float sign=node[site].y<0?-1.f:1.f;
                        if((node[n].y-node[site].y)*sign>-5.f)node[n].y=node[site].y-5.f*sign;
                    };
                    approach(path.a,pivot);approach(path.b,pivot+1);
                }
                for(int n:{pivot,pivot+1})if(node[n].x>25)node[n].x=25;
            }
            for(int j=0;j<3;++j){
                int u=j==0?path.a:pivot+j-1,v=j==2?path.b:pivot+j;
                V axis={node[v].x-node[u].x,node[v].y-node[u].y};
                const float d2=axis.x*axis.x+axis.y*axis.y;
                const float width=i==3?7.f:path.radius+1.15f+(draw(7)-2)*.8f;
                spans[i*3+j]={u,v,width*(wide?(i>=4?1.32f:i==3?1.f:1.11f):1.f),axis,1.f/d2};
            }
        }
        // The flooded vault and the crypt continue beyond the forest paths.
        // The entry court and the gallery are physical parts of this map.
        for(int site:{6,7}){
            const int entry=29+2*(site-6);
            node[entry]=node[site];
            node[entry+1]=node[entry];
            const float dir=node[site].y<0?-1.f:1.f;
            node[entry+1].x+=draw(2)?5.f:-5.f;
            node[entry+1].y+=dir*(wide?20.f:15.f);
            node[site].y+=dir*(wide?44.f:32.f);
            if(wide){
                Act key{};key.plan=uint8_t(k);key.terrain=0x6feb;
                if(secretHall(key,site)){
                    auto& room=annex[site-6];
                    room={node[entry+1],6.f};
                    room.p.x+=node[entry+1].x>node[entry].x?16.f:-16.f;
                }
            }
            sites[site].p=node[site];
            for(int j=0;j<30;++j){
                if(spans[j].a==site)spans[j].a=entry;
                if(spans[j].b==site)spans[j].b=entry;
            }
            for(int j=0;j<2;++j){
                const int u=entry+j,v=j?site:entry+1;
                V axis={node[v].x-node[u].x,node[v].y-node[u].y};
                spans[entry+1+j]= {u,v,wide?(j?6.7f:7.6f):(j?5.4f:6.25f),axis,1.f/(axis.x*axis.x+axis.y*axis.y)};
            }
        }
        if(winding){
            // Opposite exits from the quay and independent approaches to the gate.
            // The final path closes the outer bank, away from the central ford.
            auto ford=[&](int u,int v,float side){
                const int mid=33+(spanCount-34)/2;
                V p=node[u],q=node[v];
                float x=q.x-p.x,y=q.y-p.y,d=std::sqrt(x*x+y*y);
                node[mid]={(q.x+p.x)*.5f-side*y/d,(q.y+p.y)*.5f+side*x/d};
                if(node[mid].x>22)node[mid].x=22;
                for(int j=0;j<2;++j){
                    const int l=j?mid:u,h=j?v:mid;
                    V axis={node[h].x-node[l].x,node[h].y-node[l].y};
                    const float len=axis.x*axis.x+axis.y*axis.y;
                    spans[spanCount++]={l,h,mid==35?5.8f:8.2f,axis,1.f/len};
                }
            };
            ford(0,2,-bank*(15.f+draw(13)));
            ford(1,3,bank*(12.f+draw(14)));
            // The flooded hollow (29) is a portal. Keep incoming bends on its landward side.
            ford(29,8,bank*(7.f+draw(10)));
        }
        if(braided){
            // A ford links the inner bends, two reed islands offer routes
            // around the banks, and the old crypt gets a second way out.
            // Every join is a graph vertex, including for pursuing enemies.
            auto path=[&](int from,int to,float width){
                V d={node[to].x-node[from].x,node[to].y-node[from].y};
                spans[spanCount++]={from,to,width,d,1.f/(d.x*d.x+d.y*d.y)};
            };
            node[36]={-56.f+draw(16),float(draw(13)-6)};
            path(11+draw(2),36,4.45f);
            path(36,13,5.25f);
            path(36,34,4.8f);
            node[37]={-183.f+draw(12),bank*(64.f+draw(22))};
            path(9+draw(2),37,3.85f);
            path(37,5,5.25f);
            node[38]={-176.f+draw(18),-bank*(93.f+draw(21))};
            path(33,38,4.8f);
            path(38,29,3.75f);
            node[39]={1.f+draw(21),bank*(66.f+draw(28))};
            path(31,39,5.35f);
            path(39,draw(2)?3:34,4.45f);
            // Sometimes the creek runs on to a hunt, sometimes it drains
            // into the orchard. No shortcut past the final gate.
            if(draw(2))path(36,8,3.65f);
            else path(37,21,3.65f);
        }
        if(area>=3){
            // The last door and its causeway remain in the same space.
            // Shape the intermediate crossings, including the passage
            // into the side chamber, before baking any footing or cost.
            const float bow[]={0,0,0,6,0,-7,11,-4,9,-10,4,12};
            const float throat[]={1,1,1,1.15f,.83f,.93f,1.11f,.86f,.93f,.8f,.75f,.62f};
            for(int j=9;j<FenNodes;++j){
                if((j>=15&&j<=16)||j==29||j==31)continue;
                auto& bend=node[j];
                if(j==30||j==32){
                    const float old=bend.x;
                    bend.x+=bow[area]*(j==30?-1.f:1.f)*.46f;
                    auto& wing=annex[(j-30)/2];
                    if(wing.radius)wing.p.x+=bend.x-old;
                }else if(area==4||area==7||area==10){
                    if(bend.x<16){
                        bend.x=std::round(bend.x/8.f)*8.f+(j%3)*.24f;
                        bend.y=std::round(bend.y/8.f)*8.f-(j%4)*.39f;
                    }
                }else if(bend.x<15) bend.y+=bow[area]*((j%5)-2)*.45f;
            }
            for(int j=0;j<spanCount;++j){
                auto& e=spans[j];
                if(j>=9&&j<=11)continue;
                e.axis={node[e.b].x-node[e.a].x,node[e.b].y-node[e.a].y};
                const float d2=e.axis.x*e.axis.x+e.axis.y*e.axis.y;
                e.inverse=d2>.0001f?1.f/d2:0.f;
                // The middle spans carry interactions up to three metres
                // off-axis. Allow the body radius and sampled shore as well.
                const float minimum=j<30&&j%3==1&&j!=1?3.95f:3.45f;
                const float width=e.radius*throat[area];
                e.radius=width>minimum?width:minimum;
            }
        }
        placeBuildings(k);
        // Solve costs once, never per frame or per network seat.
        for(int site=0;site<SiteCount;++site){
            auto& cost=costs[site];
            for(auto& n:cost)n=1.e5f;
            cost[site]=0;
            for(int pass=0;pass<FenNodes;++pass){
                bool changed=false;
                for(const auto& e:roads()){
                    const float length=std::sqrt(1.f/e.inverse);
                    if(cost[e.a]>cost[e.b]+length){cost[e.a]=cost[e.b]+length;changed=true;}
                    if(cost[e.b]>cost[e.a]+length){cost[e.b]=cost[e.a]+length;changed=true;}
                }
                if(!changed)break;
            }
        }
    }
};
inline const FenLayout& land(const Act& a){
    struct Book {
        FenLayout plans[1276+ProvinceKeys]{};
        Book(){
            for(int k=0;k<1276+ProvinceKeys;++k){
                auto& m=plans[k];
                for(int i=0;i<SiteCount;++i)m.sites[i]=SitesAct[i];
                int j=0;
                for(auto road:PathsAct)m.paths[j++]=road;
                if(!k)continue;
                if(k>=1276){
                    m.weave(provincePlan(k-1276),true,true,true,(k-1276)/ProvinceRoutes);
                    continue;
                }
                if(k>255){m.weave(1+(k-1)%255,k>510,k>765,k>1020);continue;}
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
    const int key=provinceKey(a);
    if(key>=0)return book.plans[1276+key];
    return book.plans[a.plan+(braidedFen(a)?1020:windingFen(a)?765:wideFen(a)?510:wildFen(a)?255:0)];
}
inline bool usableProvince(const Act& a){
    if(provinceKey(a)<0)return false;
    const auto& map=land(a);
    for(const auto& p:map.node)
        if(!(p.x>-205&&p.x<109&&p.y>-218&&p.y<218))return false;
    for(const auto& e:map.roads())if(!(e.inverse>0&&e.radius>=3.4f))return false;
    for(int j=0;j<SiteCount;++j)if(!(map.costs[j][0]<1.e5f))return false;
    return true;
}
inline void chooseProvince(Act& a,int area,uint32_t layout){
    if(area<0||area>=ProvinceCount)return;
    setProvince(a,area*ProvinceRoutes+int(layout%ProvinceRoutes));
    // Exactly one pre-certified fallback per place. Never reroll the seed.
    if(!usableProvince(a))setProvince(a,area*ProvinceRoutes+ProvinceRoutes-1);
}
inline uint8_t fenPlan(uint32_t seed){
    seed^=seed>>16;seed*=0x7feb352du;seed^=seed>>15;
    return uint8_t(1+seed%255);
}
// Use the same unmodified run seed at every seat. No combat RNG is consumed.
inline int rolledCrossing(uint32_t seed){return 1+(fenPlan(seed)-1)%3;}
inline bool drownedVault(const Act& a){return (a.plan&1)!=0;}
inline float marchReach(const Act& a,int site){
    return site>=1&&site<=3?land(a).sites[site].radius+1.f:marchReach(site);
}
inline bool dungeon(const Act& a,int site){return wildFen(a)&&(site==7||(site==6&&drownedVault(a)));}
inline float objectiveXP(const Act& a,int site){
    if(site<=0||site>=SiteCount||site==4)return 0;
    if(!wildFen(a))return ActXPScale*(site==6?6:site>4?22:18);
    if(site==6)return ActXPScale*(dungeon(a,site)?30:8);
    return ActXPScale*(site>4?34:14);
}
inline int hallStep(const Act& a,int site){
    if(!dungeon(a,site))return 2;
    const int flags=a.beat[5]>>(2*(site-6));
    return !(flags&1)?0:!(flags&2)?1:2;
}
inline V chamber(const Act& a,int site,int depth){
    return depth>=2?land(a).sites[site].p:land(a).node[29+2*(site-6)+depth];
}
// Three principal roads, and four of the six alternative roads per plan.
// The short final approach belongs entirely to the guardian.
inline int roadside(const Act& a,int lane){
    if(!wildFen(a)||lane==3||(lane>=4&&(lane+a.plan)%3==0))return -1;
    return (lane+a.plan/3)%3;
}
inline V roadsidePoint(const Act& a,int lane){
    const auto& m=land(a);
    const auto& e=m.spans[lane*3+1];
    return {m.node[e.a].x+e.axis.x*.56f,m.node[e.a].y+e.axis.y*.56f};
}
inline int roadsideFlag(int lane){return 1<<(lane+4);}
inline bool cryptKeeper(const Act& a){return (a.plan&2)!=0;}
inline float fenRadius(const Act& a,int site){
    return site==6&&drownedVault(a)?6.25f:actRadius(site);
}
// Road supplies are per traveller. beat[0] holds seven personal bits.
// beat[8] is the shared ambush mask (that guardian has no assault waves).
inline int supplyCount(const Act& a){return wideFen(a)?2+(a.plan/4)%3:a.plan?3+a.plan%5:0;}
inline bool glade(const Act& a,int i){return wideFen(a)&&i==(a.plan/17)%supplyCount(a);}
inline bool haunted(const Act& a,int i){return a.plan&&(i+a.plan/5)%supplyCount(a)<1+(a.plan/11)%3;}
inline V supplyAt(const Act& a,int i){
    const auto& map=land(a);
    if(braidedFen(a)&&glade(a,i))return map.node[37+(a.plan/5)%3];
    constexpr int roads[]={1,2,4,5,6,7,8};
    const int route=roads[(i*3+a.plan)%7];
    if(wildFen(a)){
        // A pocket behind the reeds, away from the line between landmarks.
        const auto& e=map.spans[3*route+1];
        const auto p=map.node[e.a];
        const float offset=(e.radius-1.1f)*std::sqrt(e.inverse)*((a.plan+i)%2?1.f:-1.f);
        return {p.x+.48f*e.axis.x-e.axis.y*offset,p.y+.48f*e.axis.y+e.axis.x*offset};
    }
    const auto& path=map.paths[route];
    const V p=map.sites[path.a].p,q=map.sites[path.b].p;
    const float k=.42f+.04f*((a.plan+i)%5);
    return {p.x+(q.x-p.x)*k,p.y+(q.y-p.y)*k};
}
inline bool objectiveOpen(const Act& a,int site){
    if(site<2||site>4)return true;
    if(windingFen(a)){
        if(site==2)return true;
        if(site==3)return (a.done&6)==6;
    }
    return (a.done&(1<<(site-1)))!=0;
}
inline int nearestObjective(const Act& a,V from){
    if(windingFen(a)&&!(a.done&6)){
        const auto& map=land(a);
        auto distance=[&](int site){
            const float dx=map.node[site].x-from.x,dy=map.node[site].y-from.y;
            return dx*dx+dy*dy;
        };
        return distance(2)<distance(1)?2:1;
    }
    int goal=1;while(goal<4&&(a.done&(1<<goal)))++goal;
    return goal;
}
inline bool gateOpen(const Act& a){return (a.done&8)&&a.next[3]<=0;}
bool onTrail(const Act& act,V point,float margin=0);
V marchWaypoint(const Act& act,V from,int site);
V cryptTrap(const Act& a,int lane);
struct Run;
void beginAct(Run& r,int seat=0,int study=0);
enum class GroveKind : uint8_t { Cedar, Willow, Dead, Lodge, Headstone, Rampart };
struct GroveObject { FenFooting box; GroveKind kind; float size,yaw; int next; };
std::span<const GroveObject> groveObjects(const Act& a);
float crossingDepth(const Act& a,V p);
V crossingGuide(const Act& a,V from,V goal);
uint16_t expeditionPiece(const Run& r,int site,int& index);
int actSource(int site);

inline V hiddenRoom(const Act& a,int site){return land(a).annex[site-6].p;}
#include "EncounterDeck.h"
