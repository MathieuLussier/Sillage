#pragma once
// Included inside flight, after the Act I terrain functions. Never spend combat
// RNG on a landmark, a family or a reward. Slot order is stable across seats.
inline int hallFamily(const Act& a,int site){
    if(!wideFen(a))return 0;
    const int roll=(a.plan/3+a.plan/11)&3;
    return site==7?roll:(roll+1+(a.plan/7)%3)&3;
}
inline bool secretHall(const Act& a,int site){
    return wideFen(a)&&dungeon(a,site)&&(a.plan+site)%3==0;
}
// beat[0] personal: 7 road finds, 5 tales, 2 side chambers, then
// 3 earned bits, 3 dealt bits and the current bonus source (2 bits).
// Old receipts keep their former value and cannot retroactively pay.
enum class Discovery { None, Tale, Hunt, Vault };
inline int discoveryBit(Discovery source){return source==Discovery::None?0:1<<(int(source)-1);}
inline int earnedDiscoveries(const Act& a){return (a.beat[0]>>14)&7;}
inline int dealtDiscoveries(const Act& a){return (a.beat[0]>>17)&7;}
inline bool awaitsDiscovery(const Act& a,Discovery source){
    return wideFen(a)&&source!=Discovery::None&&!(earnedDiscoveries(a)&discoveryBit(source));
}
inline Discovery siteDiscovery(const Act& a,int site){
    return dungeon(a,site)?Discovery::Vault:(site==5||site==8)?Discovery::Hunt:Discovery::None;
}
inline int outstanding(const Act& a){return earnedDiscoveries(a)&~dealtDiscoveries(a);}
inline int threeBits(int n){return (n&1)+((n>>1)&1)+((n>>2)&1);}
// Bit 22 is a personal, single-use redraw. Only the confirmation token
// changes, never the XP level, source receipt or next level's seed.
inline constexpr int Redrawn=1<<22;
inline bool redrawn(const Act& a){return wideFen(a)&&(a.beat[0]&Redrawn);}
inline int handNumber(const Act& a){return a.offered+threeBits(dealtDiscoveries(a))+int(redrawn(a));}
inline Discovery discovery(const Act& a){return Discovery((a.beat[0]>>20)&3);}
inline void earnDiscovery(Act& a,Discovery source){
    if(wideFen(a))a.beat[0]|=discoveryBit(source)<<14;
}
inline Discovery nextDiscovery(const Act& a){
    for(auto source:{Discovery::Tale,Discovery::Hunt,Discovery::Vault})
        if(outstanding(a)&discoveryBit(source))return source;
    return Discovery::None;
}
inline bool soundDiscoveries(const Act& a){
    const int shown=dealtDiscoveries(a),active=discoveryBit(discovery(a));
    return !(shown&~earnedDiscoveries(a))&&!(active&~shown);
}
// beat[5] shared: 14 road flags, 5 three-bit stages, 2 altar seat bits.
// beat[8] shared: 7 ambush flags, then the active quarry's low 24 UID bits.
// Stage 0 waits for consent, 1–3 track the objective, 6 and 7 are terminal.
inline int64_t encounterBeatLimit(const Act& a,int j){
    if(wideFen(a)){
        if(j==5||j==8)return 0x80000000u;
        if(!j)return 1u<<23;
    }
    return j==5&&wildFen(a)?16384u:128u;
}
inline int encounterCount(const Act& a){return wideFen(a)?3+(a.plan/2)%3:0;}
inline int encounterStage(const Act& a,int slot){return (a.beat[5]>>(14+slot*3))&7;}

enum FenTale {
    DrownedBell,BloodAltar,WispTrail,LastSurvivors,LostCemetery,ForbiddenRite,
    ElderHeart,GreatHunt,CursedChest,SilentHome,FalseNight,FallenChampion,TaleCount
};
inline int encounterFlag(int slot){return 1<<(7+slot);}
inline int chamberFlag(int site){return 1<<(12+site-6);}
// Three unused assault clocks and the unoccupied clearing cache. Keep
// Act byte-for-byte compatible with alpha.8. No time is carried to a new run.
template<class T> inline auto& encounterClock(T& a,int slot){
    constexpr int clocks[]={0,5,8};
    if(slot<3)return a.next[clocks[slot]];
    return slot==3?a.cache[0].x:a.cache[0].y;
}
inline float encounterDelay(const Act& a,int slot){return encounterClock(a,slot);}
inline int encounterTarget(const Act& a){return a.beat[8]>>7;}
inline float encounterHold(int kind){return kind==BloodAltar?1.25f:.38f;}
inline bool encounterDuel(int kind){return kind==GreatHunt||kind==FallenChampion;}
struct FenInvitation {
    int kind,road;
    V centre,axis;
    V at(float along,float across)const{
        return {centre.x+axis.x*along-axis.y*across,centre.y+axis.y*along+axis.x*across};
    }
};
// One departure visible from the main road. Other stakes are on distinct
// detours. The eclipse is rare. A hunt and champion never share a quarry id.
inline const FenInvitation& invitation(const Act& a,int slot){
    struct Deck {
        // Old saves keep their exact destinations. New bends have their own
        // geometry, independent of the cards dealt on the same layout.
        FenInvitation entry[766+ProvinceKeys][5]{};
        Deck(){
            for(int row=1;row<766+ProvinceKeys;++row){
                const int key=row-766;
                const int k=key<0?(row-1)%255+1:provincePlan(key);
                uint32_t rng=uint32_t(k)*0x9e3779b9u;
                auto draw=[&](int n){
                    rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
                    return int(rng%uint32_t(n));
                };
                int cards[]={DrownedBell,BloodAltar,WispTrail,LastSurvivors,LostCemetery,
                    ForbiddenRite,ElderHeart,draw(2)?GreatHunt:FallenChampion,CursedChest,SilentHome};
                int lanes[]={4,5,6,7,8,9};
                Act sample{};sample.active=true;sample.plan=uint8_t(k);sample.terrain=row>510?0x6fed:row>255?0x6fec:0x6feb;
                if(key>=0)setProvince(sample,key);
                const auto& layout=land(sample);
                const int night=draw(9)==0?draw(encounterCount(sample)):-1;
                for(int j=0;j<encounterCount(sample);++j){
                    auto& dest=entry[row][j];
                    const int drawn=draw(10-j);
                    dest.kind=night==j?FalseNight:cards[drawn];
                    cards[drawn]=cards[9-j];
                    if(!j)dest.road=1+draw(2);
                    else{
                        const int q=draw(7-j);
                        dest.road=lanes[q];lanes[q]=lanes[6-j];
                    }
                    const auto& e=layout.spans[dest.road*3+1];
                    const float inv=std::sqrt(e.inverse);
                    const V start=layout.node[e.a];
                    // Use the end of a bend, away from existing ambushes and
                    // supplies. All marks remain in the same walkable capsule.
                    const float room=key<3*ProvinceRoutes?1.5f:std::clamp(e.radius-3.95f,0.f,1.5f);
                    const float dir=draw(2)?1.f:-1.f,offset=draw(2)?room:-room;
                    for(int attempt=0;attempt<8;++attempt){
                        const float direction=(attempt&1)?-dir:dir,edge=(attempt&2)?-offset:offset;
                        dest.axis={direction*e.axis.x*inv,direction*e.axis.y*inv};
                        const float inset=attempt<4?.09f:.18f;
                        const float t=direction>0?inset:1-inset;
                        dest.centre={start.x+t*e.axis.x-dest.axis.y*edge,start.y+t*e.axis.y+dest.axis.x*edge};
                        auto close=[&](V p,float minDist){
                            const float x=p.x-dest.centre.x,y=p.y-dest.centre.y;
                            return x*x+y*y<minDist*minDist;
                        };
                        bool free=true;
                        for(int i=0;i<j;++i)if(close(entry[row][i].centre,12))free=false;
                        for(int i=0;i<supplyCount(sample);++i)if(close(supplyAt(sample,i),5))free=false;
                        if(free)break;
                    }
                }
            }
        }
    };
    static const Deck deck;
    const int key=provinceKey(a);
    return deck.entry[key>=0?766+key:a.plan+(braidedFen(a)?510:windingFen(a)?255:0)][slot];
}
inline int encounterKind(const Act& a,int slot){return invitation(a,slot).kind;}
// Only one hunt can own the shared quarry token. Other cursed coffers
// keep the three mine sequences even if another party starts a duel.
inline bool mimicChest(const Act& a,int slot){
    if(!braidedFen(a)||encounterKind(a,slot)!=CursedChest)return false;
    for(int j=0;j<encounterCount(a);++j)if(encounterDuel(encounterKind(a,j)))return false;
    return true;
}
inline bool mimicAwake(const Act& a){
    if(!braidedFen(a))return false;
    for(int j=0;j<encounterCount(a);++j)
        if(encounterStage(a,j)==4&&encounterKind(a,j)==CursedChest)return true;
    return false;
}
inline float taleInterval(const Act& a){return braidedFen(a)?5.5f:3.8f;}
inline float taleDwell(const Act& a,int kind){
    if(!braidedFen(a))return kind==ElderHeart?1.5f:kind==SilentHome?.72f:0;
    switch(kind){
        case WispTrail:return 1.25f;
        case LostCemetery:return 1.8f;
        case GreatHunt:return 1.6f;
        case SilentHome:return 2.f;
        case ElderHeart:return 3.f;
        default:return 0;
    }
}
inline V encounterPoint(const Act& a,int slot){return invitation(a,slot).centre;}
inline V encounterGoal(const Act& a,int slot){
    const auto& card=invitation(a,slot);
    const int step=encounterStage(a,slot);
    if(step>0&&step<6)switch(card.kind){
        case WispTrail:return card.at(4.f*step,step==2?1.4f:-1.4f);
        case LostCemetery:return card.at(step==3?6.f:2.f,step==3?0:step==1?-3.f:3.f);
        case ForbiddenRite:return step==3?card.at(8.f,0):card.at(step==1?5.f:1.f,step==1?-2.75f:2.75f);
        case ElderHeart:return card.at(step==1?3.f:0,step==1?1.7f:0);
        case GreatHunt:return card.at(step*3.f,step==1?-1.6f:1.6f);
        case SilentHome:return card.at(step==1?2.f:step==2?5.f:0,step==1?-2.f:step==2?2.f:0);
        default:break;
    }
    return card.centre;
}

inline float encounterRange(int kind){
    return kind==LastSurvivors?7.f:kind==DrownedBell||kind==FalseNight?6.f:kind==CursedChest?3.4f:1.45f;
}
inline bool quarryReleased(int kind,int stage){
    return (kind==FallenChampion&&stage==1)||(kind==GreatHunt&&stage==3)||(kind==CursedChest&&stage==4);
}
