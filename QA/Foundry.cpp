#include "Flight.cpp"
#include "ArmoryTools.h"
#include <cassert>
#include <cstdio>
using namespace flight;
int main(){
    // Every hourly listing must match its preview, including its exact affix roll.
    for(unsigned hour=1000;hour<1024;++hour){
        Arsenal shop;shop.prepare();
        int cash=100000;
        for(int i=0;i<Slots;++i){
            auto offer=Arsenal::stock(hour,i);
            auto traits=rollMods(i,grade(offer.piece),hour*13+i);
            int before=cash;
            assert(shop.shop(hour,i,cash)&&cash==before-Arsenal::cost(offer));
            assert(shop.at(i).piece==offer.piece&&shop.at(i).index==offer.index&&
                   std::memcmp(&shop.wardrobe.items[i].traits,&traits,sizeof(traits))==0);
            assert(!shop.shop(hour,i,cash)&&!shop.shop(hour-1,i,cash));
            assert(shop.work(i,true,cash)&&cash<before&&shop.sound());
            // Keep positions stable for the next offer without using another transaction.
            assert(!shop.deposit(offer.index,offer.piece));
        }
    }
    puts("PASS 144 merchant previews, sold flags, clock rollback and salvage economics");
    Collection c;
    auto& a=c.rack;
    a.pages=10;
    for(int i=0;i<160;++i)assert(!a.deposit(2,packGear(3,16)));
    assert(a.move(0,160));a.deposit(2,packGear(3,16));a.prepare();
    assert(a.sound()&&a.equipped(8,0)==160);
    int coins=10000;
    assert(a.work(5,true,coins));a.reclaim();
    assert(a.equipped(0,0)==5&&a.at(5).piece==packGear(3,16)&&!a.at(160).piece);
    DismantleList lot;
    assert(!lot.toggle(a,5)&&lot.toggle(a,1)&&a.move(1,2)&&!lot.apply(a,coins));
    for(int hero=0;hero<9;++hero)for(int outfit=0;outfit<3;++outfit){
        a.wardrobe.active[hero]=uint8_t(outfit);
        assert(a.assign(hero,hero*3+outfit,0));
    }
    assert(a.move(20,159)&&a.equipped(6,0)==159&&a.protectedCopy(159));
    assert(!a.work(159,true,coins)&&a.sound());
    auto& m=a.wardrobe.items[159];m.traits={};
    assert(a.craft(159,5,2,coins,0)&&!a.craft(159,5,3,coins,1));
    const auto original=m.traits.lines[0];assert(modTier(original&255)==2);
    assert(a.craft(159,6,0,coins,1)&&!a.craft(159,6,0,coins,2));
    for(int op:{1,2,4,3,0}){
        const auto rev=a.wardrobe.revision;const int price=a.craftPrice(159,op),before=coins;
        assert(price>0&&a.craft(159,op,-1,coins,rev));
        assert(!a.craft(159,op,-1,coins,rev)&&coins==before-price&&original==m.traits.lines[0]&&a.sound());
    }
    auto snap=a.imprint(6);assert(snap.sound(a.kit(6)));
    snap.slots[0].lines[1]=original;assert(!snap.sound(a.kit(6)));
    snap.slots[0].lines[1]=65535;assert(!snap.sound(a.kit(6)));
    int hist[5]={},codes[120]={};
    for(int source=0;source<4;++source){
        int legends=0,free=0;
        for(int i=1;i<=10000;++i){
            int id=0;auto x=actPiece(i,3,0,id,0,source);
            int slot=gearSlotOf(id),q=grade(x);
            auto list=rollMods(slot,q,i),same=rollMods(slot,q,i);
            assert(!std::memcmp(&list,&same,sizeof(list))&&validLines(list,slot,q));
            legends+=q==4;
            for(int j=0;j<6;++j){
                auto v=list.lines[j];
                if(v){++hist[modTier(v&255)-1];++codes[(v>>8)-1];}
                else if(j%3<modLimit(q))++free;
            }
        }
        printf("source %d / 10000 legendary %d open slots %d\n",source,legends,free);
    }
    for(auto n:codes)assert(n>0);
    printf("tiers T1..5 %d %d %d %d %d; Run %zu Arsenal %zu Imprint %zu\n",hist[0],hist[1],hist[2],hist[3],hist[4],sizeof(Run),sizeof(Arsenal),sizeof(Imprint));
    for(int hero=0;hero<9;++hero){
        for(int trial=0;trial<250;++trial){
            Run r;start(r,Profile{},42,hero);r.imprint.schema=1;
            for(int j=0;j<6;++j){r.gear.pieces[j]=packGear(1+trial%6,19);r.imprint.slots[j]=rollMods(j,4,trial*6+j);}
            assert(r.imprint.sound(r.gear));
            auto& e=r.enemies[0];r.nEnemies=1;e.hp=e.maxHp=10000;e.p=r.p+V{1,0};e.mark=e.chill=e.burn=1;
            r.hp=30;r.shield=9;r.skill.minions[0].life=1;
            auto n=runeHit(r,e,true,true,false,PhysicalHit);
            assert(n>=1&&n<=1.651f);
            for(int g=0;g<3;++g)starfall(r,g,r.p);
            assert(std::isfinite(e.hp)&&std::isfinite(r.hp)&&r.shield<=r.shieldCap());
        }
    }
    for(int k=0;k<18;++k){
        Run r;start(r,Profile{},108,0);r.imprint.schema=1;
        int slot=k/3;
        r.gear.pieces[slot]=packGear(1+k%3,19);
        r.hp=25;r.shield=(k==5||k==7)?5.f:0.f;r.skill.cooldown=3;
        r.skill.minions[0].life=2;r.skill.minions[0].p=r.p;
        r.nEnemies=1;
        auto& e=r.enemies[0];e={};e.hp=e.maxHp=200;e.p=r.p+V{1,0};
        starfall(r,(slot+1)%3,r.p);
        assert(e.hp==200&&e.burn==0&&e.mark==0&&e.chill==0&&r.hp==25&&r.skill.cooldown==3);
        starfall(r,slot%3,r.p);
        switch(k){
        case 0:case 12:case 16:assert(e.burn>0);break;
        case 1:case 3:case 9:assert(e.mark>0);break;
        case 2:case 10:case 14:assert(e.hp<200);break;
        case 4:case 15:assert(e.chill>0);break;
        case 5:assert(r.shield==0&&e.hp<200);break;
        case 6:case 8:case 13:assert(r.shield>0);break;
        case 7:assert(r.hp>25&&r.shield==1);break;
        case 11:assert(r.hp>25);break;
        case 17:assert(r.skill.cooldown<3);break;
        }
    }
    puts("PASS 18 signature actions and 18 inactive gestures");
    Team t;int ids[4]={0,1,2,3};t.begin(42,ids);
    t.world.gear.pieces[0]=packGear(1,12);t.world.imprint.schema=1;
    t.world.imprint.slots[0].lines[3]=(6<<8)|30;
    Enemy flame;flame.burn=2;
    runeHit(t.world,flame,true,false,false,PhysicalHit);assert(t.world.shield==6);
    runeHit(t.world,flame,true,false,false,PhysicalHit);assert(t.world.shield==6);
    t.select(1);assert(!t.world.imprint.schema&&!t.world.modLock&&!t.world.shield);
    t.select(0);assert(t.world.imprint.schema&&t.world.modLock&&t.world.shield==6);
    puts("PASS outfits, full migration, stable copy, batch, craft, 120 modifiers, 2250 combinations, seat isolation");
}
