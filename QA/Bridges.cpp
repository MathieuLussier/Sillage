// Deliberately isolated combat fixtures. Pivots.cpp tests acquisitions in real runs.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Team t,save;
static Run run,copy,other;
static Run& setup(int k,int art,int rank){
    auto& r=run;
    start(r,{},47,k);beginAct(r);r.dir=r.dashDir={1,0};
    r.shield=0;r.fire=30;r.pulse=20;r.artRank(art)=uint8_t(rank);
    r.nEnemies=1;auto& e=r.enemies[0];e={};e.p=r.p+V{1,0};
    e.uid=++r.serial;e.r=.35f;e.hp=e.maxHp=10000;e.age=5;
    return r;
}
static int bones(const Run& r){
    int countLive=0;
    for(const auto& n:r.line.nodes)countLive+=n.life>0;
    return countLive;
}
static void combat(int rank){
    auto& r=run;
    auto& e=r.enemies[0];
    Input shift{};shift.skill=true;
    setup(0,1,rank);r.artRank(3)=1;
    traceAt(r,r.p,Dt);r.nShots=3;
    for(int i=0;i<3;++i){r.shots[i]={};r.shots[i].p=r.p;r.shots[i].life=3;r.shots[i].hostile=i!=1;}
    advanceArts(r);assert(r.parries==1&&r.line.ember==10&&r.nShots==2&&!r.shots[1].hostile);
    advanceArts(r);assert(r.parries==1);
    setup(1,0,rank);swing(r,r.dir,{3,1},false);assert(!r.shield&&!e.mark);
    r.nEnemies=2;r.enemies[1]=e;r.enemies[1].uid=++r.serial;
    r.line.guard=0;swing(r,r.dir,{3,1},false);assert(r.shield==3);
    r.artRank(1)=1;castArts(r,r.p,e.p);assert(!r.shield&&r.line.ember==3);
    setup(2,2,rank);e.p=r.p+V{5,0};springTrap(r,r.p);assert(e.hp==10000);
    e.mark=1;springTrap(r,r.p);assert(e.hp<10000&&!e.chill);
    setup(3,2,rank);r.signature.origin=r.p;r.p.x+=5;r.line.ember=4;
    dashArts(r);assert(r.signature.lock==4&&e.hp<10000);
    const float dmg=10000-e.hp;dashArts(r);assert(10000-e.hp<1.7f*dmg);
    setup(4,7,rank);r.hp-=20;r.power.focus=r.p;r.power.ticks=150;
    Input go{};go.dash=true;go.move=r.dir;
    const float hp=r.hp;
    pilot(r,go);assert(r.line.ember&&r.hp==hp+2);
    for(int j=0;j<14;++j)pilot(r,{});
    assert(!r.line.ember&&r.hp==hp+6);
    setup(5,1,rank);for(int j=0;j<3;++j)swing(r,r.dir,{3,1},false);
    assert(r.line.streak==2&&!(elements(r)&4));dashArts(r);assert(r.line.streak==2&&!e.mark);
    const float old=e.hp;r.dashDir={-1,0};dashArts(r);assert(!r.line.streak&&!e.mark&&e.hp==old-50);
    const float after=e.hp;dashArts(r);assert(e.hp==after);
    for(int hail=0;hail<2;++hail){
        setup(6,hail?3:0,rank);traceAt(r,r.p,1,hail!=0);traceAt(r,r.p+V{12,0},1);
        technique(r,shift);assert(!r.line.nodes[0].life&&r.line.nodes[1].life&&e.chill>0&&!e.mark);
        const float once=e.hp;for(int j=0;j<50;++j)advanceArts(r);assert(e.hp==once);
    }
    for(int marked:{0,1}){
        setup(7,4,rank);r.nEnemies=2;r.enemies[1]=e;r.enemies[1].uid=++r.serial;
        const int next=r.enemies[1].uid;e.mark=float(marked);e.hp=0;addWounds(r,e.uid,5);defeat(r);
        assert(r.nEnemies==1&&e.uid==next&&woundCount(r,next)==2*marked);
    }
    setup(8,1,rank);r.power.cooldown=8;r.skill.minions[0]={e.p,r.dir,2,0};
    technique(r,shift);assert(bones(r)==1&&r.power.cooldown==8);
    r.skill.cooldown=0;technique(r,shift);assert(!bones(r)&&r.power.cooldown==7);
    for(int j=0;j<5;++j)r.skill.minions[j]={e.p,r.dir,Dt,0};
    technique(r,{});assert(bones(r)==4);r.skill.cooldown=0;technique(r,shift);
    assert(!bones(r)&&r.power.cooldown==5&&valid(r));
    std::printf("PASS rank %d, nine distinct actions and negative controls\n",rank);
}
static void relay(){
    const int ids[]={8,4,5,8};
    t.begin(199,ids);t.enterAct();t.connected=7;t.count=3;
    auto& h=t.heroes[1];h.artRank(7)=1;h.power.focus=h.p;h.power.ticks=150; // Between two automatic pulses, isolate the landing heal.
    for(auto& a:t.heroes){a.hp=a.maxHp-20;a.p=h.p+V{6,0};}
    h.p=h.power.focus;t.heroes[2].p=h.p+V{-2,0};
    auto& w=t.world;personal(w,t.heroes[0]);t.select(1);group=&t;
    Input go{};go.dash=true;go.move={1,0};
    pilot(w,go);for(int i=0;i<14;++i)pilot(w,{});
    group=nullptr;t.select(0);
    for(int i=0;i<4;++i)assert(t.heroes[i].hp==t.heroes[i].maxHp-20+(i==0?4:i==1?6:0));
    assert(t.scores[1].heals>=4);
    std::puts("PASS visiting Paladin lands near host, no heal for distant or absent allies");
}
static void exchanges(){
    for(int k=0;k<9;++k)for(int seed=1;seed<=64;++seed)for(int keep=0;keep<3;++keep){
        auto& r=run;start(r,{},seed,k);beginAct(r);r.xp=r.need;step(r,{});
        assert(canRedraw(r)&&!redraw(r,-1)&&!redraw(r,3));
        copy=other=r;other.rng+=7;
        assert(redraw(r,keep)&&redraw(other,keep)&&!canRedraw(r)&&valid(r));
        assert(r.rng==copy.rng&&r.rules.reserved[1]==copy.rules.reserved[1]&&r.xp==copy.xp&&r.level==2);
        assert(!redraw(r,keep)&&r.choice[keep]==copy.choice[keep]);
        for(int i=0;i<3;++i){
            assert(r.choice[i]==other.choice[i]&&readyForHand(r,r,r.choice[i],elements(r),0));
            if(i!=keep)for(int old:copy.choice)assert(r.choice[i]!=old);
            assert(r.choice[i]!=r.choice[(i+1)%3]);
        }
        // The declined cards legitimately change the history. Compare
        // identical hands and histories, varying only the spent flag.
        for(int j=0;j<3;++j)copy.choice[j]=r.choice[j];
        choose(r,keep);choose(copy,keep);
        for(int level=3;level<=9;++level){
            copy.level=copy.act.offered=r.level=r.act.offered=level;actHand(copy);actHand(r);
            for(int i=0;i<3;++i)assert(r.choice[i]==copy.choice[i]);
            if(level==3||level==5||level==7||level==9)assert(!canRedraw(copy)&&!redraw(copy,0));
            choose(copy,0);choose(r,0);
        }
    }
    std::puts("PASS 1728 pinned hands, all heroes and slots, no pity, XP, milestone or subsequent hand drift");
    const int ids[]={2,5,3,7};
    for(int seat=0;seat<4;++seat){
        t.begin(47,ids);t.enterAct();t.connected=15;t.count=4;
        for(int i=0;i<4;++i){earnDiscovery(t.heroes[i].act,Discovery::Tale);t.dealPersonal(i);}
        auto& h=t.heroes[seat];const int locked=h.choice[1];const int token=handNumber(h.act);
        assert(!t.pick(seat,token,6,true)&&!t.pick(seat,token,4,false)&&t.pick(seat,token,1,false));
        assert(t.pick(seat,token,4,true)&&t.votes[seat]==-1&&h.choice[1]==locked);
        assert(!t.pick(seat,token,1,true)&&!t.pick(seat,token,4,true)&&!t.pick(seat,token+1,4,true));
        for(int i=0;i<4;++i)assert(redrawn(t.heroes[i].act)==(i==seat));
        save=t;t.connected^=1<<seat;assert(!t.pick(seat,token+1,1,true));
        t=save;t.world.level=2;t.view(seat,copy);
        assert(valid(copy)&&redrawn(copy.act)&&copy.choice[1]==locked&&t.pick(seat,token+1,1,true));
        assert(h.stack(locked)==1&&h.reward&&!canRedraw(h)&&handNumber(h.act)==token+2);
        assert(!t.pick(seat,token+1,1,true)&&t.pick(seat,token+2,1,true));
    }
    std::puts("PASS every seat, saved offer, delayed packets, duplicate redraw, one receipt and queued level");
}
int main(){for(int n=1;n<=3;++n)combat(n);relay();exchanges();}
