#include "Flight.cpp"
#include <cassert>
#include <cstdio>

using namespace flight;
static Run world{};
static Profile profile{};
static Team party{};

static Enemy& encounter(int breed,float distance=5.f){
    start(world,profile,83,3);
    beginAct(world);
    assert(wideFen(world.act));
    world.p=land(world.act).sites[1].p;
    world.invuln=world.shield=0;
    assert(enlist(world,0,0,world.p-V{distance,0}));
    Enemy& e=world.enemies[0];
    e.hp=e.maxHp=800;e.age=1;e.clock=0;e.breed=breed;e.r=.55f;
    return e;
}
static void roster(){
    int samples[9]{},minis[3][3]{},elites[6]{};
    for(int plan=1;plan<=255;++plan){
        start(world,profile,83,3);
        beginAct(world);
        auto& a=world.act;
        a.plan=uint8_t(plan);
        int badges=0,mask=0;
        for(int site=1;site<=3;++site){
            world.p=land(a).sites[site].p;
            for(int pulse=0;pulse<marchPacks(site);++pulse){
                a.beat[site]=uint8_t(pulse);world.nEnemies=0;a.live[site]=0;
                marchPulse(world,site,6);
                for(int j=0;j<world.nEnemies;++j){
                    const Enemy& e=world.enemies[j];
                    assert(e.breed<=8&&e.elite<6);
                    ++samples[e.breed];
                    if(e.elite<0)continue;
                    assert(!e.breed&&!(mask&(1<<e.elite)));
                    mask|=1<<e.elite;
                    ++elites[e.elite];++badges;
                }
            }
        }
        assert(badges>=3&&badges<=5);
        assert(!(mask&(1<<packAffix(a,5))));
        for(int site:{5,7,8}){
            if(site==7&&!cryptKeeper(a))continue;
            const int type=site==5?16:site==7?17:18;
            world.nEnemies=0;
            assert(enlist(world,site,type,land(a).sites[site].p));
            auto& e=world.enemies[0];
            assert(!e.breed||e.breed==9||e.breed==10);
            ++minis[type-16][e.breed?e.breed-8:0];
        }
    }
    for(int n:samples)assert(n>0);
    for(int n:elites)assert(n>0);
    for(auto& site:minis)for(int n:site)assert(n>0);
    std::printf("255 plans, regular %d, specialists",samples[0]);
    for(int i=1;i<=8;++i)std::printf(" %d",samples[i]);
    std::printf("\n");
}
static void tells(){
    for(int breed=1;breed<=8;++breed){
        auto& e=encounter(breed,breed==3?1.4f:5.f);
        const float health=world.hp;
        foes(world,Dt);
        assert(e.warn>=.72f&&world.hp==health&&world.nZones==0);
        const V heading=e.dir;
        world.p.y+=3.1f;
        for(int frame=0;frame<90&&e.warn>0;++frame){
            foes(world,Dt);
            assert(world.hp==health&&len2(heading-e.dir)<.0001f);
        }
        assert(e.warn==0&&e.action==1);
        if(breed==2||breed==7||breed==8){
            const V origin=e.p;
            assert(e.rush>0);
            for(int frame=0;frame<50&&e.rush>0;++frame)foes(world,Dt);
            assert(e.rush==0&&len2(e.p-origin)>sq(4)&&world.hp==health);
        }
        if(breed==4||breed==7)assert(world.nZones);
        if(breed==5||breed==6)assert(world.nShots);
    }
    auto& rope=encounter(1);
    const float health=world.hp;
    foes(world,Dt);
    assert(enlist(world,0,0,world.p-V{3,0}));
    auto& pawn=world.enemies[1];
    pawn.breed=0;pawn.clock=5;
    for(int i=0;i<90&&rope.warn>0;++i)foes(world,Dt);
    assert(world.hp<health&&pawn.chill>0);
    auto& swarm=encounter(3,1.2f);
    foes(world,Dt);
    hit(world,swarm,7,false,true);assert(swarm.warn>0);
    hit(world,swarm,7);assert(!swarm.warn&&swarm.mark>0);
    auto& stalker=encounter(8,7.f);
    world.skill.minions[0].p=stalker.p+V{0,3};
    world.skill.minions[0].life=5;
    foes(world,Dt);
    assert(stalker.warn>0&&stalker.dir.y>.95f);
    auto& old=encounter(0);
    world.act.terrain=0x6fea;
    assert(!wideFen(world.act));
    for(int j=0;j<15;++j)assert(enlist(world,0,0,old.p));
    for(int j=0;j<world.nEnemies;++j)assert(!world.enemies[j].breed);
}
static void badges(){
    for(int badge=0;badge<=5;++badge){
        auto& e=encounter(0);
        e.elite=badge;
        e.type=badge==1?4:5;
        if(!badge){
            e.hp=0;defeat(world);
            assert(world.nZones==1&&world.zones[0].kind==Blast);
            continue;
        }
        if(badge==1){
            e.p=world.p+V{.25f,0};e.hp=400;
            world.invuln=1;
            foes(world,Dt);assert(e.hp==400);
            world.invuln=0;
            foes(world,Dt);assert(e.hp>400);
            continue;
        }
        e.age=5;
        if(badge==4){
            assert(enlist(world,0,0,e.p+V{2,0}));
            e.age=6;
        }
        fenBadge(world,e,0);
        if(badge==2)assert(world.nZones==2&&world.zones[0].kind==Mine);
        if(badge==3){
            const V origin=e.p,landing=e.p+e.dir*e.clock;
            assert(e.warn>0&&e.rush==0);
            for(int i=0;i<70&&e.warn>0;++i)foes(world,Dt);
            assert(e.action==1&&len2(origin-e.p)>1&&len2(landing-e.p)<sq(.1f));
        }
        if(badge==4)assert(world.enemies[1].ward>0);
        if(badge==5)assert(world.nZones==1&&world.zones[0].kind==Drain);
    }
}
static void support(){
    auto& tailor=encounter(6);
    assert(enlist(world,0,0,tailor.p+V{0,2}));
    auto& second=world.enemies[1];second.breed=6;
    assert(enlist(world,0,0,tailor.p+V{0,1}));
    world.enemies[2].hp=0;
    defeat(world);
    assert(world.nEnemies==2&&world.kills==1&&tailor.ward&&!second.ward);
    defeat(world);
    assert(!second.ward&&world.kills==1);
    hit(world,tailor,1);assert(tailor.ward);
    hit(world,tailor,8);assert(!tailor.ward);
    tailor.breed=5;
    releaseHunt(world,tailor);
    assert(second.ward);
    second.ward=1;foes(world,Dt);
    assert(!second.ward);
    assert(pressureLane(world,tailor,world.p));
    zone(world,Blast,world.p,1,1,1);
    zone(world,Beam,world.p,1,1,1,tailor.p);
    assert(!pressureLane(world,tailor,world.p));
    world.hp=world.maxHp*.21f;
    assert(!patrolStrength(world,world));
}
static void crowns(){
    for(int type=16;type<=18;++type)for(int hard=0;hard<=1;++hard){
        int pattern[3]{};
        for(int k=0;k<3;++k)for(int beat=0;beat<2+hard;++beat){
            auto& e=encounter(0);
            e.type=type;e.phase=hard;e.breed=k?8+k:0;
            e.dir={1,0};e.action=beat+1;
            if(type==18)world.p=land(world.act).sites[8].p;
            e.p=world.p-V{6,0};
            fenRuler(world,e);
            assert(e.clock>0);
            for(int j=0;j<world.nZones;++j){
                const auto& z=world.zones[j];
                assert(z.source==type&&z.time>.75f);
                pattern[k]+=1+z.kind;
            }
            pattern[k]+=world.nShots*7+(e.warn>0?100:0);
        }
        assert(pattern[0]!=pattern[1]&&pattern[0]!=pattern[2]&&pattern[1]!=pattern[2]);
    }
}
static void formation(int players){
    const int pilots[]={6,7,2,3};
    party.begin(83,pilots);party.enterAct();
    group=&party;
    party.count=players;party.connected=(1<<players)-1;
    auto& shared=party.world;
    const V centre=land(shared.act).sites[1].p;
    for(int i=0;i<players;++i){
        auto& h=party.heroes[i];
        h.p=centre+V{float(i),0.f};
        h.invuln=h.shield=0;
    }
    personal(shared,party.heroes[0]);
    assert(enlist(shared,0,0,centre-V{3,0}));
    auto& e=shared.enemies[0];e.breed=1;e.dir={1,0};e.clock=10;
    const float initial=shared.hp;
    party.heroes[1].p.y+=2;
    fenSnap(shared,e);
    assert(group->current==0&&shared.hp<initial);
    assert(party.heroes[1].hp==party.heroes[1].maxHp);
    for(int i=2;i<players;++i)assert(party.heroes[i].hp<party.heroes[i].maxHp);
    if(players==4){
        party.heroes[1].p=centre+V{0,7};
        e.breed=8;
        assert(len2(stalkPrey(shared,e)-party.heroes[1].p)<.0001f);
        party.connected&=~2;
        assert(len2(stalkPrey(shared,e)-party.heroes[1].p)>1);
    }
    group=nullptr;
}
static void resizePack(){
    const int pilots[]={6,7,2,3};
    party.begin(83,pilots);party.enterAct();
    group=&party;
    auto& shared=party.world;
    const V centre=land(shared.act).sites[1].p;
    for(auto& h:party.heroes)h.p=centre;
    personal(shared,party.heroes[0]);
    party.count=1;party.connected=1;
    for(int breed=1;breed<=8;++breed){
        assert(enlist(shared,1,4,centre+V{5,0}));
        auto& e=shared.enemies[shared.nEnemies-1];
        e.breed=breed;
        resizeFronts(shared);
        const float life=e.maxHp;
        e.hp=life*.37f;
        party.count=4;party.connected=15;
        resizeFronts(shared);
        assert(e.maxHp>life&&std::abs(e.hp/e.maxHp-.37f)<.0001f);
        party.count=1;party.connected=1;
        resizeFronts(shared);
        assert(e.maxHp==life&&std::abs(e.hp/life-.37f)<.0001f);
    }
    group=nullptr;
}
static void validateBreed(){
    auto& e=encounter(1);
    assert(valid(world));
    e.type=5;assert(!valid(world));
    e.type=3;assert(!valid(world));
    e.type=4;e.elite=2;assert(!valid(world));
    e.elite=-1;e.breed=9;assert(!valid(world));
    e.type=16;assert(valid(world));
    e.type=20;assert(!valid(world));
}
// Sample the opportunity to see a full tell, not just a successful spawn.
// The agents receive no knowledge of the selected species or next cast.
static void fieldSample(){
    int seen[9]{},wound[9]{},used[9]{};
    double life[9]{};
    for(int players:{1,2,4})for(unsigned trial=0;trial<4;++trial){
        const int pilots[]={int(trial*2),7,3,1};
        party.begin(45179+749*trial,pilots);party.enterAct();
        bool met[4096]{},show[4096]{},act[4096]{};
        for(int frame=0;frame<60*200&&!party.world.route.ending;++frame){
            bool awake=false;
            for(int i=0;i<players;++i){
                party.view(i,world);
                if(!(frame%120))assert(valid(world));
                if(!world.dead){
                    awake=true;
                    if(world.reward)assert(party.pick(i,handNumber(world.act),0,true));
                }
                party.controls[i]=autopilot(world,i);
            }
            if(!awake)break;
            party.tick((1<<players)-1);
            for(int j=0;j<party.world.nEnemies;++j){
                const auto& e=party.world.enemies[j];
                if(!e.breed||e.breed>8)continue;
                assert(e.uid<4096);
                if(!met[e.uid]){met[e.uid]=true;++seen[e.breed];life[e.breed]+=e.maxHp;}
                if(e.warn>0&&!show[e.uid]){show[e.uid]=true;++wound[e.breed];}
                if(e.action&&!act[e.uid]){act[e.uid]=true;++used[e.breed];}
            }
        }
    }
    for(int k=1;k<=8;++k)std::printf("breed %d: %d observed, %d winding, %d attacks, %.1f hp\n",
        k,seen[k],wound[k],used[k],life[k]/higher(1,seen[k]));
}
int main(int argc,char**){
    roster();
    tells();
    badges();
    support();
    crowns();
    formation(2);
    formation(4);
    resizePack();
    validateBreed();
    if(argc>1)fieldSample();
    std::puts("Bestiary passed");
}
