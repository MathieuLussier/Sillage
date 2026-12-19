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
    t.dealPersonal(n-1);assert(t.heroes[n-1].reward&&!clock.hold(t,mask,8));
    assert(t.pick(n-1,2,0,true));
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
int main(){collection();schools();for(int n:{2,3,4})deadline(n);}
