// Direct exercise of the shipped inventory, school and host decision clock.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Team team;
static Run view;
static void collection(){
    Collection bag{};
    auto& a=bag.rack;
    int wallet=100000;
    for(int j=1;j<10;++j)assert(a.manage(j,0,wallet)&&a.capacity()==16*(j+1));
    assert(!a.manage(10,0,wallet));
    for(int i=0;i<160;++i){
        int id=i%PieceCount;
        assert(gearIndex(gearSlotOf(id),gearHouseOf(id))==id);
        assert(!a.deposit(id,packGear(gearHouseOf(id),3+i%20))&&a.sound());
    }
    assert(a.deposit(0,packGear(1,19))==5);
    auto left=a.at(0),right=a.at(159);
    assert(a.move(0,159)&&a.at(0).piece==right.piece&&a.at(159).piece==left.piece);
    assert(!a.move(159,161)&&a.move(159,160)&&a.at(160).piece==left.piece);
    assert(a.move(1,160)&&a.at(1).piece==left.piece&&valid(bag.worn()));
    assert(!a.work(160,true,wallet)&&a.move(160,159)&&!a.worn[0]);
    assert(a.work(0,true,wallet)&&a.sound());
    assert(a.shop(300,0,wallet)&&!a.shop(300,0,wallet));
    assert(a.work(0,true,wallet)&&!a.shop(299,0,wallet)&&a.shop(301,0,wallet));
    for(int id=0;id<PieceCount;++id){
        const int slot=gearSlotOf(id);
        Collection c{};auto& b=c.rack;
        assert(!b.deposit(id,packGear(gearHouseOf(id),3)));
        assert(b.move(0,160+slot)&&b.at(160+slot).piece);
        assert(!b.move(160+slot,b.capacity())&&b.at(160+slot).piece&&b.sound());
        assert(!b.deposit(id,packGear(gearHouseOf(id),22))&&roll(c.worn().pieces[slot])==3);
        assert(b.move(0,160+slot)&&roll(c.worn().pieces[slot])==22&&roll(b.at(0).piece)==3);
        assert(b.work(0,false,wallet)&&roll(b.at(0).piece)==4&&b.sound());
    }
    puts("PASS 160 cells, 10 pages, swaps, overflow, hourly receipts, 36 loadouts, duplicates and temper");
}
static void schools(){
    for(int h=0;h<9;++h){
        Profile p{};p.pilots=511;p.mastery[h]=6000;
        for(int book=0;book<3;++book)for(int lane=0;lane<3;++lane){
            for(int d:{2,3,5,6}){
                int node=3*d+lane;
                assert(train(p,h,lane+32*book));
                assert(!train(p,h,32*((book+1)%3)+prerequisite(node)));
                assert(train(p,h,32*book+prerequisite(node))&&train(p,h,32*book+node));
                assert(!train(p,h,32*book+rival(node)));
                auto kit=training(p,h);assert(validTraining(kit)&&kit.learned()==4);
                startTrained(view,kit,97,h);beginAct(view);
                assert(valid(view)&&training(view).talents==kit.talents);
                assert(view.talent(node)==!book&&school(view.talents,lane)==book);
                int result=study(view,h,node,book).damage;assert(result>0);
                assert(train(p,h,96+lane)&&!p.talents[h]);
            }
        }
        for(int i:{0,3,6,33,45,48,66,69})assert(train(p,h,i));
        assert(points(p,h)==0&&validTraining(training(p,h)));
        assert(train(p,h,97)&&points(p,h)==4&&school(p.talents[h],2)==2);
        assert(!legalTree(p.talents[h]|schoolBits(1,3)));
    }
    puts("PASS 9 heroes, 3 schools per branch, 324 training paths, rivals, branch reset, mixed kits");
}
static void deadline(int n){
    int heroes[]={8,1,2,4};int mask=(1<<n)-1;
    auto& t=team;t.begin(241,heroes);t.enterAct();t.connected=mask;t.count=n;
    ChoiceClock clock;
    auto& w=t.world;auto point=w.p+V{9,0};t.heroes[n-1].p=point;
    w.act.started=w.act.done=w.act.loot=128;w.act.cache[7]=point;w.act.progress[7]=1;
    group=&t;collectMarch(w);group=nullptr;
    t.dealPersonal(n-1);assert(t.heroes[n-1].reward&&clock.hold(t,mask,8));
    assert(waitingSeats(t,mask)==(1<<(n-1))&&clock.end==53);
    assert(clock.submit(t,n-1,2,0,true,8.5)&&t.heroes[n-1].reward);
    assert(clock.hold(t,mask,9)&&!t.heroes[n-1].reward&&!clock.end);
    w.level=2;for(int i=0;i<n;++i)t.dealPersonal(i);
    assert(clock.hold(t,mask,10)&&clock.end==55&&waitingSeats(t,mask)==mask);
    auto token=handNumber(t.heroes[0].act);
    assert(t.pick(0,token,0,false)&&t.pick(0,token,-1,false));
    assert(t.pick(0,token,3,true)&&!t.pick(0,token,1,true));
    assert(clock.hold(t,mask,22)&&clock.end==55);
    assert(t.pick(0,token+1,0,true));
    assert(!t.pick(0,token+1,0,true));
    int last=n-1,round=handNumber(t.heroes[last].act),id=t.heroes[last].choice[1];
    assert(t.pick(last,round,1,false));
    assert(clock.hold(t,mask,54.99)&&t.heroes[last].reward);
    assert(clock.hold(t,mask,55)&&t.heroes[last].stack(id)&&t.automatic==(mask-1));
    assert(!clock.hold(t,mask,56)&&!t.pick(last,round,1,true));
    w.level=3;t.dealPersonal(last);
    assert(clock.hold(t,mask,60)&&!clock.hold(t,mask^(1<<last),61));
    assert(t.heroes[last].reward&&clock.hold(t,mask,64)&&t.pick(last,handNumber(t.heroes[last].act),0,true));
    assert(!clock.hold(t,mask,65));
    std::printf("PASS %d seats: optional hand, selection, unselect, redraw, 45s timeout, late packets, disconnect, rejoin\n",n);
}
static void simultaneous(int n){
    int heroes[]={4,2,7,8}, mask=(1<<n)-1;
    auto& t=team;t.begin(987,heroes);t.enterAct();t.connected=mask;t.count=n;
    ChoiceClock clock;
    auto& w=t.world;
    w.level=2;for(int i=0;i<n;++i)t.dealPersonal(i);
    assert(clock.hold(t,mask,2)&&clock.end==47);
    const auto& lead=t.heroes[0];int old=lead.choice[0],next=lead.choice[1];
    const auto hand=handNumber(lead.act);
    assert(clock.submit(t,0,hand,0,true,3)&&clock.submit(t,0,hand,0,true,4));
    assert(!clock.submit(t,0,hand-1,1,true,5)&&!clock.submit(t,0,hand+1,0,false,6));
    assert(clock.ready==1&&clock.hold(t,mask,7)&&!lead.stack(old));
    assert(clock.submit(t,0,hand,-1,false,8)&&!clock.ready&&t.votes[0]==-1);
    assert(clock.submit(t,0,hand,1,false,9)&&clock.end==47);
    for(int i=1;i<n;++i)assert(clock.submit(t,i,hand,0,true,10));
    assert(clock.hold(t,mask,11)&&!lead.stack(next));
    assert(clock.submit(t,0,hand,1,true,12)&&clock.hold(t,mask,12));
    assert(!clock.end&&!clock.ready&&!t.automatic&&lead.stack(next)==1&&!lead.stack(old));
    assert(!clock.submit(t,0,hand,1,true,13));
    w.level=3;for(int i=0;i<n;++i)t.dealPersonal(i);
    assert(clock.hold(t,mask,14));
    for(int i=1;i<n;++i)assert(clock.submit(t,i,handNumber(t.heroes[i].act),1,true,15));
    t.connected&=~1;
    assert(clock.hold(t,t.connected,16)&&lead.reward&&!t.heroes[1].reward);
    t.connected=mask;assert(clock.hold(t,mask,17));
    assert(!clock.submit(t,0,handNumber(lead.act),1,true,62));
    assert(clock.hold(t,mask,62)&&!lead.reward&&t.automatic==1);
    std::printf("PASS %d seats, reversible group confirmation, late packets, reconnect and timeout\n",n);
}
static void bonusAndLevel(){
    auto& t=team;int heroes[]={4,8,5,7};
    t.begin(241,heroes);t.enterAct();t.connected=3;t.count=2;
    ChoiceClock clock;auto& w=t.world;auto point=w.p+V{9,0};t.heroes[1].p=point;
    w.act.started=w.act.done=w.act.loot=128;w.act.cache[7]=point;w.act.progress[7]=1;
    group=&t;collectMarch(w);group=nullptr;
    t.dealPersonal(1);assert(t.heroes[1].reward&&clock.hold(t,3,8)&&waitingSeats(t,3)==2);
    w.level=2;t.dealPersonal(0);t.dealPersonal(1);
    assert(clock.hold(t,3,9)&&waitingSeats(t,3)==3);
    assert(clock.submit(t,0,handNumber(t.heroes[0].act),1,true,10));
    assert(clock.hold(t,3,11)&&clock.end==53);
    assert(clock.hold(t,3,53)&&t.automatic==2&&t.heroes[1].reward&&t.heroes[1].act.offered==2);
    assert(clock.hold(t,3,54)&&clock.end==99&&waitingSeats(t,3)==2);
    assert(clock.hold(t,3,99)&&!t.heroes[1].reward&&t.automatic==2);
    assert(!clock.hold(t,3,100));
    puts("PASS simultaneous discovery + level, separate deadlines and one receipt each");
}
static void hammer(){
    auto& t=team;int heroes[]={4,8,5,7};
    t.begin(241,heroes);t.enterAct();t.connected=3;t.count=2;
    auto& r=t.world;r.pilot=4;r.nEnemies=1;
    auto& e=r.enemies[0];e.hp=e.maxHp=500;e.r=.4f;e.uid=1;e.p=r.p+V{8,0};
    r.fire=0;r.nShots=0;
    fire(r,{});assert(!r.nShots&&!r.fire);
    e.p=r.p+V{3,0};fire(r,{});assert(e.hp<445&&e.burn>0&&!r.nShots&&r.fire>0);
    r.fire=0;r.perks[0]=1;fire(r,{});assert(r.nShots==r.rankValue(0));
    puts("PASS hammer reach, burn, no base bolt, purchased volleys");
}
// Use the command receiver, including its life-cycle for an already
// marked-ready choice. The redraw must clear that vote, and only that vote.
static void pins(){
    auto& t=team;
    int cases=0;
    for(int k=0;k<NPilots;++k)for(int seed=1;seed<=16;++seed)
    for(int seat=0;seat<4;++seat)for(int slot=0;slot<3;++slot)for(int mode=0;mode<3;++mode){
        const bool bonus=mode==2;
        int ids[4]{};
        for(int i=0;i<4;++i)ids[i]=(NPilots+k+i-seat)%NPilots;
        t.begin(seed,ids);t.enterAct();t.count=4;t.connected=15;
        t.world.level=bonus?1:2;
        for(int i=0;i<4;++i){
            if(bonus)earnDiscovery(t.heroes[i].act,Discovery::Tale);
            t.dealPersonal(i);
        }
        ChoiceClock clock;
        assert(clock.hold(t,15,1));
        const double end=clock.end;
        const int other=(seat+1)%4;
        auto& h=t.heroes[seat];
        const auto token=handNumber(h.act);
        const auto rng=h.rng;
        const auto card=h.choice[slot];
        assert(clock.submit(t,other,token,0,true,2));
        assert(clock.submit(t,seat,token,slot,mode==1,3));
        const int ready=clock.ready&~(1<<seat);
        assert(t.votes[seat]==slot&&((clock.ready>>seat)&1)==(mode==1));
        assert(!clock.submit(t,seat,token,slot+3,false,4));
        assert(clock.submit(t,seat,token,slot+3,true,5));
        assert(clock.ready==ready&&t.votes[seat]==-1&&t.votes[other]==0&&clock.end==end);
        assert(redrawn(h.act)&&!redrawn(t.heroes[other].act)&&h.rng==rng&&handNumber(h.act)==token+1);
        assert(h.choice[slot]==card&&!h.stack(card));
        assert(!clock.submit(t,seat,token,slot,true,6)&&!clock.submit(t,seat,token+1,slot+3,true,7));
        assert(clock.submit(t,seat,token+1,slot,true,8));
        {
            assert(!h.stack(card)&&clock.hold(t,15,9)&&clock.end==end);
            for(int i=0;i<4;++i)if(i!=seat&&i!=other)assert(clock.submit(t,i,token,2,true,10));
            assert(clock.hold(t,15,11)&&!clock.ready&&!t.automatic&&!clock.end);
        }
        assert(h.stack(card)==1&&!h.reward&&!clock.submit(t,seat,token+1,slot,true,12));
        ++cases;
    }
    std::printf("PASS %d redraws through ChoiceClock, preview, ready, discovery, retained card and other vote\n",cases);
}
int main(){pins();bonusAndLevel();hammer();collection();schools();for(int n:{2,3,4}){deadline(n);simultaneous(n);}}
