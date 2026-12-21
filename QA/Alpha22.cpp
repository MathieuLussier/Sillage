#include "Flight.cpp"
#include "ArmoryTools.h"
#include <cassert>
#include <cstdio>
using namespace flight;
static Run test;
static void verifyBonus(Run& r,int h,int lane){
    // Identical legal branch with and without its extra point.
    static Run control;
    control=r;control.talents^=schoolBits(lane,3);
    assert(!control.seal(lane)&&legalTree(control.talents));
    r.signature.strikes=control.signature.strikes=1;
    if(!lane){
        const auto a=attackProfile(r),b=attackProfile(control);
        if(h==0||h==1||h==5)assert(a.damage>b.damage);
        if(h==2||h==3||h==7)assert(a.shot>b.shot);
        if(h==2)assert(a.speed>b.speed);
        if(h==4||h==7)assert(a.arc.x>b.arc.x);
        if(h==6||h==8)assert(a.centreBonus>b.centreBonus);
        return;
    }
    for(auto* sim:{&r,&control}){
        sim->skill.cooldown=lane==1?5.f:0.f;sim->fire=2;
        Input in{};in.move={1,0};in.dash=lane==1;in.skill=lane==2;
        spar(*sim,sim->p,sim->p+V{1.8f,0},in);
    }
    auto& foe=r.enemies[0];
    if(lane==1){
        assert(r.dashCD>0);
        if(h==0||h==5)assert(r.shield>control.shield);
        if(h==1||h==6)assert(foe.hp<control.enemies[0].hp);
        if(h==2)assert(foe.mark>control.enemies[0].mark);
        if(h==3)assert(r.power.cooldown<control.power.cooldown);
        if(h==4||h==8)assert(r.hp>control.hp);
        if(h==7)assert(r.skill.cooldown<control.skill.cooldown);
    }else{
        assert(r.skill.uses);
        if(h==0||h==6||h==8)assert(r.power.cooldown<control.power.cooldown);
        if(h==1)assert(r.shield>control.shield);
        if(h==2)assert(r.frenzy>control.frenzy);
        if(h==3||h==4)assert(foe.hp<control.enemies[0].hp);
        if(h==5)assert(r.hp>control.hp);
        if(h==7)assert(foe.mark>control.enemies[0].mark);
    }
}
static void exercise(int h){
    Profile p{};p.pilots=511;p.mastery[h]=6000;
    auto& r=test;
    for(int lane=0;lane<3;++lane){
        const int node=SealFirst+lane;
        assert(!train(p,h,node));
        assert(train(p,h,lane)&&train(p,h,lane+3)&&train(p,h,lane+6));
        const int old=p.talents[h];
        assert(points(p,h)==6&&train(p,h,node)&&points(p,h)==5);
        TalentBuilds bank;
        assert(bank.store(p,h,0)&&train(p,h,RefundTraits)&&bank.apply(p,h,0));
        const auto t=training(p,h);assert(validTraining(t)&&t.learned()==5);
        startTrained(r,t,662,h);beginAct(r);
        assert(r.seal(lane)&&r.talent(lane+6));
        r.hp=r.maxHp*.35f;r.shield=3;r.power.cooldown=6;
        verifyBonus(r,h,lane);
        assert(train(p,h,node)&&p.talents[h]==old&&train(p,h,node)&&train(p,h,96+lane)&&!p.talents[h]);
        assert(train(p,h,32+lane)&&train(p,h,35+lane)&&train(p,h,38+lane)&&!train(p,h,node));
        assert(train(p,h,RefundTraits));
    }
    start(r,{},662,h);beginAct(r);
    auto& e=r.enemies[0];e.hp=e.maxHp=10000;e.uid=1;r.nEnemies=1;
    const float reach=autoReach(r,attackProfile(r))+e.r;
    e.p=r.p+V{0,lower(18.f,reach+.2f)};
    fire(r,{});
    assert(r.dir.y>.99f);
    if(reach<18)assert(r.fire<=0&&!r.nShots);
    r.fire=0;e.p=r.p+V{1.7f,0};fire(r,{});assert(r.fire>0);
    r.fire=0;r.nEnemies=0;Input aim{};aim.manual=true;aim.aim={1,0};fire(r,aim);assert(r.fire>0);
    for(int mode=1;mode<=4;++mode){
        start(r,{},671,h);beginAct(r);
        for(int i=0;i<470;++i){
            Input in{};demonstrate(r,mode,in);spar(r,r.p,r.p+V{2.42f,0},in);
        }
        assert((r.casts>0)==(mode==2||mode==4));
        assert((r.skill.uses>0)==(mode>=3));
        if(mode==1||mode==4)assert(r.dealt>0);
    }
    std::printf("hero %d reach %.3f seals 3 demos 4 OK\n",h,reach);
}
int main(){
    for(int i=0;i<NPilots;++i)exercise(i);
    Enemy e;e.type=20;e.maxHp=100;e.hp=25.01f;assert(!lichRage(e));e.hp=25;assert(lichRage(e));e.type=19;assert(!lichRage(e));
    Collection c;auto& a=c.rack;a.pages=10;
    for(int i=0;i<160;++i)assert(!a.deposit(0,packGear(1,5+4*(i%2))));
    assert(a.move(0,160));DismantleList lot;
    lot.selectGrade(a,0);assert(lot.count()==79);
    lot.selectGrade(a,1);assert(lot.count()==80&&!lot.selected[0].piece);
    int coins=0;assert(lot.apply(a,coins)&&coins==800&&a.sound()&&a.at(2).piece);
    std::puts("Alpha22 OK");
}
