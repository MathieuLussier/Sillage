// Prepared scenes distinguish what a build can do from what a player will do.
// Use the shipping simulation including collision, credits and the host seat.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Run r,saved,control;
static Team seats;
static void field(int hero,int site=1){
    start(r,{},83,hero);beginAct(r);r.p=land(r.act).sites[site].p;
    if(site==4){r.act.done=14;r.act.started=30;}
    r.shield=r.invuln=0;r.dir=r.dashDir={1,0};
}
static Enemy& foe(int type,V offset){
    assert(enlist(r,0,type,r.p+offset));
    auto& e=r.enemies[r.nEnemies-1];e.breed=0;e.age=4;e.hp=e.maxHp=1000;e.clock=0;
    return e;
}
static int remains(const Run& h){
    int result=0;for(auto& n:h.line.nodes)result+=n.life>0;return result;
}
static int depth(const Run& world){
    int best=0;
    for(int i=0;i<world.nEnemies;++i){
        const V axis=normal(world.enemies[i].p-world.p);
        int n=0;
        for(int k=0;k<world.nEnemies;++k){
            auto& e=world.enemies[k];
            n+=segment(e.p,world.p,world.p+axis*16)<sq(e.r+.24f);
        }
        best=higher(n,best);
    }
    return best;
}
static void maps(){
    int clear=0,oldLine=0,line=0,legs=0,counted[6]{};
    float closest=1000.f;
    field(2);
    for(int plan=1;plan<=255;++plan){
        r.act.plan=uint8_t(plan);
        for(int site:{1,2,3,7}){
            const auto centre=land(r.act).sites[site].p;
            for(int beat=0;beat<marchPacks(site);++beat){
                r.act.beat[site]=uint8_t(beat);
                auto front=frontFor(r.act,site);++counted[int(front.shape)];
                if(site==3&&beat%6==4){
                    --r.act.beat[site];const V before=frontFor(r.act,site).axis;
                    assert(len2(before-front.axis)<.00001f);++r.act.beat[site];
                }
                const int amount=site==7?16:21;
                r.p=centre;r.nEnemies=r.nFx=0;r.act.live[site]=0;
                if(site==1&&!beat){
                    control=r;legacyPulse(control,site,7);oldLine+=depth(control);
                    saved=r;marchPulse(saved,site,7);line+=depth(saved);
                    control=r;control.pilot=8;control.gear.pieces[5]=makePiece(4,11);
                    marchPulse(control,site,7);
                    for(int i=0;i<7;++i){
                        const auto& a=saved.enemies[i];const auto& b=control.enemies[i];
                        assert(!len2(a.p-b.p)&&a.type==b.type&&a.breed==b.breed&&a.elite==b.elite);
                    }
                }
                if(beat%2)r.p=centre+front.axis*8;
                marchPulse(r,site,amount);assert(r.nEnemies==amount&&r.act.live[site]==amount);
                for(int i=0;i<r.nEnemies;++i){
                    auto& e=r.enemies[i];
                    assert(onTrail(r.act,e.p,.6f)&&!crossesWall(r.act,centre,e.p,.6f));
                    assert(dot(e.p-centre,front.axis)>0&&!nearMarch(r,e.p,3.35f));
                    for(int j=0;j<i;++j)closest=lower(closest,len2(r.enemies[j].p-e.p));
                }
                for(int metre=1;metre<=5;++metre){
                    const auto lane=centre-front.axis*float(metre);
                    assert(onTrail(r.act,lane,.45f)&&!crossesWall(r.act,centre,lane,.45f));
                }
                ++clear;legs+=amount;
            }
        }
    }
    for(int n:counted)assert(n);
    std::printf("%d formations, %d positions, closest pair %.2fm, open rear 5m. Watch best straight line (7 slots) %.2f -> %.2f across 255 plans\n",
        clear,legs,std::sqrt(closest),oldLine/255.,line/255.);
    assert(line>oldLine&&closest>sq(.94f));
}
static void lanes(){
    for(int type:{2,9,0}){
        field(0);
        auto& e=foe(type,{8,0});
        if(type==0){e.phase=1;e.r=.92f;}
        foes(r,Dt);const int rays=type==9?3:1;
        assert(drawnBows(r.act,e)==rays&&!r.nShots);
        saved=r;
        const V axis=e.dir;
        for(int t=0;t<60;++t){
            if(t<30)r.p=walkRoom(r,r.p,r.p+V{0,.04f},.35f);
            foes(r,Dt);if(r.nShots)break;
            assert(!len2(axis-e.dir));
        }
        assert(r.nShots==rays&&!e.warn);
        for(int j=0;j<rays;++j){
            const auto path=arrowPath(saved.act,saved.enemies[0],j);
            assert(len2(r.shots[j].vel-path.axis*8)<.0001f);
        }
        const float health=r.hp;
        for(int t=0;t<125;++t)projectiles(r,Dt);
        assert(r.hp==health&&!r.nShots);
        r=saved;
        for(int t=0;t<60&&!r.nShots;++t)foes(r,Dt);
        for(int t=0;t<125;++t)projectiles(r,Dt);
        assert(r.hp<health);
        std::printf("attacker %d, rays %d, locked %.2fs, still %.1f damage, 1.2m walk 0\n",type,rays,saved.enemies[0].warn,health-r.hp);
        if(!type){e.clock=0;foes(r,Dt);assert(r.nZones&&!drawnBows(r.act,e));}
    }
    field(3);
    auto& wall=land(r.act).solids[0];auto& archer=foe(2,{4,0});
    archer.p=wall.p-wall.axis*(wall.half.x+2);archer.dir=wall.axis;
    r.p=wall.p+wall.axis*(wall.half.x+2);
    assert(arrowPath(r.act,archer,0).distance<2.f);
    foes(r,Dt);assert(!archer.warn&&!r.nShots);
    field(2);auto& bow=foe(2,{6,0});
    foe(1,{5,2}).warn=.8f;foe(1,{5,-2}).warn=.8f;
    foes(r,Dt);assert(!bow.warn&&!r.nShots);
    field(1);
    auto& guard=foe(5,{4,0});auto& friendBehind=foe(2,{7,0});auto& flank=foe(0,{4,3});
    foes(r,Dt);assert(guard.warn>1&&friendBehind.ward&&!flank.ward);
    const V held=guard.dir;
    hit(r,guard,100,false,true);float front=1000-guard.hp;
    r.p.x+=6;foes(r,Dt);assert(!len2(held-guard.dir));
    hit(r,guard,100,false,true);float rear=1000-front-guard.hp;
    assert(front<rear*.5f);r.p.x-=6;guard.chill=1;float hp=guard.hp;
    hit(r,guard,100,false,true);assert(guard.hp<=hp-rear+.01f);
    std::printf("guard front %.1f vs flank %.1f, frost bypass, ward behind only. Obstacle and pressure gate OK\n",front,rear);
}

static int rangeTest(Approach formation,int perk,float sideStep,bool helm=false){
    field(2);r.artRank(0)=1;
    if(helm)r.gear.pieces[1]=makePiece(3,11);
    if(perk)r.perks[perk]=1;
    for(int j=0;j<7;++j){
        auto slot=rankSlot(formation,j);
        foe(slot.type,{slot.depth,slot.offset});
    }
    r.p.y+=sideStep;
    const V aim=normal(r.enemies[0].p-r.p);
    shoot(r,r.p,aim*30,20,1);r.shots[0].crit=false;
    for(int t=0;t<65;++t)projectiles(r,Dt);
    int contacts=0,marked=0;
    for(int j=0;j<r.nEnemies;++j){
        auto& e=r.enemies[j];contacts+=e.hp<1000;marked+=e.mark>0;
        if(e.mark)assert(helm&&len2(e.p-r.p)>49);
    }
    if(helm)assert(marked>0);
    if(!helm&&!sideStep)std::printf("  %s perk %d, distinct %d, total %.1f\n",formation==Approach::File?"file":"wings",perk,contacts,r.dealt);
    return contacts;
}
static void ranger(){
    for(auto shape:{Approach::File,Approach::Wings}){
        int base=rangeTest(shape,0,0),pierce=rangeTest(shape,2,0);
        int displaced=rangeTest(shape,2,5),ricochet=rangeTest(shape,3,0);
        assert(rangeTest(shape,2,0,true)==pierce);
        if(shape==Approach::File)assert(pierce>base&&pierce>displaced);
        assert(ricochet>=2);
        std::printf("Ranger %s distinct hits: base %d pierce %d after 5m sidestep %d ricochet %d, Far Eye marks at >7m\n",
            shape==Approach::File?"file":"wings",base,pierce,displaced,ricochet);
    }
}
static void knight(){
    for(int kit:{0,1,2}){
        field(0,4);r.artRank(3)=1;
        if(kit==1)r.gear.pieces[0]=makePiece(1,11);
        if(kit==2)r.gear.pieces[2]=makePiece(2,11);
        auto& sentinel=foe(0,{7,0});sentinel.phase=1;sentinel.r=.92f;
        for(int i=0;i<62&&!r.nShots;++i)foes(r,Dt);
        assert(r.nShots==1);
        while(r.nShots&&len2(r.p-r.shots[0].p)>sq(2))projectiles(r,Dt);
        swing(r,r.dir,{3,1},false);
        assert(!r.nShots&&r.parries==1&&r.line.ember==10);
        auto& target=foe(0,{1,0});swing(r,r.dir,{3,1},false);assert(!r.line.ember&&target.hp<1000);
        float heavy=1000-target.hp;
        field(0,4);r.artRank(3)=1;
        if(kit==1)r.gear.pieces[0]=makePiece(1,11);
        if(kit==2)r.gear.pieces[2]=makePiece(2,11);
        if(kit==2){
            for(int j=0;j<4;++j){foe(0,{4,0}).hp=0;defeat(r);}
            assert(r.shield>0);
        }else r.shield=8;
        r.nFx=0;
        foe(0,{1,0});
        for(int i=0;i<3;++i)swing(r,r.dir,{3,1},false);
        assert(r.line.ember==1);
        swing(r,r.dir,{3,1},false);assert(!r.line.ember);
        std::printf("Knight kit %d, one parry -> charged swing %.1f total, three guarded swings -> smaller charge spent\n",kit,heavy);
    }
}
static void necro(){
    for(bool hollow:{false,true})for(bool full:{false,true}){
        field(8,3);r.artRank(0)=r.artRank(1)=1;
        if(hollow)r.gear.pieces[5]=makePiece(4,11);
        if(full)r.shield=r.shieldCap();
        auto& dead=foe(0,{5,0});dead.hp=0;defeat(r);assert(remains(r)==1);
        auto& next=foe(0,{6,0});saved=r;
        r.p.x+=5;advanceArts(r);assert(remains(r)==int(full));
        assert((next.hp<1000)==(hollow&&!full));
        const float gained=r.shield-saved.shield,echo=1000-next.hp;
        r=saved;
        for(int i=0;i<220;++i)advanceArts(r);
        assert(remains(r)==1);
        Input shift{};shift.skill=true;technique(r,shift);
        assert(!remains(r)&&next.hp<1000);
        std::printf("Necromancer guard %s reliquary %d, collect +%.0f shield %.0f echo vs hold 3.67s %.0f detonation\n",full?"full":"low",int(hollow),gained,echo,1000-next.hp);
    }
    field(8,4);r.artRank(5)=1;auto& single=foe(20,{5,0});single.age=12;
    for(int i=0;i<3;++i){
        shoot(r,r.p,{32,0},10,1);for(int t=0;t<22;++t)projectiles(r,Dt);
    }
    assert(!single.mark&&r.line.target==single.uid&&r.line.ember>0&&r.skill.minions[0].life>0&&!r.kills);
    for(int distance:{4,8}){
        field(8);auto& pet=r.skill.minions[0];pet.life=8;
        for(int i=0;i<4;++i){
            r.nEnemies=0;auto& victim=foe(0,{float(distance),0});pet.p=victim.p;
            for(int j=0;j<2;++j){pet.wait=0;technique(r,{});}
            assert(r.power.hits==i+1&&r.shield==(distance==4?lower(i+1,3)*2:0));
        }
    }
    for(int element:{1,2,4}){
        field(8);auto& pet=r.skill.minions[0];pet.life=8;
        auto& victim=foe(0,{4,0});pet.p=victim.p;
        if(element==1)victim.burn=2;
        if(element==2)victim.chill=2;
        if(element==4)victim.mark=2;
        for(int j=0;j<2;++j){pet.wait=0;technique(r,{});}
        assert(r.power.hits==1&&r.shield==2);
    }
    for(int distance:{4,8}){
        field(8);auto& pet=r.skill.minions[0];pet.life=8;
        auto& victim=foe(0,{float(distance),0});pet.p=victim.p;
        orderLegion(r,victim);assert(r.line.target==victim.uid);
        for(int j=0;j<2;++j){pet.wait=0;technique(r,{});}
        assert(r.power.hits==1&&r.shield==(distance==4?8:4));
        for(int j=0;j<130;++j)advanceArts(r);
        pet.wait=0;technique(r,{});assert(r.shield==(distance==4?8:4));
    }
    std::puts("PASS ordered skeleton guard, 3 foreign statuses excluded, expiry and per-target limits");
    std::puts("Solo target summoned on 3rd hit, 4 distinct targets twice at 4m/8m -> 6/0 shield");
}
static void flanks(){
    // Each hero can change the outcome with the exact same flank closing.
    for(int hero:{1,3,4,5,6,7}){
        field(hero);auto& e=foe(0,{2,0});
        if(hero==1){r.artRank(2)=1;dashArts(r);assert(!e.mark&&e.vel.x<0);}
        if(hero==3){r.artRank(1)=1;castArts(r,r.p,r.p+V{9,0});r.p.x+=9;}
        if(hero==4||hero==7){r.artRank(hero==4?1:3)=1;dashArts(r);r.p.y+=5;}
        if(hero==5){
            r.artRank(1)=1;
            for(int j=0;j<3;++j)swing(r,r.dir,{3,1},false);
            dashArts(r);assert(r.line.streak==2);
            const float before=e.hp;
            r.dashDir={-1,0};dashArts(r);assert(!r.line.streak&&!e.mark&&before-e.hp==50);
        }
        if(hero==6){
            r.artRank(0)=1;castArts(r,r.p,e.p);
            Input shift{};shift.skill=true;technique(r,shift);assert(!remains(r)&&e.chill);
        }
        for(int i=0;i<54;++i)advanceArts(r);
        if(hero!=1)assert(e.hp<1000);
        if(hero==4)assert(e.burn);
        if(hero==7)assert(!e.chill&&e.mark);
        std::printf("hero %d delayed/position interaction: dealt %.1f, marked %d chilled %d burning %d\n",hero,1000-e.hp,int(e.mark>0),int(e.chill>0),int(e.burn>0));
    }
}

static void assist(){
    for(int size:{2,3,4}){
        const int ids[]={8,8,8,8};
        seats.begin(83,ids);seats.enterAct();seats.count=size;seats.connected=(1<<size)-1;
        group=&seats;auto& w=seats.world;
        for(auto& h:seats.heroes){
            h.p=land(w.act).sites[3].p;h.artRank(1)=1;
        }
        personal(w,seats.heroes[0]);
        float firstXP=0;
        for(int beat=0;beat<3;++beat){
            assert(enlist(w,0,0,w.p+V{3,0}));
            auto& e=w.enemies[0];e.breed=0;e.hp=e.maxHp=1000;
            if(!beat)for(int i=1;i<size;++i){
                seats.select(i);w.skill.minions[0]={e.p,{1,0},8,0};technique(w,{});
                assert(e.powerHit&(1<<i));
            }
            seats.select(0);e.secondary=beat==2;
            const float xp=w.xp;
            hit(w,e,5000);defeat(w);assert(!w.nEnemies);
            if(!beat)firstXP=w.xp-xp;
            else if(beat==1)assert(firstXP>0&&std::abs(w.xp-xp-firstXP)<.001f);
            seats.select(0);
            assert(seats.scores[0].kills==beat+1&&remains(w)==(beat?2:1));
            for(int i=1;i<size;++i)assert(!seats.scores[i].kills&&remains(seats.heroes[i])==1);
        }
        const float earned=w.xp;defeat(w);
        assert(w.xp==earned&&seats.scores[0].kills==3);
        group=nullptr;
        std::printf("%d identical heroes: assisted, unassisted and secondary kills 3; bones 2 for finisher, 1 per helper, no extra credit\n",size);
    }
}
static void crowd(){
    const int ids[]={8,2,2,8};
    seats.begin(83,ids);seats.enterAct();seats.count=4;seats.connected=15;
    group=&seats;auto& w=seats.world;float clearance=1.e6f;
    for(int plan=1;plan<=255;++plan)for(int site:{1,2,3,7}){
        w.act.plan=uint8_t(plan);w.act.beat[site]=uint8_t(plan%marchPacks(site));
        auto f=frontFor(w.act,site);const V c=land(w.act).sites[site].p;
        for(int i=0;i<4;++i)seats.heroes[i].p=c+rot(f.axis,(i-1.5f)*.54f)*9.f;
        personal(w,seats.heroes[0]);w.nEnemies=0;w.nFx=0;w.act.live[site]=0;
        for(int beat=0;beat<2;++beat)marchPulse(w,site,21);
        assert(w.nEnemies==42);
        for(int i=0;i<42;++i){
            auto& e=w.enemies[i];
            assert(onTrail(w.act,e.p,.6f)&&!crossesWall(w.act,c,e.p,.6f)&&dot(e.p-c,f.axis)>0);
            for(auto& h:seats.heroes)clearance=lower(clearance,len2(h.p-e.p));
        }
    }
    group=nullptr;assert(clearance>sq(3.35f));
    std::printf("4 heroes camping the front, 1020 double arrivals, minimum hero clearance %.3fm\n",std::sqrt(clearance));
}

static void switchTarget(){
    const int ids[]={0,2,8,6};
    for(int size:{2,4}){
        seats.begin(83,ids);seats.enterAct();seats.count=size;seats.connected=(1<<size)-1;
        group=&seats;auto& w=seats.world;
        const V c=land(w.act).sites[1].p;
        for(int i=0;i<4;++i)seats.heroes[i].p=c+V{0,3.f*i};
        personal(w,seats.heroes[0]);assert(enlist(w,1,9,c+V{8,0}));
        auto& bow=w.enemies[0];bow.clock=0;bow.age=2;
        foes(w,Dt);assert(drawnBows(w.act,bow)==3);
        const V locked=bow.dir;
        w.p.y-=4;seats.heroes[1].p=c+V{6,2};
        for(int i=0;i<60&&!w.nShots;++i){
            foes(w,Dt);
            assert(group->current==1&&len2(bow.dir-locked)<.0001f);
        }
        assert(w.nShots==3&&len2(w.shots[1].vel-locked*8)<.0001f);
        std::printf("party %d, new nearest seat at release, host retained 3 original rays\n",size);
        group=nullptr;
    }
}
int main(){std::setvbuf(stdout,nullptr,_IONBF,0);maps();lanes();ranger();knight();necro();flanks();assist();crowd();switchTarget();}
