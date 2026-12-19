#include "Flight.cpp"
#include "ArmoryTools.h"
#include <cassert>
#include <cstdio>
using namespace flight;
int main(){
    Collection c;
    c.blade=0;c.cloak=4;c.items[0]=packGear(1,3);c.items[4]=packGear(5,3);
    assert(!c.worn().blade&&!c.worn().cloak&&c.blade==0&&c.cloak==4);
    Arsenal& a=c.rack;
    a.pages=10;
    for(int i=0;i<160;++i)assert(!a.deposit(0,packGear(1,3+(i%20))));
    assert(a.sound()&&a.move(1,160));
    DismantleList batch;
    assert(!batch.toggle(a,-1)&&!batch.toggle(a,160)&&!batch.toggle(a,1));
    assert(batch.toggle(a,0)&&batch.toggle(a,159)&&batch.count()==2);
    assert(batch.toggle(a,159)&&batch.count()==1&&batch.toggle(a,159));
    int coins=50;
    assert(batch.quote(a,coins)==32);
    assert(a.move(158,159)&&batch.quote(a,coins)==-1&&!batch.apply(a,coins)&&coins==50&&a.at(0).piece);
    assert(a.move(158,159)&&batch.apply(a,coins)&&coins==82&&!a.at(0).piece&&!a.at(159).piece);
    assert(a.sound()&&c.worn().pieces[0]==packGear(1,4)&&!batch.apply(a,coins));
    batch={};
    assert(!batch.apply(a,coins));
    coins=999999999;
    assert(batch.toggle(a,2)&&batch.quote(a,coins)==1&&batch.apply(a,coins)&&coins==1000000000);
    Profile p;p.pilots=(1<<NPilots)-1;
    TalentBuilds builds;
    assert(!builds.store(p,0,0)&&!builds.apply(p,-1,0)&&!builds.store(p,9,0));
    for(int k=0;k<NPilots;++k){
        p.mastery[k]=100000;
        for(int i=0;i<3;++i){
            assert(train(p,k,RefundTraits));
            for(int n:{0,3,6})assert(train(p,k,i*32+n));
            assert(builds.store(p,k,i)&&builds.sound());
        }
        for(int i=0;i<3;++i){
            assert(builds.apply(p,k,i)&&school(p.talents[k],0)==i&&points(p,k)==6);
            assert(validTraining(training(p,k)));
        }
        p.talents[k]=0;p.mastery[k]=0;
        assert(!builds.apply(p,k,1)&&!p.talents[k]);
    }
    p.mastery[0]=100000;
    for(int invalid:{2<<3,1|8|64|512,schoolBits(0,1),1|schoolBits(0,3),-1}){
        builds.mask[0][0]=invalid;
        assert(!builds.sound()&&!builds.apply(p,0,0)&&!p.talents[0]);
    }
    std::puts("OK: vault selection, stale cells, cap, legacy gear, 27 presets, invalid trees");
}
