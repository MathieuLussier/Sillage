// Exercise real pickup boundaries, hand queues, retries and checkpoint copies.
#include "Flight.cpp"
#include <cstdio>
#include <cassert>
using namespace flight;
static Team lobby,checkpoint;
static Run testRun,view;
static void loot(Run& w,int site,V where){
    auto& a=w.act;
    a.started|=1<<site;a.done|=1<<site;a.loot|=1<<site;
    a.cache[site]=where;a.progress[site]=1;
    collectMarch(w);
}
static void solo(){
    auto& r=testRun;
    start(r,{},616,8);beginAct(r);
    const auto rng=r.rng;
    talePrize(r,r.p,encounterFlag(0),BloodAltar,3);
    talePrize(r,r.p,chamberFlag(7),TaleCount,3);
    assert(!earnedDiscoveries(r.act));
    r.level=2;draft(r);assert(r.reward&&handNumber(r.act)==2);
    const auto before=r;
    loot(r,7,r.p);loot(r,5,r.p);loot(r,8,r.p);
    talePrize(r,r.p,encounterFlag(1),DrownedBell,3);
    talePrize(r,r.p,encounterFlag(2),GreatHunt,3);
    assert(outstanding(r.act)==7&&r.rng==rng&&!r.xp);
    for(int k=0;k<3;++k)assert(r.choice[k]==before.choice[k]);
    r.level=5;choose(r,0);
    for(int round=3;round<=8;++round){
        draft(r);assert(r.reward&&valid(r)&&handNumber(r.act)==round);
        assert(r.gift==(round==3?Attunement:round==5?Calling:Normal));
        assert(discovery(r.act)==Discovery(higher(round-5,0)));
        view=r;draft(view);assert(view.rng==rng);
        for(int j=0;j<3;++j)assert(r.choice[j]==view.choice[j]);
        choose(r,1);choose(view,1);assert(valid(r)&&valid(view)&&!r.reward);
    }
    for(int i=0;i<20;++i){
        talePrize(r,r.p,encounterFlag(1),DrownedBell,3);
        collectMarch(r);draft(r);
        assert(!r.reward&&r.level==5&&!r.xp&&handNumber(r.act)==8);
    }
    view=r;view.act.beat[0]&=~(1<<14);assert(!valid(view));
    view=r;view.act.beat[0]&=(1<<14)-1;draft(view);
    assert(valid(view)&&!view.reward&&!earnedDiscoveries(view.act));
    // Legacy receipts and an unguarded cache must not generate bonus offers.
    for(unsigned seed=1;seed<=255;++seed){
        start(r,{},seed,0);beginAct(r);loot(r,6,r.p);draft(r);
        assert(r.reward==dungeon(r.act,6));
    }
    std::puts("PASS three sources, existing level choice, milestone queue, duplicate payments, stored hand, cache and legacy receipts");
}
static void seats(int n){
    int ids[]={2,2,2,2};
    auto& t=lobby;
    t.begin(3191,ids);t.enterAct();t.count=n;t.connected=(1<<n)-1;
    auto& w=t.world;
    const auto point=w.p+V{8,0};
    const int seat=n-1;
    t.heroes[seat].p=point;
    group=&t;loot(w,7,point);group=nullptr;
    for(int j=0;j<n;++j)t.dealPersonal(j);
    t.view(seat,view);
    assert(valid(view)&&view.reward&&discovery(view.act)==Discovery::Vault&&view.level==1);
    for(int j=0;j<seat;++j)assert(!t.heroes[j].reward&&!earnedDiscoveries(t.heroes[j].act));
    assert(!t.pick(seat,1,1,true)&&t.pick(seat,2,1,false));
    checkpoint=t;t.connected^=1<<seat;
    assert(!t.pick(seat,2,1,true));
    t.world.level=2;
    for(int j=0;j<n;++j)t.dealPersonal(j);
    assert(t.pick(0,2,0,true));
    t.connected|=1<<seat;t.dealPersonal(seat);
    auto& h=t.heroes[seat];
    for(int j=0;j<3;++j)assert(h.choice[j]==checkpoint.heroes[seat].choice[j]);
    const int card=h.choice[1];
    assert(t.pick(seat,2,-1,false)&&t.pick(seat,2,1,true));
    assert(h.stack(card)==1&&handNumber(h.act)==3&&h.reward&&h.act.offered==2);
    assert(!t.pick(seat,2,1,true)&&t.pick(seat,3,0,true));
    group=&t;collectMarch(w);group=nullptr;t.dealPersonal(seat);
    assert(!h.reward&&dealtDiscoveries(h.act)==4);
    t=checkpoint;assert(t.pick(seat,2,1,true)&&t.heroes[seat].stack(card)==1);
    assert(!t.pick(seat,2,1,true));
    std::printf("PASS %d seats, split looting, disconnect, level while away, cancel, confirm, stale round, resume\n",n);
}
int main(){solo();for(int n:{2,3,4})seats(n);}
