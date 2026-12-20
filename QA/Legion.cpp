#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Run r;
static Team seats;

static void mass(int players){
    const int ids[]={8,6,4,2};
    seats.begin(662,ids);seats.enterAct();seats.count=players;seats.connected=(1<<players)-1;
    group=&seats;
    auto& w=seats.world;
    const V centre=land(w.act).sites[4].p;
    w.act.started=30;w.act.done=14;
    for(auto& h:seats.heroes)h.p=centre;
    personal(w,seats.heroes[0]);
    Enemy king{};king.type=20;king.p=centre;king.dir={1,0};
    wakeGuard(w,king);
    const int cap=34+players*2;
    assert(w.nEnemies==cap&&!w.act.live[4]&&valid(w));
    for(int i=0;i<w.nEnemies;++i){
        auto& e=w.enemies[i];
        assert(!e.type&&e.phase==1&&!w.act.origins[i]&&onTrail(w.act,e.p,.35f));
        hit(w,e,5000);assert(e.hp==e.maxHp);
        for(int j=0;j<i;++j)assert(len2(w.enemies[j].p-e.p)>1);
    }
    assert(!nearest(w,w.p));
    V at[MaxEnemies]{};
    for(int j=0;j<cap;++j)at[j]=w.enemies[j].p;
    for(int frame=0;frame<40;++frame)foes(w,Dt);
    for(int j=0;j<cap;++j)assert(!len2(at[j]-w.enemies[j].p));
    for(int frame=0;frame<65;++frame)foes(w,Dt);
    for(int j=0;j<cap;++j)assert(len2(at[j]-w.enemies[j].p)>0);
    const auto xp=w.xp,bank=w.rules.bank;
    for(int j=0;j<cap;++j)hit(w,w.enemies[j],1.e4f);
    defeat(w);
    assert(!w.nEnemies&&w.xp==xp&&w.rules.bank==bank&&!w.kills&&!w.coins);
    wakeGuard(w,king);assert(!w.nEnemies);
    graveLegion(w,king,true);assert(!w.nEnemies);
    king.phase=1;
    wakeGuard(w,king);assert(w.nEnemies==12+2*players);
    wakeGuard(w,king);assert(w.nEnemies==12+2*players);
    assert(w.enemies[0].r>.75f&&w.enemies[0].maxHp>w.enemies[4].maxHp*3);
    graveLegion(w,king,true);assert(w.nEnemies>12+2*players&&w.nEnemies<=cap);
    for(int call=0;call<8;++call){w.nEnemies=0;graveLegion(w,king,true);}
    assert(!w.nEnemies&&w.act.beat[4]==(16|6)&&w.xp==xp);
    std::printf("party %d: %d emerge, %d reserve, no reward loop\n",players,cap,12+2*players);
    group=nullptr;
}
static void arms(){
    for(int type=16;type<=18;++type){
        start(r,{},662,8);beginAct(r);
        int site=type==16?5:type==17?7:8;
        r.p=land(r.act).sites[site].p;
        assert(enlist(r,site,type,r.p+V{4,0}));
        auto& e=r.enemies[0];
        e.dir={-1,0};e.action=1;
        fenRuler(r,e);
        if(type==17){
            assert(r.nZones>=2&&r.zones[0].kind==Vortex&&r.zones[0].r>10);
            areas(r,Dt);assert(r.p.x>land(r.act).sites[site].p.x);
        }
        const float hp=e.hp;
        hit(r,e,100*hp);assert(e.hp>hp*.85f);
        e.hp=hp;
        for(int i=0;i<20;++i)hit(r,e,hp*.08f);
        assert(e.hp>0&&e.hp<hp*.89f);
        std::printf("type %d survives opening burst with %.1f%% hp\n",type,e.hp/hp*100);
        e.age=8;
        for(int i=0;i<20;++i)hit(r,e,hp*.08f);
        assert(e.hp<=0);
    }
    start(r,{},662,8);beginAct(r);
    r.p=land(r.act).sites[7].p;
    int cult=0;
    for(int j=0;j<9;++j){
        assert(enlist(r,7,6,r.p+V{5,1}));
        cult+=r.enemies[j].phase;
        r.enemies[j].clock=0;
    }
    assert(cult==6);
    foes(r,Dt);
    assert(r.nShots==cult);
    assert(enlist(r,8,6,r.p));
    assert(!r.enemies[9].phase);
}
static void forecast(){
    for(int path:{0,1})for(int rank=0;rank<=3;++rank){
        start(r,{},662,8);beginAct(r);
        r.path=path;
        if(rank)r.artRank(8)=uint8_t(rank);
        const int seconds=lower(18,(path?16:12)+2*rank);
        const int announced=powerStats(r).ticks;
        r.power.cooldown=0;
        beginPower(r,{});
        const int present=legion(r).size;
        assert(present==3);
        for(int i=0;i<present;++i)assert(r.skill.minions[i].life==seconds);
        std::printf("Legion path %d rank %d actual %d announced %d ticks\n",path,rank,seconds,announced);
        std::fflush(stdout);
        assert(announced==60*seconds);
        const auto full=legionStatus(r);
        assert(full.active==3&&full.expires==seconds&&!full.bones);
        r.artRank(1)=1;
        raiseEchoes(r,r.p,2);
        auto mixed=legionStatus(r);
        assert(mixed.active==5&&mixed.expires==4&&mixed.bones==2);
        for(int i=0;i<239;++i)technique(r,{});
        const auto last=legionStatus(r);
        assert(last.active==5&&last.expires>0&&last.expires<.017f);
        technique(r,{});
        mixed=legionStatus(r);
        assert(mixed.active==3&&std::abs(mixed.expires-(seconds-4))<.001f&&mixed.bones==4);
        for(int i=240;i<60*seconds-1;++i)technique(r,{});
        assert(legionStatus(r).active==3);
        technique(r,{});
        assert(!legionStatus(r).active&&legionStatus(r).expires==0);
        assert(!r.skill.minions[0].life);
        assert(r.casts==1);
    }
}
int main(){
    forecast();
    for(int players:{1,2,3,4})mass(players);
    arms();
    std::puts("Legion passed");
}
