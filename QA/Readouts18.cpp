#include "Flight.cpp"
#include "OfferReadouts.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace flight;

static void previewGrants(){
    static Run hero,projected,actual;
    int cases=0;
    for(int k=0;k<NPilots;++k)for(int scenario=0;scenario<4;++scenario){
        start(hero,{},99392,k);beginAct(hero);
        hero.reward=true;hero.gift=Normal;hero.shield=scenario==2?0.f:58.f;
        hero.hp=scenario==1?5.f:hero.maxHp-2;
        if(scenario==1){hero.route.tier=2;hero.route.flags=1;hero.route.trail[5]=2;}
        if(scenario==2)hero.pending=9;
        if(scenario==3){hero.perks[54]=2;if(k==4)hero.artRank(0)=3;}
        for(int id=0;id<CardCount;++id)for(int next=1;next<=cardCap(id);++next){
            const int old=hero.stack(id);
            if(id<NPerks)hero.perks[id]=uint8_t(next-1);
            else if(classArt(id))hero.artRank(id-NPerks)=uint8_t(next-1);
            hero.choice[0]=id;
            const auto rng=hero.rng;
            const auto events=hero.nFx;
            projectRank(hero,id,projected);
            assert(hero.rng==rng&&hero.reward&&hero.stack(id)==next-1&&hero.nFx==events);
            assert(projected.nFx==events&&projected.rng==rng);
            actual=hero;choose(actual,0);
            assert(!actual.reward&&actual.stack(id)==next&&projected.stack(id)==next);
            assert(projected.maxHp==actual.maxHp&&projected.hp==actual.hp&&projected.shield==actual.shield);
            assert(projected.shieldCap()==actual.shieldCap()&&critChance(actual,true)==critChance(projected,true));
            if(next==cardCap(id)){
                projectRank(actual,id,projected);
                assert(projected.stack(id)==next&&projected.hp==actual.hp&&projected.shield==actual.shield);
            }
            if(id<NPerks)hero.perks[id]=uint8_t(old);
            else if(classArt(id))hero.artRank(id-NPerks)=uint8_t(old);
            ++cases;
        }
    }
    assert(cases==4*1962);
    std::printf("PASS %d previews vs actual grants with wounded, healing limits, oath and Overheal, no events or RNG changes\n",cases);
}
int main(){
    previewGrants();
    static Run preview;
    int projected=0,observed=0;
    for(int hero=0;hero<NPilots;++hero){
        startTrained(preview,{},1,hero);
        assert(preview.pilot==hero);
        for(int art=0;art<ClassCards;++art){
            const int id=NPerks+art;
            const auto& card=Arts[hero][art];
            assert(artAction(hero,art)&&std::strstr(card.card.desc,"{n}"));
            assert(card.card.name[0]&&int(artMeasure(hero,art))<=int(ArtMeasure::Servants));
            int last=0;
            for(int rank=1;rank<=cardCap(id);++rank){
                preview.artRank(art)=uint8_t(rank);
                assert(preview.stack(id)==rank&&preview.art(art)==card.amount[rank-1]);
                assert(preview.art(art)>last);
                last=preview.art(art);
                ++observed;
            }
            preview.artRank(art)=0;
        }
        assert(powerRarity(Normal,NPerks+1)==1);
        assert(artMeasure(5,0)==ArtMeasure::Shield);
        assert(artMeasure(2,3)==ArtMeasure::Arrows);
        for(int slot=0;slot<Slots;++slot)for(int model=1;model<=designsFor(slot);++model){
            for(int tier=0;tier<5;++tier){
                Collection book{};
                const int id=gearIndex(slot,model);
                const int amount=3+tier*4;
                const auto piece=packGear(model,amount);
                assert(gearSlotOf(id)==slot&&gearHouseOf(id)==model);
                assert(book.rack.deposit(id,piece)==0);
                preview.gear=book.worn();
                auto delta=equipmentSwap(preview,slot,piece);
                assert(!preview.gear.pieces[slot]);
                assert(delta.after.families[family(model)-1]==1);
                assert((delta.after.value(slot)-delta.before.value(slot))*(slot==5?-1:1)>0);
                assert(book.rack.move(0,160+slot));
                preview.gear=book.worn();
                auto actual=EquipmentReading::capture(preview);
                for(int k=0;k<Slots;++k)assert(actual.value(k)==delta.after.value(k));
                auto remove=equipmentSwap(preview,slot,0);
                assert(preview.gear.pieces[slot]==piece);
                assert(remove.after.value(slot)==delta.before.value(slot));
                ++projected;
            }
        }
        // The outgoing item breaks Ember's 4-piece effect, while the new
        // item triggers Bastion's 2-piece and changes damage resistance.
        preview.gear={};
        for(int i=0;i<4;++i)preview.gear.pieces[i]=packGear(1,12);
        preview.gear.pieces[5]=packGear(6,22);
        const auto change=equipmentSwap(preview,2,packGear(2,11));
        assert(change.threshold(1)==-4&&change.threshold(2)==2&&change.threshold(3)==0);
        assert(change.after.resist>change.before.resist);
        const auto same=equipmentSwap(preview,2,packGear(5,19));
        assert(same.threshold(1)==0&&same.after.resist>same.before.resist);
        // The extended amulet (house 4) contributes to the Eclipse set.
        preview.gear={};
        preview.gear.pieces[3]=packGear(3,8);
        const auto special=equipmentSwap(preview,5,packGear(4,22));
        assert(special.threshold(3)==2&&special.after.cooldown<special.before.cooldown*.78f);
    }
    for(int id=0;id<NPerks;++id){
        for(int rank=1;rank<=cardCap(id);++rank){
            preview.perks[id]=rank;
            assert(preview.stack(id)==rank&&preview.rankValue(id)==rankValue(id,rank)&&rankValue(id,rank)>0);
            ++observed;
        }
    }
    // Banner is paid on first completion, after the standard beacon reward.
    for(int hero=0;hero<NPilots;++hero)for(int rank=1;rank<=3;++rank){
        startTrained(preview,{},91321,hero);beginAct(preview);
        preview.perks[50]=uint8_t(rank);
        for(int site=1;site<=3;++site){
            const V center=land(preview.act).sites[site].p;
            preview.shield=0;
            secureMarch(preview,site,center);
            assert(preview.shield==lower(preview.shieldCap(),20.f*site+float(rankValue(50,rank))));
            assert(3-threeBits(preview.act.done>>1)==3-site);
            preview.shield=0;
            secureMarch(preview,site,center);
            assert(preview.shield==0);
        }
    }
    std::puts("PASS Banner, nine heroes, three ranks, three main sites, cap and no duplicate");
    assert(cardCap(DeepReserve)==1&&cardCap(QuickReprieve)==1);
    std::printf("PASS %d rank values, 2 single-use tools, %d gear previews + removals, double set transitions\n",observed,projected);
}
