#include "Flight.cpp"
#include <cassert>
#include <iostream>
using namespace flight;
static Run r;
static Team t;
static void cards(){
    for(int id=0;id<NPerks;++id){
        start(r,{},id+1,2);
        int old=0;
        for(int k=1;k<=3;++k){
            r.reward=true;r.choice[0]=id;choose(r,0);
            assert(!r.reward&&r.perks[id]==k&&r.rankValue(id)>0&&r.rankValue(id)!=old);
            old=r.rankValue(id);
        }
        for(int j=0;j<40;++j){
            dealCards(r);
            assert(!overdrive(r));
            for(int i:r.choice)assert(i!=id);
            r.reward=false;
        }
        assert(valid(r));
    }
    for(int seed=1;seed<=500;++seed){
        start(r,{},seed,seed%9);
        dealCards(r);
        const int id=r.choice[0];
        int no[]={r.choice[1],r.choice[2]};
        choose(r,0);
        for(int k=1;k<=2;++k){
            dealCards(r);
            assert(r.choice[1]==id);
            for(int x:r.choice)for(int y:no)assert(x!=y);
            choose(r,1);
        }
        assert(r.stack(id)==3);
        dealCards(r);for(int x:r.choice)assert(x!=id);
    }
    start(r,{},777,2);
    r.talents=9;r.perks[2]=r.perks[3]=3;
    shoot(r,r.p,{1,0},20,1);
    assert(r.shots[0].pierce==17&&valid(r));
    r.shots[0].pierce=19;assert(!valid(r));
    start(r,{},222,0);r.perks[58]=2;migrateRanks(r);
    assert(r.rules.spent==1&&r.perks[58]==1);
    r.reward=true;r.choice[0]=58;choose(r,0);
    r.invuln=0;hurt(r,900,-1);
    assert(!r.dead&&r.rules.spent==2&&r.perks[58]==2);
    r.invuln=0;hurt(r,900,-1);assert(r.dead);
    std::cout<<"PASS 60 distinct rank III upgrades, retirement, two-hand cooldown, turn progression, pierce limit and legacy revival\n";
}
static void selection(){
    int ids[]={0,2,5,8};
    t.begin(5,ids);
    t.world.xp=t.world.need;t.tick(15);
    assert(t.world.reward);
    auto turn=t.turn;
    assert(!t.pick(1,turn-1,2,true)&&!t.pick(1,turn,-1,true)&&!t.pick(1,turn,3,false));
    assert(t.pick(0,turn,0,false)&&!t.answered);
    assert(t.pick(0,turn,-1,false)&&t.votes[0]==-1);
    assert(t.pick(0,turn,1,true)&&t.answered==1);
    assert(t.pick(0,turn,1,false)&&t.answered==0);
    assert(t.pick(0,turn,2,true)&&t.pick(0,turn,2,true));
    assert(t.pick(1,turn,0,true)&&t.pick(2,turn,1,false));
    assert(t.answered==3);
    int picks[]={t.heroes[0].choice[2],t.heroes[1].choice[0],t.heroes[2].choice[1]};
    t.resolve();t.resolve();
    assert(t.automatic==12&&!t.world.reward);
    for(int i=0;i<4;++i){
        t.view(i,r);int sum=0;
        for(int v:r.perks)sum+=v;
        for(int v:r.line.ranks)sum+=v;
        assert(valid(r)&&sum==1);
        if(i<3)assert(r.stack(picks[i])==1);
    }
    t.world.xp=t.world.need;t.tick(7);
    assert(t.world.reward&&!t.pick(1,turn,2,true));
    std::cout<<"PASS deselect, unlock, repick, stale commands, confirmed, provisional and empty seats, one reward per hero\n";
}
static void difficultyTest(){
    int rare0=0,legend0=0;
    for(int c=0;c<4;++c){
        start(r,{},111,0);r.rules.challenge=c;
        auto stats=r.challenge();
        assert(waveSize(r)==(48*stats.density+50)/100);
        r.waiting=1;spawn(r,1,{7,0});
        assert(std::abs(r.enemies[0].hp-enemyLife(1,1)*stats.life/100.f)<.01f);
        hurt(r,10,1);assert(std::abs(r.incoming-stats.damage*.1f)<.01f);
        for(int j=0;j<100;++j)earn(r,1);
        assert(r.coins==100+stats.loot);
        r.rules.challenge=4;assert(!valid(r));
        start(r,{},123,0);r.rules.challenge=c;embark(r,3);takeRoad(r,0);
        r.waiting=1;spawn(r,0,{7,0});
        assert(valid(r));
        int rare=0,legend=0,exclusive=0;
        for(int k=1;k<=10000;++k){
            int slot=0;auto v=spoils(111,k,0,slot,0,c);
            Loadout gear;gear.pieces[slot/Houses]=v;
            assert(valid(gear));
            rare+=grade(v)>=1;legend+=grade(v)>=3;
            if(roll(v)>18){++exclusive;assert(roll(v)==18+c&&grade(v)==4);}
        }
        assert(rare>rare0&&legend>legend0&&(c?exclusive>0:exclusive==0));
        rare0=rare;legend0=legend;
        std::cout<<"PASS difficulty="<<c<<" rares="<<rare<<" legendary="<<legend<<" exclusive="<<exclusive<<" /10000\n";
    }
}
int main(){cards();selection();difficultyTest();}
