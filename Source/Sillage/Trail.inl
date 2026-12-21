#include "Crossing.inl"
// The legacy walkable surface is the union of the site disks and the road capsules.
// Projection uses the nearest bank, avoiding jumps to another branch.
static V closestTrail(const Act& act,V point,float margin,bool& inside){
    if(crossing(act)){
        if(crossingDepth(act,point)>=margin){inside=true;return point;}
        // Recover near the same shore when an actor appears just inside water.
        V q=point;
        for(int i=0;i<10;++i){
            const float depth=crossingDepth(act,q);
            if(depth>=margin)return q;
            const V slope{crossingDepth(act,q+V{.3f,0})-crossingDepth(act,q-V{.3f,0}),
                          crossingDepth(act,q+V{0,.3f})-crossingDepth(act,q-V{0,.3f})};
            if(len2(slope)<.0001f)break;
            q=q+normal(slope)*lower(4.f,margin-depth+.04f);
        }
    }
    V best=point;
    float bestGap=1.e20f;
    auto testBank=[&](V centre,float radius){
        radius-=margin;
        if(radius<=0)return false;
        const V d=point-centre;
        const float d2=len2(d);
        if(d2<=radius*radius){inside=true;return true;}
        const float dist=std::sqrt(d2);
        if(dist-radius<bestGap){
            bestGap=dist-radius;
            best=centre+d*((wildFen(act)?higher(0.f,radius-.0002f):radius)/dist);
        }
        return false;
    };
    for(const auto& site:land(act).sites)if(testBank(site.p,site.radius))return point;
    if(wildFen(act)){
        auto& map=land(act);
        for(int h:{0,1}){
            const auto& room=map.annex[h];
            if(room.radius==0)continue;
            if(testBank(room.p,room.radius))return point;
            const V origin=map.node[30+2*h],delta=room.p-origin;
            const float t=lower(1.f,higher(0.f,dot(point-origin,delta)/len2(delta)));
            if(testBank(origin+delta*t,3.6f))return point;
        }
        for(const auto& arc:map.roads()){
            V a=map.node[arc.a];
            float t=lower(1.f,higher(0.f,dot(point-a,arc.axis)*arc.inverse));
            if(testBank(a+arc.axis*t,arc.radius))return point;
        }
        return best;
    }
    for(const auto& road:land(act).paths){
        V a=land(act).sites[road.a].p,d=land(act).sites[road.b].p-a;
        const float t=lower(1.f,higher(0.f,dot(point-a,d)/len2(d)));
        if(testBank(a+d*t,road.radius))return point;
    }
    for(int i=1;i<4;++i){
        const V a=Backwater[i-1],d=Backwater[i]-a;
        const float t=lower(1.f,higher(0.f,dot(point-a,d)/len2(d)));
        if(testBank(a+d*t,FordRadius))return point;
    }
    return best;
}
#include "Buildings.inl"
bool onTrail(const Act& act,V point,float margin){
    bool inside=false;
    if(crossing(act))inside=crossingDepth(act,point)>=margin;
    else closestTrail(act,point,margin,inside);
    return inside&&(margin<0||!inFooting(act,point,margin));
}
// Intersect with the full thickness of the curtain wall, not just the
// destination. A blink and a 60 Hz step must agree at either door jamb.
static bool crossesCurtain(const Act& act,V from,V to,float margin){
    V a=from-Portcullis,b=to-Portcullis;
    if(a.x>b.x){const auto tmp=a;a=b;b=tmp;}
    const float thick=WallDepth+margin-.0001f;
    if(b.x<=-thick||a.x>=thick)return false;
    const float slope=b.x-a.x>.00001f?(b.y-a.y)/(b.x-a.x):0;
    const float y0=a.y+slope*higher(0.f,-thick-a.x);
    const float y1=b.y-slope*higher(0.f,b.x-thick);
    if(lower(y0,y1)>WallSpan+margin||higher(y0,y1)<-WallSpan-margin)return false;
    return !gateOpen(act)||higher(std::abs(y0),std::abs(y1))>GateHalfWidth-margin+.0001f;
}
bool crossesWall(const Act& act,V from,V to,float margin){
    return crossesCurtain(act,from,to,margin)||buildingHit(act,from,to,margin).blocked;
}
#include "CrossingPaths.inl"
// Guide the next leg along a traversable road. In particular, from the ford
// the direct bearing to the next relay points across water. Never reveal the
// hidden path to someone travelling along the main road.
V marchWaypoint(const Act& act,V from,int site){
    if(crossing(act))return crossingGuide(act,from,land(act).sites[site].p);
    constexpr int Ford=SiteCount, Gate=Ford+3, N=Gate+1;
    auto pos=[&](int i){return i<SiteCount?land(act).sites[i].p:i==Gate?Portcullis:Backwater[i-Ford];};
    auto clear=[&](V target){
        if(crossesWall(act,from,target,.4f))return false;
        const V delta=target-from;
        const int samples=1+int(std::sqrt(len2(delta))*(wildFen(act)?.75f:2.f));
        for(int j=1;j<=samples;++j)
            if(!onTrail(act,from+delta*(float(j)/samples),.35f))return false;
        return true;
    };
    const V destination=pos(site);
    if(wildFen(act)){
        const auto& map=land(act);
        if(site==4&&!gateOpen(act)&&from.x>25.f&&std::abs(from.y-Portcullis.y)<5.f)return Portcullis;
        // Both ends of a capsule are reachable from every point inside it.
        // Bank clearance excludes phantom shortcuts across a thin inlet.
        float score=1.e6f;
        V best=destination;
        auto visit=[&](int n){
            const V v=map.node[n];
            float d2=len2(from-v);
            if(d2<.09f&&n!=site)return;
            float cost=map.costs[site][n]+std::sqrt(d2);
            if(cost>=score-.0001f||crossesWall(act,from,v,.4f))return;
            score=cost;best=v;
        };
        if(len2(from-destination)<=sq(map.sites[site].radius)&&!crossesWall(act,from,destination,.4f))return destination;
        for(const auto& arc:map.roads()){
            V d=from-map.node[arc.a];
            float t=lower(1.f,higher(0.f,dot(d,arc.axis)*arc.inverse));
            if(len2(d-arc.axis*t)>sq(arc.radius-.39f))continue;
            visit(arc.a);visit(arc.b);
        }
        for(int n=0;n<SiteCount;++n)if(len2(from-map.node[n])<=sq(map.sites[n].radius-.39f))visit(n);
        if(score==1.e6f){
            for(int n=0;n<FenNodes;++n)if(clear(map.node[n]))visit(n);
        }
        return best;
    }
    if(clear(destination))return destination;
    float remaining[N];
    for(auto& cost:remaining)cost=10000;
    remaining[site]=0;
    auto link=[&](int a,int b){
        const float span=std::sqrt(len2(pos(a)-pos(b)));
        remaining[a]=lower(remaining[a],remaining[b]+span);
        remaining[b]=lower(remaining[b],remaining[a]+span);
    };
    for(int pass=0;pass<N;++pass){
        for(auto road:land(act).paths)if(road.b!=4)link(road.a,road.b);
        link(3,Gate);link(Gate,4);
        link(1,Ford);link(Ford,Ford+1);link(Ford+1,Ford+2);link(Ford+2,6);
    }
    V best=destination;
    float score=10000.f;
    for(int i=0;i<N;++i){
        if(i==6&&site!=6)continue;
        const float dist=std::sqrt(len2(pos(i)-from));
        if(dist<.6f||dist+remaining[i]>=score||!clear(pos(i)))continue;
        score=dist+remaining[i];best=pos(i);
    }
    if(site==4&&!gateOpen(act)&&from.x>land(act).sites[3].p.x-1&&std::abs(from.y-Portcullis.y)<5)return Portcullis;
    return best;
}
static V walkBanks(const Run& r,V from,V point,float margin){
    bool inside=false;
    V to=point;
    if(crossing(r.act)){
        // Sweep even when both ends of an evasive step are dry. At the
        // first wet sample slide the unused distance along the bank.
        const auto& g=crossingLand(r.act);
        const V d=point-from;
        if(g.depth(from)<margin-.001f)return closestTrail(r.act,point,margin,inside);
        const int steps=1+int(std::sqrt(len2(d))/.32f);
        V ok=from;
        for(int j=1;j<=steps;++j){
            const V q=j==steps?point:from+d*(float(j)/steps);
            if(g.depth(q)>=margin){ok=q;continue;}
            V bad=q;
            for(int k=0;k<9;++k){
                const V mid=(ok+bad)*.5f;
                if(g.depth(mid)>=margin)ok=mid;else bad=mid;
            }
            const V axis=side(normal({g.depth(ok+V{.24f,0})-g.depth(ok-V{.24f,0}),
                                      g.depth(ok+V{0,.24f})-g.depth(ok-V{0,.24f})}));
            // Cap the tangent at contact to avoid cutting a second corner.
            to=ok;
            for(float f:{1.f,.5f,.25f}){
                V end=ok+axis*std::clamp(dot(axis,point-ok)*f,-.29f,.29f);
                if(g.depth(end)>=margin){to=end;break;}
            }
            break;
        }
    }else to=closestTrail(r.act,point,margin,inside);
    const float depth=WallDepth+margin,gap=GateHalfWidth-margin;
    if(!gateOpen(r.act)&&to.x>Portcullis.x-depth&&(wildFen(r.act)||to.y>-17.5f)){
        // Also recover early-alpha saves made beyond the locked gate.
        to.x=Portcullis.x-depth;
    }else if(crossesCurtain(r.act,from,to,margin)){
        const float start=from.x-Portcullis.x;
        if(std::abs(start)>=depth-.0002f)
            to.x=Portcullis.x+(start<0?-depth:depth);
        else if(gateOpen(r.act)&&std::abs(from.y-Portcullis.y)<=gap+.0001f)
            to.y=Portcullis.y+lower(gap,higher(-gap,to.y-Portcullis.y));
        else to.x=Portcullis.x-depth;
    }else return to;
    // Slide along THIS face if it ends on the bank. Nearest-point projection
    // here can silently choose the opposite island and tunnel around a wall.
    if(!onTrail(r.act,to,margin)){
        float good=Portcullis.y,bad=to.y;
        for(int i=0;i<12;++i){
            const float mid=.5f*(good+bad);
            if(onTrail(r.act,{to.x,mid},margin))good=mid;
            else bad=mid;
        }
        to.y=good;
    }
    return to;
}
V walkRoom(const Run& r,V from,V point,float margin){
    if(!r.act.active)return constrainRoom(r,point,margin);
    if(!wildFen(r.act))return walkBanks(r,from,point,margin);
    V to=point;
    // A correction may start in masonry. Recover on the nearest dry face.
    if(inFooting(r.act,from,margin))return outsideBuildings(r.act,from,margin);
    for(int face=0;face<2;++face){
        // Test the intended ray first. Projecting a blink endpoint out of
        // water can otherwise shift it onto a different bank behind a wall.
        auto hit=buildingHit(r.act,from,to,margin);
        if(!hit.blocked){
            const auto dry=walkBanks(r,from,to,margin);
            if(dry.x==to.x&&dry.y==to.y)return to;
            to=dry;
            hit=buildingHit(r.act,from,to,margin);
            if(!hit.blocked)return to;
        }
        const V d=to-from;
        const V stop=from+d*higher(0.f,hit.when-.0004f/higher(.0004f,std::sqrt(len2(d))));
        if(!onTrail(r.act,stop,margin))return from;
        const V rest=to-stop;
        from=stop;
        to=stop+rest-hit.normal*dot(rest,hit.normal);
    }
    return from;
}
// Camera, HUD and protection share the authoritative clock. Never select
// a mini-boss, or take over an explorer's camera elsewhere in the act.
float guardianShot(const Run& r){
    if(!r.act.active||!(r.act.started&16)||(r.act.done&16)||len2(r.p-land(r.act).sites[4].p)>sq(17.f))return -1;
    for(int j=0;j<r.nEnemies;++j){
        const auto& e=r.enemies[j];
        if(e.type==20&&e.age<Entrance)return e.age;
    }
    return -1;
}
V cryptTrap(const Act& act,int lane){
    return land(act).sites[7].p+angle(Tau*lane/3.f)*4.65f;
}
bool canRetrieve(const Run& owner,const Act& map,int site){
    if(site<=0||site>=SiteCount||!(owner.loot.dropped&(1<<site)))return false;
    const V p=owner.loot.ground[site-1];
    return len2(p-owner.p)<=sq(LootReach)&&!crossesWall(map,owner.p,p,.08f);
}
bool moveLoot(Run& owner,const Act& map,uint32_t order){
    const int site=int(order&15u);
    auto& loot=owner.loot;
    if(!map.active||map.won()||owner.dead||owner.hp<=0||owner.reward||
       site<1||site>=SiteCount||site==4||((order>>5)&PersonalLoot::RevisionMask)!=loot.revision)return false;
    const int bit=1<<site;
    if(!(owner.act.taken&bit)||!(map.done&bit))return false;
    V& at=loot.ground[site-1];
    if(order&16u){
        if(!canRetrieve(owner,map,site))return false;
        loot.dropped&=~bit;at={};
    }else{
        if(loot.dropped&bit)return false;
        // Start next to the hero. Prefer a clear position accessible on foot
        // without changing any encounter cache or consuming the gameplay RNG.
        at=owner.p;
        for(int i=0;i<12;++i){
            const V candidate=owner.p+angle(Tau*((i*5+3)%12)/12.f)*1.95f;
            if(!onTrail(map,candidate,.4f)||crossesWall(map,owner.p,candidate,.4f))continue;
            bool clear=true;
            for(int k=1;k<SiteCount;++k)if((loot.dropped&(1<<k))&&
                len2(candidate-loot.ground[k-1])<sq(1.2f)){clear=false;break;}
            if(clear){at=candidate;break;}
        }
        loot.dropped|=bit;
    }
    loot.revision=(loot.revision+1u)&PersonalLoot::RevisionMask;
    return true;
}
// Receipt and gear are persisted in the same ledger record. No speculative
// pickup, duplicate conversion or auto-equip while an act is unfinished.
bool bankAct(const Run& r,Collection& book,Profile& profile,int& receipt){
    if(r.campaign.chapter||!r.act.won()||!r.route.ending||r.act.seat<0||r.act.seat>3)return false;
    int fresh=r.loot.held(r.act)&~receipt&510;
    if(!fresh)return false;
    for(int i=1;i<SiteCount;++i)if(fresh&(1<<i)){
        int slot=0;
        const auto item=expeditionPiece(r,i,slot);
        if(book.rack.deposit(slot,item,r.seed^(i*131u)^(r.act.seat*907u)))count(profile.coins,5);
        receipt|=1<<i;
    }
    return true;
}
int actSource(int site){return site==4?3:site==5||site==8?2:site==6||site==7?1:0;}
static uint16_t packGear(int house,int n);
// One deterministic roll for presentation, reconnect and banking. Preserve
// its slot, design and subgrade, including a natural legendary result.
uint16_t expeditionPiece(const Run& r,int site,int& index){
    const bool den=site==6&&twinsDen(r.act);
    const uint32_t rollSeed=r.campaign.chapter>1?r.seed^(uint32_t(r.campaign.chapter)*0x39bc19adu):r.seed;
    const auto item=actPiece(rollSeed,site,r.act.seat,index,r.route.tier,den?3:actSource(site),
                             r.act.legacyLoot(),r.act.quality[0]==1);
    if(den&&grade(item)<3)return packGear(design(item),roll(item)+4*(3-grade(item)));
    return item;
}
void beginAct(Run& r,int seat,int study){
    r.survey=Survey{};r.shards={};r.loot={};
    r.act={};r.act.active=true;r.act.terrain=0x6fed;r.act.plan=fenPlan(r.seed);r.act.seat=seat;
    if(study==RandomCrossing)study=rolledCrossing(r.seed);
    if(study>=1&&study<=3){
        r.act.terrain=uint16_t(ExpeditionBase+study);r.act.plan=CrossingPlan;
        if(r.campaign.id.live()){
            const int chapter=higher(int(r.campaign.chapter),1);
            chooseProvince(r.act,(chapter-1)*3+study-1,itinerary(r.seed,chapter).layout);
        }
        for(int k=0;k<5;++k)r.survey.factor[k]=ExpeditionFactors[k];
    }
    r.act.quality[0]=2; // 0 and 1 retain their original loot tables on resume.
    r.act.patrol=1.8f;
    r.route={};r.route.active=1;
    r.rules.challenge=0;r.wave=1;r.biome=0;
    r.p=land(r.act).sites[0].p+V{0,(seat==0?0.f:seat==1?-1.6f:seat==2?1.6f:3.2f)};
    r.survey.reveal(r.p);
    r.power.focus=r.p;
    r.act.offered=r.level;
    if(r.campaign.chapter<=1){
        r.need=(r.meta[7]?35.f:42.f)/(wideFen(r.act)?1.15f:1.f);
        r.rng=(r.seed^(uint32_t(seat)*0x9e3779b9U))|1u;
    }
    r.route.completed=r.campaign.cleared;
    for(int site=1;site<SiteCount;++site){
        int index=0;
        r.act.quality[site]=grade(expeditionPiece(r,site,index));
    }
}
