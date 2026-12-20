// ./QA/CombatCheck.ps1 -Suite Resonance. No files or network connections.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Run r;
static Team t;
static int companions(const Run& h){
    int alive=0;
    for(auto& pet:h.skill.minions)alive+=pet.life>0;
    return alive;
}
static void setup(int hero){
    start(r,{},49823,hero);
    r.waiting=3;
    for(int i=0;i<3;++i){
        spawn(r,0,{float(i+1),0});
        auto& e=r.enemies[i];e.maxHp=e.hp=10000;
    }
}
static void drops(){
    for(int source=0;source<4;++source){
        int weapons=0,base[5]{},top[5]{};
        for(uint32_t seed=1;seed<=25000;++seed){
            int a=0,b=0,c=0;
            const int seat=int(seed%4);
            auto p=actPiece(seed,2,seat,a,0,source);
            auto q=actPiece(seed,2,seat,b,0,source);
            auto high=actPiece(seed,2,seat,c,12,source);
            assert(a==b&&p==q&&a==c&&grade(p)<=grade(high));
            assert(validPiece(p,gearSlotOf(a))&&validPiece(high,gearSlotOf(c)));
            assert(a>=0&&a<PieceCount&&gearHouseOf(a)==design(p));
            assert(grade(high)>=0&&grade(high)<=4);
            ++base[grade(p)];++top[grade(high)];
            weapons+=gearSlotOf(a)==0;
        }
        assert(top[4]>base[4]&&top[0]<base[0]);
        for(int i=0;i<5;++i)assert(base[i]>0&&top[i]>0);
        assert(source<2?weapons<3000:weapons>5500);
        std::printf("PASS source=%d samples=25000 weapons=%d grades=%d/%d/%d/%d/%d curse12=%d/%d/%d/%d/%d\n",
            source,weapons,base[0],base[1],base[2],base[3],base[4],top[0],top[1],top[2],top[3],top[4]);
    }
    Collection book{};
    int coins=100000;
    for(int i=0;i<PieceCount;++i){
        auto& rack=book.rack;
        if(i<Houses||i==Reliquary)assert(!rack.change(i,Trade,coins));
        for(int rank=0;rank<5;++rank){
            auto p=makePiece(gearHouseOf(i),rank*4+3);
            assert(grade(p)==rank&&rack.receive(i,p)&&rack.sound());
            assert(!rack.receive(i,p)&&!rack.worn[gearSlotOf(i)]);
            assert(rack.change(i,Wear,coins)&&valid(book.worn()));
            assert(legendary(book.worn(),gearSlotOf(i))==(rank==4));
            assert(!rack.change(i,Salvage,coins));
            for(int j=0;j<3;++j)assert(rack.change(i,Temper,coins));
            assert(!rack.change(i,Temper,coins)&&grade(rack.piece(i))==rank);
            assert(rack.change(i,Wear,coins)&&!rack.worn[gearSlotOf(i)]&&rack.sound());
        }
    }
    for(int rank=0;rank<5;++rank){
        auto item=packGear(8,3+4*rank);
        assert(book.collect(item)&&book.cloak==-1);
        book.equip(7);assert(valid(book.worn()));
        book.equip(7);
    }
    for(int slot=0;slot<Slots;++slot){
        int accepted=0;
        for(int i=0;i<65536;++i)accepted+=validPiece(uint16_t(i),slot);
        assert(accepted==designsFor(slot)*20);
    }
    std::puts("PASS 19 designs at five grades, 65536 encodings per slot, no shop weapons or forged rarity");
}
static void interactions(){
    // A Berserker chooses to stay below half health. Frost from an item
    // becomes Shatter damage through the very same hit as the passive dash.
    setup(5);
    r.hp=19;
    r.gear.pieces[3]=makePiece(2,3);
    r.resonance.passives[0]=RedWake;
    dashArts(r);
    assert(r.frenzy>0&&r.dealt>36*3&&r.enemies[0].mark>0);
    setup(5);
    r.resonance.passives[0]=RedWake;
    dashArts(r);
    assert(r.frenzy==0&&r.dealt==18*3);
    // Legacy arena only above. In the act an invested boot supplies
    // Chill, never Mark. Red Wake retains the low-life damage branch.
    setup(5);beginAct(r);r.hp=19;r.gear.pieces[3]=makePiece(2,3);
    r.resonance.passives[0]=RedWake;
    for(int i=0;i<r.nEnemies;++i)r.enemies[i].p=r.p+V{1,float(i)};
    dashArts(r);
    assert(r.frenzy>0&&r.dealt==36*3&&r.enemies[0].chill==2&&!r.enemies[0].mark);
    // A weapon, a class spell, a technique and death triggers use one
    // formation with five slots. Check both expiration and sacrifice.
    setup(8);
    r.resonance.passives[0]=TwinSouls;r.resonance.passives[1]=LastRites;
    r.gear.pieces[0]=makePiece(3,19);
    r.line.ranks[2]=1;
    for(int k=0;k<7;++k)hit(r,r.enemies[0],10,false,true);
    assert(companions(r)==4&&r.shield==16&&!r.enemies[0].mark);
    beginPower(r,{});
    assert(companions(r)==5&&legion(r).size==5);
    Input command{};command.skill=true;
    technique(r,command);
    assert(companions(r)==2);
    for(auto& pet:r.skill.minions)if(pet.life>0){pet.life=Dt;pet.p={1,0};}
    const float before=r.dealt;
    technique(r,{});
    assert(!companions(r)&&r.dealt>before);
    // An Oracle can mark via cold independently of its source.
    setup(6);
    r.resonance.passives[0]=BlackIce;
    r.gear.pieces[0]=makePiece(2,3);
    for(int k=0;k<4;++k)hit(r,r.enemies[0],10,false,true);
    assert(!r.enemies[0].mark&&r.enemies[0].chill==2&&r.enemies[1].chill==2);
    hit(r,r.enemies[1],33);
    assert(!r.enemies[1].mark); // non-weapon damage cannot apply Black Ice
    hit(r,r.enemies[1],33,false,true);
    assert(r.enemies[1].mark==2);
    std::puts("PASS Berserker, Necromancer and Oracle cross-source effects");
}
static void catalogue(){
    for(int id=1;id<=RedWake;++id){
        assert(passiveInfo(id).desc[0]&&passiveInfo(id,true).desc[0]);
        assert(std::strcmp(passiveInfo(id).desc,passiveInfo(id,true).desc));
    }
    for(int hero=0;hero<NPilots;++hero){
        for(int first=1;first<RedWake;++first)for(int second=first+1;second<=RedWake;++second){
            setup(hero);
            r.level=3;actHand(r);
            assert(r.gift==Attunement);
            r.choice[0]=first;choose(r,0);
            r.level=7;actHand(r);
            for(int id:r.choice)assert(id!=first);
            r.choice[0]=second;choose(r,0);
            assert(r.resonance.valid()&&r.resonance.has(first)&&r.resonance.has(second));
            for(int slot=0;slot<Slots;++slot)r.gear.pieces[slot]=makePiece(1+(first+hero+slot)%Houses,19);
            const Loadout frozen=r.gear;
            for(int frame=0;frame<250;++frame){
                Input input{};input.skill=frame==20;input.cast=frame==40;input.dash=frame%100==0;
                if(frame==30)hurt(r,9,1);
                pilot(r,input);
                projectiles(r,Dt);
                assert(companions(r)<=5&&r.nShots<=MaxShots&&r.nFx<=MaxFx);
                assert(r.resonance.valid()&&std::memcmp(&frozen,&r.gear,sizeof(frozen))==0);
                r.nFx=0;
            }
            assert(std::isfinite(r.dealt)&&r.dealt>0);
        }
    }
    const int heroes[]={5,8,6,2};
    t.begin(9001,heroes);
    for(int i=0;i<4;++i){
        t.select(i);
        t.world.resonance.passives[0]=uint8_t(i+1);
        t.world.resonance.helm=.25f*i;
    }
    t.select(0);
    for(int i=0;i<4;++i){
        t.view(i,r);
        assert(r.resonance.has(i+1)&&r.resonance.helm==.25f*i);
    }
    std::puts("PASS 135 hero/passive pairs, 33750 combat frames, four private snapshots");
}
static void terrain(){
    for(int hero=0;hero<NPilots;++hero)for(const auto& site:SitesAct){
        start(r,{},863,hero);beginAct(r);
        r.p=site.p;
        r.level=3;actHand(r);
        assert(valid(r));
        choose(r,1);
        r.level=7;actHand(r);
        assert(valid(r));
        choose(r,2);
        assert(valid(r)&&r.resonance.passives[1]);
        r.resonance.passives[0]=TwinSouls;
        r.resonance.passives[1]=LastRites;
        r.gear.pieces[0]=makePiece(3,19);
        for(auto& rank:r.line.ranks)rank=2;
        for(int k=0;k<10;++k)assert(enlist(r,0,0,r.p+angle(Tau*k/10)*4.f));
        Input command{};command.cast=command.skill=command.dash=true;
        command.hasTarget=true;command.target=site.p+V{3,0};
        pilot(r,command);
        defeat(r);
        assert(valid(r));
        for(auto& pet:r.skill.minions)if(pet.life>0)assert(onTrail(r.act,pet.p,.29f));
        for(auto& node:r.line.nodes)if(node.life>0)assert(onTrail(r.act,node.p,.19f));
    }
    r.resonance.passives[1]=r.resonance.passives[0];
    assert(!valid(r));
    r.resonance.passives[0]=0;
    assert(!valid(r));
    r.resonance.passives[0]=RedWake;
    r.resonance.passives[1]=PassiveEnd;
    assert(!valid(r));
    std::puts("PASS 9 heroes x 9 sites, 2 valid attunements per hero, invalid IDs and duplicates rejected");
}
static void crowded(){
    setup(0);
    r.gear.pieces[1]=makePiece(1,21);
    r.enemies[0].hp=1;
    hit(r,r.enemies[0],10,true,true);
    // The helmet improves a weapon Critical Strike, not triggered
    // Lightning. Its two jumps must neither crit nor call the helmet.
    assert(r.dealt==47&&r.bestHit==23&&r.resonance.helm==1.5f);
    assert(r.enemies[1].hp==9977&&r.enemies[2].hp==9977);
    setup(8);
    r.gear.pieces[0]=makePiece(3,22);
    r.resonance.passives[0]=TwinSouls;
    r.resonance.passives[1]=LastRites;
    r.gear.pieces[4]=makePiece(1,22);
    r.waiting=uint16_t(MaxEnemies-r.nEnemies);
    for(int i=r.nEnemies;i<MaxEnemies;++i)spawn(r,15,{1,1});
    for(auto& foe:r.enemies)foe.hp=1;
    spread(r,r.p,MaxShots+20,1,30);
    for(int i=0;i<MaxFx+10;++i)emit(r,Impact,r.p);
    Input s{};s.skill=true;
    technique(r,s);
    for(auto& pet:r.skill.minions)if(pet.life>0)pet.life=Dt;
    technique(r,{});
    assert(r.nEnemies==MaxEnemies&&r.nShots==MaxShots&&r.nFx==MaxFx);
    defeat(r);
    assert(r.nShots<=MaxShots&&r.nFx<=MaxFx&&companions(r)<=5&&r.resonance.valid());
    std::puts("PASS lightning re-entry, 180 enemies, 640 projectiles, 192 FX, bounded summon chain");
}
int main(){
    drops();
    interactions();
    catalogue();
    terrain();
    crowded();
}
