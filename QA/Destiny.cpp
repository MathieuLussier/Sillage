#include "Flight.cpp"
#include <cassert>
#include <iostream>
using namespace flight;
static Team team;
static Run testRun;
static Profile record;
static Collection book;
static int heroes[]={8,0,1,5};

static int lane(const Run& r,int ending){
    if(r.vault.room)return 0;
    if(ending>=4&&roadCount(r)==3)return 2;
    if(r.wave==10)return ending==2;
    if(r.wave==1)return ending==2;
    if(r.wave==3)return ending==3||ending==5;
    if(r.wave==6)return ending==5;
    return encounter(r,0)==3;
}
static void verifyPath(int size,int tier,int ending){
    auto& r=size==1?testRun:team.world;
    if(size==1)start(r,record,912+ending,8);
    else {team=Team{};team.begin(912+ending,heroes);}
    embark(r,tier);
    if(size>1)team.deal();
    int decisions=0,shops=0,marks=0;
    for(int frame=0;frame<108000&&!r.route.ending;++frame){
        // The raw world holds a bit per player for power hits. Only per-seat views are save payloads.
        if(size==1)assert(valid(r));
        if(r.reward||r.route.choosing){
            bool road=r.route.choosing!=0;
            bool trade=r.gift==Caravan;
            decisions+=road&&!r.vault.room;
            shops+=trade;
            for(int seat=0;seat<size;++seat){
                int vote=road?lane(r,ending):trade?(seat+shops)%3:0;
                if(size==1){
                    if(road)takeRoad(r,vote);else choose(r,vote);
                }else{
                    assert(team.vote(seat,team.turn,vote));
                    assert(!team.vote(seat,team.turn,0));
                }
            }
            if(size>1)team.resolve();
        }
        r.hp=r.maxHp;
        if(size==1){
            auto in=autopilot(r);in.skill=true;step(r,in);
        }else{
            for(int seat=0;seat<size;++seat){
                team.view(seat,testRun);
                assert(valid(testRun)&&testRun.route.tier==tier);
                team.heroes[seat].hp=team.heroes[seat].maxHp;
                team.controls[seat]=autopilot(testRun,seat);
                team.controls[seat].skill=frame%300==156;
            }
            team.tick((1<<size)-1);
        }
        // Restore hero health, leave enemy HP, clocks, waves and rituals untouched.
        for(int j=0;j<r.nEnemies;++j)marks+=markedFoe(r,r.enemies[j]);
    }
    if(size>1)team.view(0,testRun);
    assert(valid(testRun)&&r.route.ending==ending&&r.route.completed==10&&decisions==10);
    assert(shops==(ending==2?0:3));
    if(tier||ending>=4)assert(marks);
    if(size>1&&shops){
        assert(team.heroes[0].route.sigils!=team.heroes[1].route.sigils);
        for(int seat=0;seat<size;++seat)assert(!vouchers(team.heroes[seat].route));
    }
    recordVictory(book,r);auto saved=book.endings;
    recordVictory(book,r);assert(saved==book.endings);
    assert(unlocked(book)>=lower(tier+1,3));
    std::cout<<"PASS players="<<size<<" ascension="<<tier<<" ending="<<ending
             <<" shops="<<shops<<" drops="<<r.drops<<" kills="<<r.kills<<" elapsed="<<r.seconds<<std::endl;
}
// These samples play without HP restoration. They establish reachability with
// different loadouts, not win rates for human players.
static void naturalRuns(){
    for(int progress:{0,1,2})for(int tier:{0,1,2,3}){
        int wins=0,furthest=0;
        for(int id=0;id<NPilots;++id){
            auto& r=testRun;
            Training kit{};
            if(progress==2)kit={(1u<<NMeta)-1,15,4};
            if(progress==1)kit={0x15555,3,2};
            startTrained(r,kit,1537,id);
            if(progress)for(int i=0;i<Slots;++i)r.gear.pieces[i]=makePiece(1+i/4,progress==2?17:9);
            assert(valid(r));
            embark(r,tier);
            for(int frame=0;frame<72000&&!r.dead&&!r.route.ending;++frame){
                if(r.reward)choose(r,r.gift==Caravan&&r.wave==6?1:0);
                if(r.route.choosing)takeRoad(r,lane(r,1));
                auto in=autopilot(r);
                in.skill=r.nEnemies>0&&frame%60==0;
                step(r,in);
            }
            assert(valid(r));
            wins+=r.route.ending!=0;
            furthest=higher(furthest,r.route.completed);
        }
        std::cout<<"Unassisted HP bots progress="<<progress<<" tier="<<tier<<" wins="<<wins<<"/9 furthest="<<furthest<<std::endl;
    }
}
static void verifyConsequences(){
    auto& r=testRun;
    auto guard=[&](int fort,int tier){
        start(r,record,193,0);embark(r,tier);
        r.wave=4;r.route.trail[0]=1;r.route.trail[2]=fort;
        takeRoad(r,0);r.route.event=0;
        r.shield=0;openingBuffs(r);
        r.waiting=2;r.serial=7;spawn(r,0,{8,0});
        return r.enemies[0].maxHp;
    };
    auto base=guard(1,0);
    assert(r.shield==12&&!markedFoe(r,r.enemies[0]));
    auto lost=guard(2,0);
    assert(!r.shield&&std::abs(lost/base-1.2f)<.001f);
    assert(guard(2,2)>lost);
    auto& foe=r.enemies[0];
    assert(markedFoe(r,foe));
    foe.age=3.999f;foes(r,Dt);
    assert(r.nShots==6);
    foe.hp=0;defeat(r);
    assert(r.nEnemies==0&&r.nZones==1&&r.zones[0].kind==Blast&&r.zones[0].time>=1.3f);
    r.hp=10;r.route.trail[5]=2;heal(r,20);
    assert(std::abs(r.hp-16.5f)<.001f);
    // An offline slot must pay exactly once, even if a delayed choice arrives.
    team=Team{};team.begin(54,heroes);
    auto& w=team.world;embark(w,2);w.wave=3;w.route.trail[0]=1;
    takeRoad(w,0);team.tick(3);
    assert(w.gift==Caravan);
    auto round=team.turn;
    assert(team.vote(0,round,0));team.resolve();
    auto old=team.heroes[1].route.sigils;
    assert((team.automatic&2)&&!team.vote(1,round,1));
    team.tick(1);team.tick(3);team.view(1,r);
    assert(valid(r)&&r.route.sigils==old&&r.gift!=Caravan);
    std::cout<<"PASS fort damage scaling, shield, hostile volley, death warning, healing curses, offline merchant timeout"<<std::endl;
}
int main(){
    static_assert(offsetof(Run,act)==56796&&offsetof(Run,rules)==56692&&offsetof(Journey,trail)==16);
    assert(!unlocked(book));
    for(int i=1;i<=3;++i){
        start(testRun,record,379,0);embark(testRun);testRun.route.flags=0;
        for(int j=0;j<10;++j)testRun.route.trail[j]=i==3?1+j%2:i;
        assert(valid(testRun)&&conclusion(testRun.route)==i&&roadCount(testRun)==2);
    }
    for(int tier=0;tier<4;++tier){
        assert(unlocked(book)==tier);
        for(int size:{1,2,3,4})verifyPath(size,tier,tier==0?size==1?1:size==2?2:3:(size+tier)%2?4:5);
    }
    assert((book.endings&0xf3eu)==0xf3eu);
    int count[3]{};
    team=Team{};team.begin(123,heroes);
    auto& w=team.world;
    for(int n=0;n<6000;++n){
        embark(w);w.wave=4;w.route.trail[0]=w.route.trail[2]=1;w.route.trail[1]=2;team.deal();
        assert(team.options(0)==3);
        assert(team.vote(0,team.turn,2)&&team.vote(1,team.turn,2)&&team.vote(2,team.turn,0));
        assert(!team.vote(3,team.turn,3)&&!team.vote(3,team.turn-1,0));
        team.resolve();++count[w.route.trail[3]-1];
    }
    assert(!count[1]&&count[2]>3800&&count[2]<4200);
    std::cout<<"PASS ballot distribution "<<count[0]<<" / "<<count[1]<<" / "<<count[2]<<std::endl;
    int previous=0;
    for(int tier=0;tier<=3;++tier){
        int best=0;
        for(int i=1;i<=10000;++i){
            int slot,base;
            auto item=spoils(i,i,2,slot,tier),orig=spoils(i,i,2,base);
            auto blade=treasure(i,i,2,tier);
            assert(slot==base&&validPiece(item,gearSlotOf(slot))&&roll(item)>=roll(orig)&&roll(blade)>=roll(treasure(i,i,2)));
            if(tier)assert(grade(item)>=(tier>1?2:1));
            // The Act I blade draw improves each tail with Curse. There
            // is no minimum rarity. Bit 15 is the fifth grade.
            assert(grade(blade)==(roll(blade)-3)/4);
            best+=grade(blade)==4;
        }
        assert(best>previous);previous=best;
        std::cout<<"PASS equipment samples 10000 tier="<<tier<<" legendary="<<best<<std::endl;
    }
    start(w,record,42,0);embark(w,2);w.wave=3;w.route.trail[0]=1;takeRoad(w,0);
    step(w,{});assert(w.gift==Caravan&&valid(w));
    choose(w,0);assert(valid(w)&&w.route.sigils==1);
    step(w,{});assert(w.gift!=Caravan&&valid(w));
    w.route.sigils=3;assert(!valid(w));w.route.sigils=1;w.route.tier=4;assert(!valid(w));
    verifyConsequences();
    naturalRuns();
    std::cout<<"PASS invalid states, old endings, one-time receipts and tier progression"<<std::endl;
}
