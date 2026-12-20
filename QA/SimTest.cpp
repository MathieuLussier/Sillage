#include "Flight.h"
#include <cassert>
#include <iostream>
#include <iomanip>
#include <chrono>
#include <cstring>
#include <cstdlib>
#include <cmath>

using namespace flight;
#include "TimelineTest.inl"
static Run r, t;
static Profile p;
static void waveTest(int id,uint32_t seed,int limit,bool all=false,bool god=false,int waveIndex=1){
    start(r,p,seed,id);
    r.wave=waveIndex;
    if(all)for(int& k:r.perks)k=1;
    const auto begin=std::chrono::steady_clock::now();
    int maxCount=0,maxBullets=0,maxZones=0,choices=0;
    uint32_t events=0, oaths=0;
    int first=-1,oathCount=0;
    float guardianTime=0.f;
    bool guardian=false;
    int trackedWave=r.wave,atStart=r.kills;
    while(!r.dead&&r.seconds<limit){
        if(god)r.hp=r.maxHp;
        if(r.reward){
            ++choices;
            if(first<0)first=r.seconds;
            if(overdrive(r)){
                for(int i=0;i<3;++i)assert(r.choice[i]+1!=r.pending);
                ++oathCount;
            }
            const int nOffers=r.gift==Calling?2:3;
            for(int i=0;i<nOffers;++i){
                assert(r.choice[i]!=r.choice[(i+1)%nOffers]);
                assert(offering(r,i).name&&offering(r,i).desc);
            }
            choose(r,choices%(r.gift==Calling?2:3));
            assert(!r.reward&&stance(r).name);
            if(r.pending)oaths|=1u<<(r.pending-1);
        }
        int killsBeforeStep=r.kills;
        step(r,autopilot(r));
        if(trackedWave!=r.wave){
            assert(r.wave==trackedWave+1);
            trackedWave=r.wave;
            atStart=killsBeforeStep; // the first attack can kill on the very first frame
        }
        // Every live slot and pending reinforcement belongs to the initial count.
        if(r.kills-atStart+r.nEnemies+r.waiting!=waveSize(r))
            std::cerr<<"wave="<<r.wave<<" time="<<r.waveTime<<" kills="<<r.kills-atStart<<" live="<<r.nEnemies
                <<" pending="<<r.waiting<<" expected="<<waveSize(r)<<std::endl;
        assert(r.kills-atStart+r.nEnemies+r.waiting==waveSize(r));
        if(r.rest>0)assert(!r.waiting && !r.nEnemies && r.kills-atStart==waveSize(r));
        if(r.tick%10==0)assert(valid(r));
        if(r.event>=0)events|=1u<<r.event;
        if(!r.bosses&&r.wave==5){
            guardian=true;guardianTime+=Dt;
        }
        maxCount=std::max(maxCount,r.nEnemies);
        maxBullets=std::max(maxBullets,r.nShots);
        maxZones=std::max(maxZones,r.nZones);
    }
    assert(valid(r));
    auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
    std::cout<<id<<" "<<seed<<" "<<r.seconds<<" "<<r.wave<<" "<<r.level<<" "<<r.kills<<" "<<r.bosses<<" "<<int(r.incoming)<<" "<<int(r.dealt)<<" "<<r.lastHit<<" "<<r.bestPower<<" "<<r.coins<<" "<<choices<<" "<<maxCount<<" "<<maxBullets<<" "<<maxZones<<" "<<std::hex<<r.seen<<" "<<events<<" "<<oaths<<std::dec<<" "<<oathCount<<" "<<first<<" "<<std::setprecision(4)<<(guardian?guardianTime:0.f)<<" "<<elapsed<<std::endl;
}
static void checkSilence(){
    for(int hero=0;hero<NPilots;++hero)for(int manual=0;manual<2;++manual){
        Input input{};input.manual=manual!=0;input.aim={1,0};
        int seed=0,prior=0,muted=0;
        bool resumed=false;
        // Reproduce a naturally rolled Silence without fixing the weapon RNG stream.
        while(!muted&&seed<256){
            start(r,p,++seed,hero);
            r.wave=2;r.invuln=80;r.need=100000;
            prior=0;
            for(int n=0;n<60*30;++n){
                step(r,input);
                if(r.event>=0&&r.event!=SilenceEvent)break;
                bool shot=false;
                for(int i=0;i<r.nFx;++i)if(r.fx[i].kind==Fire)shot=true;
                if(r.event==SilenceEvent){
                    assert(!shot && r.nEnemies>0);
                    ++muted;
                }else if(muted){
                    assert(shot && r.nEnemies>0);
                    resumed=true;
                    break;
                }else if(shot)++prior;
            }
        }
        if(!prior || muted!=720 || !resumed)
            std::cerr<<"Silence seed "<<seed<<" hero "<<hero<<" manual "<<manual<<" duration "<<muted<<std::endl;
        assert(prior>0 && muted==720 && resumed);
    }
    start(r,p,42,1);r.waveTime=15;r.stage=2;r.waiting=2;r.spawn=5;r.fire=2;
    r.nEnemies=1;r.enemies[0].p={2,0};r.enemies[0].hp=r.enemies[0].maxHp=5000;
    t=r;t.event=SilenceEvent;t.eventTime=EventDuration;
    Input use{};use.cast=true;use.hasTarget=true;use.target={8,0};
    step(r,use);step(t,use);
    assert(r.dealt>0 && t.casts==1 && std::abs(t.dealt-2*r.dealt)<.01f);
    std::cout<<"Silence 18/18, auto and manual, 720 steps, immediate recovery, power damage x2"<<std::endl;
}
static void checkWaves(){
    for(int wave:{1,3,5,11,30,101,198,1000}){
        start(r,p,444+wave,0);
        r.wave=wave;r.fire=500;r.invuln=500;r.need=1000000;
        int quota=waveSize(r);
        for(int frame=0;frame<60*46;++frame){
            step(r,{});
            assert(valid(r) && !r.reward && r.wave==wave && r.rest==0);
            assert(r.nEnemies+r.waiting+r.kills==quota);
        }
        assert(r.nEnemies && (r.waiting==0 || r.nEnemies>=MaxEnemies-2));
        for(int frame=0;r.waiting && frame<60*120;++frame){
            for(int j=1;j<r.nEnemies;++j)r.enemies[j].hp=0;
            step(r,{});
            if(r.reward)choose(r,1);
            assert(r.nEnemies+r.waiting+r.kills==quota && r.rest==0 && valid(r));
        }
        assert(!r.waiting && r.nEnemies>0);
        for(int j=1;j<r.nEnemies;++j)r.enemies[j].hp=0;
        for(int frame=0;frame<125;++frame){
            step(r,{});
            if(r.reward)choose(r,0);
            assert(valid(r)&&r.nEnemies==1 && r.kills==quota-1 && !r.rest);
        }
        auto id=r.enemies[0].uid;
        t=r;
        step(t,{});
        assert(t.nEnemies==1 && t.enemies[0].uid==id && t.wave==wave);
        r.enemies[0].hp=0;
        for(int j=0;j<2;++j){step(r,{});if(r.reward)choose(r,1);}
        assert(r.kills==quota && r.rest>0 && !r.waiting && !r.nEnemies && !r.nShots && !r.nZones);
        for(int frame=0;r.wave==wave && frame<250;++frame)step(r,{});
        assert(r.wave==wave+1 && r.nEnemies && r.waiting+r.nEnemies==waveSize(r) && valid(r));
    }
    std::cout<<"finite waves 8/8, >35s, summons, cap, single survivor, last kill, next wave"<<std::endl;
}
static void checkMelee(){
    for(int k=0;k<5;++k){
        start(r,p,21,k);
        r.waveTime=1;r.waiting=1;r.spawn=2;
        r.nEnemies=2;
        for(int i=0;i<2;++i){
            Enemy& e=r.enemies[i];
            e.p={1.5f,i==0?1.f:-1.f};e.uid=i+1;e.hp=e.maxHp=500;e.clock=1;
        }
        r.nShots=1;
        r.shots[0].hostile=true;r.shots[0].p={1.4f,0};r.shots[0].dmg=1;r.shots[0].life=1;r.shots[0].r=.1f;
        Input attack;attack.manual=true;attack.aim={1,0};
        step(r,attack);
        assert(valid(r));
        assert(r.nFx>0&&r.fx[0].kind==Fire&&r.fx[0].b.x==1);
        if(k==2||k==3){
            assert(r.enemies[0].hp==500&&r.enemies[1].hp==500);
            continue;
        }
        assert(r.enemies[0].hp<500&&r.enemies[1].hp<500);
        assert(r.fx[0].c.x>=2);
        if(k==0)assert(r.parries==1);
        if(k==1){
            assert(!r.enemies[0].mark && r.shield==0 && r.signature.strikes==1);
            r.enemies[2]=r.enemies[0];r.enemies[2].p={2,0};r.enemies[2].uid=3;
            r.nEnemies=3;r.fire=0;r.nShots=0;
            step(r,attack);
            assert(r.shield==3); // three bodies in the arc
            for(int frame=0;frame<12;++frame)step(r,attack);
            assert(r.shield==5); // first impact of the loaded shot, once

        }
        if(k==4)assert(r.enemies[0].burn>0);
    }
}
static void checkPowers(){
    Input use{};use.cast=true;use.hasTarget=true;use.target={9,0};
    for(int hero=0;hero<5;++hero){
        start(r,p,123,hero);
        r.waveTime=1;r.waiting=1;r.spawn=10;r.fire=20;r.hp-=25;
        r.nEnemies=3;
        V center=hero==2?V{9,0}:V{2,0};
        for(int i=0;i<3;++i){
            auto& e=r.enemies[i];
            e.p={center.x,float(i-1)};e.uid=i+1;e.hp=e.maxHp=5000;e.clock=15;
        }
        r.nShots=1;
        auto& s=r.shots[0];
        s.p=hero==0?V{-3,0}:center;s.vel={-1,0};s.dmg=10;s.life=3;s.r=.15f;s.hostile=true;
        const float before=r.hp;
        step(r,use);
        assert(valid(r)&&r.casts==1&&r.power.ticks==Powers[hero].ticks-1);
        assert(r.bestPower==3&&r.power.hits==3&&r.power.cooldown==Powers[hero].cooldown);
        assert(r.dashCD==0&&r.parries==1);
        switch(hero){
            case 0:assert(r.nShots==1&&!r.shots[0].hostile);break;
            case 1:assert(r.enemies[0].vel.y<0);break;
            case 2:assert(r.enemies[0].mark>0&&r.power.focus.x==9);break;
            case 3:assert(r.p.x>8.9f&&!r.enemies[0].chill&&r.invuln>0);break;
            case 4:assert(r.hp>before&&r.shield>0&&r.enemies[0].burn>0);break;
        }
        Profile earned{};
        finish(earned,r);assert((earned.pilots&4)&&valid(earned));
        auto frozen=r.power;
        r.reward=true;step(r,use);
        assert(r.power.ticks==frozen.ticks&&r.power.cooldown==frozen.cooldown);
        r.reward=false;
        t=r;
        for(int tick=0;tick<15;++tick){
            step(t,use);step(r,use);
            assert(r.casts==1&&r.power.hits==t.power.hits&&r.dealt==t.dealt);
        }
        Input dodge{};dodge.dash=true;
        auto cd=r.power.cooldown;
        step(r,dodge);
        assert(r.dashCD>0 && r.casts==1 && r.power.cooldown<cd && cd-r.power.cooldown<.02f);
        while(r.power.ticks || r.power.cooldown>0){r.hp=r.maxHp;step(r,{});assert(valid(r)&&!r.reward);}
        step(r,use);assert(r.casts==2);
    }
    start(r,p,22,3);r.dashCD=1;r.power.cooldown=0;r.waveTime=1;r.waiting=1;r.spawn=2;
    use.target={100,0};step(r,use);
    assert(r.casts==1&&r.p.x<=11.01f&&r.dashCD>.9f);
    r.power.ticks=400;assert(!valid(r));
    std::cout<<"powers 5/5, first use, independent dash, distinct victims, pause, repeat, cooldown, unlock"<<std::endl;
}
static void checkPowerUpgrades(){
    Input use{};use.cast=true;use.hasTarget=true;use.target={8,0};
    for(int i=0;i<NPilots;++i){
        start(r,p,304,i);
        r.waveTime=1;r.waiting=1;r.spawn=15;r.fire=15;
        r.meta[12]=1;r.perks[25]=r.perks[27]=r.perks[32]=r.perks[34]=1;
        step(r,use);
        assert(std::abs(r.power.cooldown-.9f*.78f*Powers[i].cooldown/1.3f)<.0001f);
        assert(std::abs(powerRadius(r)-1.25f*Powers[i].radius)<.0001f);
        assert(r.slow>0 && r.shield==(i==4?15:12));
        r.perks[24]=1;
        Input dash{};dash.dash=true;
        float before=r.power.cooldown;
        step(r,dash);
        assert(std::abs(before-r.power.cooldown-.7f-Dt)<.001f);
        start(r,p,304,i);
        r.waveTime=1;r.waiting=1;r.spawn=15;r.fire=15;
        r.casts=3;r.perks[56]=1;
        step(r,use);
        assert(r.power.cooldown==0 && r.power.ticks);
        while(r.power.ticks){step(r,use);assert(r.casts==4 && valid(r));}
        step(r,use);
        assert(r.casts==5 && r.power.cooldown>0);
    }
    start(r,p,303,0);
    r.waveTime=1;r.waiting=1;r.spawn=15;r.fire=15;r.hp-=40;r.dashCD=1;
    r.perks[26]=r.perks[28]=r.perks[31]=1;
    for(int j=0;j<6;++j){
        auto& e=r.enemies[r.nEnemies++];
        e.uid=++r.serial;e.p={2,float(j)-2.5f};e.hp=e.maxHp=900;e.clock=10;
    }
    float initial=r.hp;
    step(r,use);
    assert(r.power.hits==6 && r.dashCD==0 && r.hp==initial+10);
    assert(!r.enemies[0].mark && r.enemies[0].chill>0);
    for(int tick=0;tick<22;++tick)step(r,{});
    assert(r.hp==initial+10 && r.power.hits==6);
    std::cout<<"power upgrades 5/5, cooldown stacking, radius, timed repeat, healing cap, status and dash reset"<<std::endl;
}
static void checkGoals(){
    start(r,p,1,0);
    Profile rewards{};
    rewards.runs=9;r.wave=25;r.seconds=601;r.streak=100;r.maxStreak=100;r.kills=1234;r.bosses=6;
    r.level=20;r.casts=51;r.bestPower=7;r.parries=30;r.eliteKills=10;r.secrets=1;r.shrines=5;r.seen=0x1ffffff;r.regions=31;
    for(int& v:r.perks)v=1;
    for(int& v:rewards.meta)v=1;
    finish(rewards,r);
    assert(valid(rewards)&&rewards.coins==125&&rewards.pilots==511&&rewards.goals==0x1ffffff);
    finish(rewards,r);assert(rewards.coins==125);
    r.pending=10;assert(!valid(r));
    r.pending=0;r.heat=1;r.choice[2]=9;assert(!valid(r));
}
static float norm2(V point){return point.x*point.x+point.y*point.y;}
static void checkWorlds(){
    start(r,p,10,1);
    r.pending=4;r.waveTime=1;r.waiting=1;r.spawn=10;
    for(int i=0;i<8;++i){
        auto& z=r.zones[r.nZones++];
        z.a={-3,0};z.kind=Vortex;z.r=12;z.time=z.total=3;
    }
    for(int i=0;i<60;++i)step(r,Input{{1,0}});
    assert(valid(r)&&r.p.x>1.f&&r.p.x<1.4f);
    int longest=0;
    uint32_t regions=0,regular=0,elite=0;
    for(int i=0;i<256;++i){
        start(r,p,2654435761u*(i+1),i%NPilots);
        r.wave=1+i;
        r.biome=(i/5)%5;regions|=1u<<r.biome;
        r.invuln=40;r.fire=45;
        V destination{};bool found=false;
        for(int frame=0;frame<305&&!found;++frame){
            step(r,{});
            assert(valid(r));
            for(int j=0;j<r.nEnemies;++j){
                auto& e=r.enemies[j];
                assert(norm2(e.p)<(Arena+.01f)*(Arena+.01f));
                if(frame==0)assert(norm2(e.p)>7.5f*7.5f);
                if(e.elite>=0)elite|=1u<<e.elite;
                regular|=1u<<e.type;
            }
            for(int j=0;j<r.nZones;++j)if(r.zones[j].kind==Shrine){
                destination=r.zones[j].a;found=true;
                assert(norm2(destination)<16.01f*16.01f);
                break;
            }
        }
        assert(found);
        for(int frame=0;frame<420&&!r.shrines;++frame){
            longest=std::max(longest,frame+1);
            Input input;
            input.move={destination.x-r.p.x,destination.y-r.p.y};
            step(r,input);
            if(r.reward)choose(r,0);
            assert(valid(r));
        }
        if(r.shrines==0)std::cerr<<"blocked "<<i+1<<" hero="<<r.pilot<<" pos="<<r.p.x<<","<<r.p.y<<" dest="<<destination.x<<","<<destination.y<<" reward="<<r.reward<<" t="<<r.waveTime<<" enemies="<<r.nEnemies<<" zones="<<r.nZones<<std::endl;
        assert(r.shrines>=1 && r.coins>=4);
    }
    assert(regions==31 && elite==255 && regular==0x1ffffff);
    std::cout<<"reachability 256/256 first shrines on foot, max frames="<<longest<<", all 5 regions, 25 enemy types, 8 elite variants"<<std::endl;
}
static void checkEveryPower(){
    for(int seed=1;seed<=60;++seed){
        start(r,p,seed,seed%NPilots);
        r.waveTime=1;r.waiting=1;r.spawn=60;
        for(int choice=0;choice<235;++choice){
            r.xp=r.need;
            step(r,{});
            assert(valid(r)&&r.reward);
            if(r.gift==Calling){choose(r,seed%2);continue;}
            for(int j=0;j<3;++j){
                assert(r.choice[j]!=r.choice[(j+1)%3]);
                if(!overdrive(r))assert(r.stack(r.choice[j])<MaxRank);
                else assert(r.pending!=r.choice[j]+1);
            }
            choose(r,(seed+choice)%3);
            assert(!r.reward&&valid(r));
        }
        for(int i=0;i<NPerks;++i)assert(r.perks[i]==MaxRank*int(!(i==29&&r.pilot==8)));
        for(auto n:r.line.ranks)assert(n==MaxRank);
        for(auto n:r.signature.ranks)assert(!n);
        assert(r.pending!=0);
    }
    std::cout<<"completion 60/60 seeded drafts, all compatible powers at rank III then distinct oaths"<<std::endl;
}
static void checkLegends(){
    Profile f{}; f.pilots=31;
    for(int k=0;k<5;++k){
        assert(!train(f,k,0));
        f.mastery[k]=3000;
        for(int i=0;i<3;++i){
            assert(!train(f,k,i+3)&&train(f,k,i)&&train(f,k,i+3)&&!train(f,k,i));
            start(r,f,422,k);
            assert(r.talent(i)&&r.talent(i+3)&&points(f,k)==6&&valid(r));
            assert(train(f,k,RefundTraits)&&points(f,k)==8);
        }
        start(r,f,372,k);
        const auto base=powerStats(r);
        assert(base.delay==Powers[k].cooldown&&base.ticks==Powers[k].ticks&&base.radius==Powers[k].radius);
        if(k==4)assert(std::abs(base.damage-39.9f)<.001f && base.shield==3 && base.heal==3);
        for(int i=0;i<3;++i){
            start(r,f,42,k);
            r.wave=2;r.waveTime=1;
            step(r,{});
            assert(r.reward&&r.gift==Evolution&&valid(r));
            choose(r,i);
            r.rest=0;r.wave=3;r.waveTime=1;
            step(r,{});
            assert(r.path==i+1&&r.gift==Legendary&&valid(r));
            choose(r,i);
            assert(!r.reward && (i==2||(i?r.armour:r.weapon)>0));
            r.rest=0;r.waveTime=1;r.waiting=1;r.spawn=30;r.fire=30;r.hp-=20;
            auto& e=r.enemies[r.nEnemies++];
            e.hp=e.maxHp=100000;e.p={1.8f,0};e.uid=1;e.type=0;
            Input in{};in.hasTarget=in.cast=true;in.target={2,0};
            const auto stats=powerStats(r);
            int waves=0;
            for(int j=0;j<stats.ticks;++j){
                step(r,in);in.cast=false;
                for(int l=0;l<r.nFx;++l)waves+=r.fx[l].kind==PowerWave;
                assert(valid(r));
            }
            assert(!r.power.ticks&&r.casts==1&&waves==stats.beats&&r.powerDamage>0);
        }
        start(r,f,1244,k);
        r.biome=k;r.waveTime=1;r.waiting=1;r.spawn=20;r.fire=30;
        r.nEnemies=1;r.enemies[0].hp=r.enemies[0].maxHp=100;
        r.p=fields(k)[2].point;r.hp-=12;r.power.cooldown=4;
        Shot& shot=r.shots[r.nShots++];shot.p=r.p;shot.hostile=true;shot.life=1;shot.dmg=40;
        step(r,{});
        assert(valid(r)&&!r.nShots&&!r.incoming&&r.attune==12);
        if(k==0)assert(r.hp==r.maxHp-8);
        if(k==1)assert(r.shield==8);
        if(k==2)assert(r.power.cooldown<2);
        if(k==4)assert(r.frenzy==3);
        r.nEnemies=1;r.invuln=30;r.fire=30;
        auto& boss=r.enemies[0];boss.type=20+k;boss.p={2,0};boss.maxHp=500;boss.hp=200;
        for(int i=0;i<108;++i)step(r,{});
        assert(valid(r)&&boss.phase==1&&boss.action==1&&r.nZones>=4);
    }
    for(int id=Fang;id<Mend;++id){
        start(r,f,600+id,id%5);
        if(id<Aegis)r.weapon=id;else r.armour=id;
        r.invuln=10;
        for(int i=0;i<360;++i){
            if(r.reward)choose(r,0);
            step(r,autopilot(r));
            assert(valid(r));
        }
    }
    start(r,f,688,2);r.kills=54;r.slain[5]=54;r.seen=1<<5;
    finish(f,r);assert(f.mastery[2]==3054&&f.slain[5]==54&&valid(f));
    f.talents[2]=32;assert(!valid(f));
    std::cout<<"legends 15 paths, 10 relics, 5 trees, 5 regions, 5 signature attacks, bestiary"<<std::endl;
}
static void cooperation(){
    static Team party;
    int ids[]={0,1,2,3};
    party.begin(1023,ids);
    party.tick(1);
    assert(party.world.nEnemies);
    auto& enemy=party.world.enemies[0];
    float base=enemy.maxHp;
    enemy.hp*=.5f;
    for(int mask:{3,7,15,3,1}){
        party.tick(mask);
        assert(std::abs(enemy.maxHp/base-(1.f+.7f*(party.count-1)))<.001f);
        assert(std::abs(enemy.hp/enemy.maxHp-.5f)<.001f);
    }
    party.heroes[2].dead=true;party.heroes[2].hp=0;
    for(int frame=0;frame<7800;++frame){
        if(party.world.reward){
            int selected[4]{};
            int gift=party.world.gift;
            bool stanceDraw=party.heroes[0].heat>0;
            for(int i=0;i<4;++i){
                int slot=i%party.options(i);
                selected[i]=party.heroes[i].choice[slot];
                assert(!party.vote(i,party.turn-1,slot));
                assert(!party.vote(i,party.turn,3));
                assert(party.vote(i,party.turn,slot));
                assert(!party.vote(i,party.turn,(slot+1)%3));
            }
            party.resolve();
            for(int i=0;i<4;++i){
                const auto& h=party.heroes[i];
                if(gift==Calling)assert(h.spec==selected[i]+1);
                else if(gift==Evolution)assert(h.path==selected[i]+1);
                else if(gift==Legendary)assert(selected[i]==Mend||h.weapon==selected[i]||h.armour==selected[i]);
                else if(stanceDraw)assert(h.pending==selected[i]+1);
                else assert(h.stack(selected[i]));
            }
        }
        for(int i=0;i<4;++i){
            Run state;
            party.view(i,state);
            assert(valid(state));
            party.controls[i]=autopilot(state);
            if(!party.heroes[i].dead)party.heroes[i].hp=party.heroes[i].maxHp;
        }
        party.tick(15);
    }
    assert(party.world.wave>=2&&party.world.casts>=4&&!party.heroes[2].dead);
    assert(party.heroes[0].path==1&&party.heroes[1].path==2&&party.heroes[2].path==3);
    party.world.xp=party.world.need;
    party.tick(15);
    assert(party.world.reward&&party.vote(2,party.turn,0));
    party.resolve();
    assert(party.automatic==11);
    std::cout<<"coop wave="<<party.world.wave<<" kills="<<party.world.kills<<std::endl;
}
#include "ExpeditionTest.inl"
int main(int argc,char** argv){
    expeditionCheck();
    playback_test::check();
    cooperation();
    checkLegends();
    checkSilence();checkWaves();checkMelee();checkPowers();checkPowerUpgrades();checkGoals();checkWorlds();checkEveryPower();
    assert(valid(p));
    Profile profile{};
    profile.coins=6000;
    for(int i=0;i<NMeta;++i){
        assert(buy(profile,i));assert(!buy(profile,i));
    }
    assert(valid(profile));
    assert(!buy(profile,-1)&&!buy(profile,NMeta));
    start(r,p,42,0);
    start(t,p,42,0);
    for(int frame=0;frame<7200;++frame){
        if(r.reward){choose(r,1);choose(t,1);}
        step(r,autopilot(r));step(t,autopilot(t));
        assert(r.kills==t.kills&&r.rng==t.rng&&r.dealt==t.dealt&&r.hp==t.hp&&r.xp==t.xp);
        if(frame==3000)std::memcpy(&t,&r,sizeof(Run));
        assert(valid(t));
    }
    finish(profile,r);assert(valid(profile));
    assert((profile.goals&1)&&profile.coins>0);
    r.nEnemies=MaxEnemies+1;assert(!valid(r));
    r=t;r.p.x=100000;assert(!valid(r));
    r=t;r.nShots=-2;assert(!valid(r));
    r=t;r.choice[0]=-1;assert(!valid(r));
    r=t;r.perks[7]=4;assert(!valid(r));
    start(r,p,71,0);
    while(!r.dead&&r.seconds<2000){
        if(r.reward)choose(r,0);
        step(r,{});
    }
    assert(r.dead);
    std::cout<<"idle-death "<<r.seconds<<"s cause="<<r.lastHit<<" size="<<sizeof(Run)<<std::endl;
    std::cout<<"hero seed sec wave lvl kills bosses taken dealt lastHit power coins choices maxEnemies maxShots maxZones types events oaths oathsChosen firstSec firstBossSec wallSec"<<std::endl;
    if(argc>1){
        waveTest(1,777,atoi(argv[1]),true,true,1);
        waveTest(0,888,240,false,true,101);
        return 0;
    }
    for(int id=0;id<5;++id)
        for(int s:{114,142,181,999,7,22,43,60,272,313,432,521,651,772,856,2087,2983,4627,11117,91561})
            waveTest(id,s,900);
}
