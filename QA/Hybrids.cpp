// Host combat, new card storage, equipment and pick order. No user data.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Run r;
static Team t;
static Enemy& prepare(int hero,float d=1){
    start(r,{},712,hero);beginAct(r);r.nEnemies=1;r.shield=0;
    auto& e=r.enemies[0];e={};e.p=r.p+V{d,0};e.hp=e.maxHp=10000;e.uid=++r.serial;e.r=.4f;
    return e;
}
static void award(int id){
    r.reward=true;r.choice[0]=id;choose(r,0);
}
static void necro(){
    static_assert(sizeof(Run)==sizeof(Campaign)+57456+sizeof(PersonalLoot)+sizeof(Survey)+sizeof(ShardPouch)+sizeof(Imprint)+4&&sizeof(Arsenal)==728+sizeof(Wardrobe)&&sizeof(Collection)==760+sizeof(Wardrobe));
    for(bool leg:{false,true}){
        for(float d:{1.f,1.25f,2.f}){
            auto& e=prepare(8);r.gear.pieces[5]=packGear(4,leg?19:5);
            r.artRank(0)=r.artRank(1)=1;traceAt(r,r.p+V{d,0},8);advanceArts(r);
            shiftArts(r,{});float hp=e.hp;
            assert(r.shield==(d<1.25f?4:leg?2:1));
            assert(10000-hp==(d<1.25f?(leg?24:16):68));
            shiftArts(r,{});advanceArts(r);assert(e.hp==hp&&!r.line.nodes[0].life);
        }
        prepare(8);r.gear.pieces[5]=packGear(4,leg?22:10);r.artRank(1)=1;
        for(int j=0;j<5;++j)traceAt(r,r.p,8);
        shiftArts(r,{});assert(r.shield==(leg?6:3));
    }
    auto& victim=prepare(8);victim.hp=1;r.gear.pieces[5]=packGear(4,10);
    r.artRank(0)=1;r.shield=60;traceAt(r,r.p,8);advanceArts(r);assert(r.line.nodes[0].life);
    r.shield=0;advanceArts(r);assert(victim.hp<=0&&victim.secondary);defeat(r);
    for(auto n:r.line.nodes)assert(!n.life);
    for(int n:{0,1,3}){
        auto& e=prepare(8);r.artRank(3)=r.artRank(10)=r.artRank(11)=1;r.dashCD=3;
        for(int j=0;j<n;++j)r.skill.minions[j]={r.p,r.dir,8,.2f};
        Input in{};in.skill=true;technique(r,in);
        assert(r.nShots==8&&!e.chill&&r.dashCD==(n?3:1)&&r.shield==3*n);
        assert(bool(r.signature.echo)==bool(n));
    }
    for(int i=3;i<=22;++i){
        prepare(8);Collection c{};int funds=100;
        assert(c.rack.receive(Reliquary,packGear(4,i))&&c.rack.change(Reliquary,Wear,funds)&&c.rack.sound());
        r.gear=c.worn();assert(r.hollow()&&valid(r.gear)&&grade(r.gear.pieces[5])==(i-3)/4);
        assert(std::abs(powerDelay(r)-14*(1-.01f*i))<.001f);
        auto invalid=r.gear;invalid.pieces[0]=packGear(7,i);assert(!valid(invalid));
        c.rack.store(Reliquary,packGear(4,i));
        assert(c.rack.change(Reliquary,Wear,funds)&&c.rack.change(Reliquary,Salvage,funds));
        assert(c.rack.manage(0,1,funds)&&c.rack.sound()&&c.worn().pieces[5]==r.gear.pieces[5]);
    }
    int found=0;
    for(int i=1;i<1000;++i){int at;auto item=actPiece(i,4,0,at,0,3);if(at==Reliquary){assert(design(item)==4);++found;}}
    assert(found>0);
    std::puts("PASS Necromancer solo: collect vs blast, cap, echo isolation, empty vs active casts, loot, 20 rolls and vault");
}
static void support(){
    prepare(8);r.shield=59;award(DeepReserve);assert(r.shield==69&&r.shieldCap()==70);
    protect(r,10);assert(r.shield==70);award(QuickReprieve);
    r.power.cooldown=4;r.enemies[0].hp=0;r.enemies[1]=r.enemies[0];r.nEnemies=2;
    defeat(r);assert(r.power.cooldown==3.5f);
    for(int i=0;i<61;++i)advanceArts(r);
    assert(!r.line.tempo);
    for(int n:{2,4}){
        const int ids[]={0,8,2,8};t.begin(191,ids);t.count=n;t.connected=(1<<n)-1;
        auto& w=t.world;w.fire=20;w.waveTime=1;
        for(auto& h:t.heroes)h.fire=20;
        auto& h=t.heroes[n-1];h.skill.minions[0]={h.p,{1,0},8,0};
        h.rules.reserved[1]=3;h.power.cooldown=5;h.shield=70;
        auto& e=w.enemies[0];e={};e.p=h.p+V{.75f,0};e.uid=++w.serial;e.r=.5f;e.hp=e.maxHp=1;w.nEnemies=1;
        t.tick(t.connected);t.tick(t.connected);
        assert(t.scores[n-1].kills==1&&t.scores[0].kills==0);
        assert(h.power.cooldown>4.4f&&h.power.cooldown<4.5f);
        t.view(n-1,r);assert(r.shieldCap()==70&&r.line.tempo>0);
        t.view(0,r);assert(!r.line.tempo&&r.shieldCap()==60);
    }
    std::puts("PASS Deep Reserve and Quick Reprieve: one kill credit, shared time cap, distinct host and owner");
}
static void paths(){
    static constexpr int plans[][3]={
        {0,3,5},{1,6,7},{4,5,10},{2,8,9},{11,8,5},
        {0,5,4},{1,7,10},{2,4,7},{6,4,5},{3,8,9},
        {0,6,4},{4,3,5},{1,8,9},{2,6,10},{7,11,10},
        {0,8,3},{1,6,2},{9,8,5},{5,4,3},{10,11,6},
        {0,5,7},{3,7,6},{2,10,0},{11,5,4},{8,1,9},
        {0,3,4},{1,4,5},{2,8,5},{6,3,9},{11,10,5},
        {0,8,9},{1,5,11},{2,7,11},{6,9,4},{3,7,5},
        {4,5,10},{0,1,2},{2,6,8},{3,7,6},{9,8,0},
        {4,8,2},{11,10,5},{0,5,7},{1,6,9},{3,7,10}
    };
    static_assert(sizeof(plans)/sizeof(plans[0])==NPilots*5);
    for(int i=0;i<NPilots*5;++i)for(bool gear:{false,true}){
        const int k=i/5;
        start(r,{},861+i,k);beginAct(r);
        if(gear)r.gear.pieces[5]=packGear(k==8?4:3,11);
        for(int a:plans[i]){
            assert(!r.artRank(a)&&partnerArt(k,a)!=a&&partnerArt(k,a)>=0&&partnerArt(k,a)<ClassCards);
            r.artRank(a)=1;
        }
        assert(!r.act.legacyLoot()&&valid(r));
        for(int f=0;f<60*30&&!r.dead;++f){
            if(r.reward)choose(r,0);
            step(r,autopilot(r));if(!(f%60))assert(valid(r));
        }
        assert(r.dealt>0&&valid(r));
    }
    std::puts("PASS 45 mixed sets, with and without an amulet, 90 simulated openings");
}
// Five arts absent from the original example trios. Follow normal draws
// until a variant can actually be played, then require its specific effect.
static void variants(){
    constexpr int heroes[]={1,3,5,6,7},arts[]={11,7,7,10,11},links[]={3,1,3,1,0};
    for(int row=0;row<5;++row){
        const int key=arts[row],other=links[row];bool found=false;
        for(unsigned seed=1;seed<512&&!found;++seed){
            start(r,{},seed,heroes[row]);beginAct(r);
            for(int level=2;level<=12;++level){
                r.level=r.act.offered=level;actHand(r);
                int pick=0;
                if(r.gift==Normal)for(int j=0;j<3;++j){
                    const int a=r.choice[j]-NPerks;
                    if(a==key&&!r.art(key)){pick=j;break;}
                    if(a==other&&!r.art(other))pick=j;
                }
                choose(r,pick);assert(!r.reward&&valid(r));
                if(!r.art(key)||!r.art(other))continue;
                auto& foe=r.enemies[0];foe={};r.nEnemies=1;
                foe.uid=++r.serial;foe.p=r.p+V{1,0};foe.hp=foe.maxHp=10000;foe.r=.45f;
                r.dir={1,0};r.nShots=0;
                if(row==0){signatureShift(r);assert(!foe.burn&&foe.hp<10000);}
                if(row==1){
                    const V startAt=r.p;castArts(r,r.p,foe.p);r.p.y+=3;
                    signatureDash(r);assert(r.nShots==r.art(key)&&len2(r.shots[0].p-startAt)<.01f);
                }
                if(row==2){
                    foe.p=r.p+V{6,0};r.fire=r.pulse=20;
                    Input in{};in.dash=true;in.move=r.dir;
                    pilot(r,in);for(int frame=0;frame<13;++frame)pilot(r,{});
                    assert(!foe.mark&&!foe.burn&&foe.hp<10000);
                }
                if(row==3){signatureShift(r);assert(r.nShots==r.art(key));}
                if(row==4){
                    r.hp=20;signatureShift(r);swing(r,r.dir,{2,1},false);
                    assert(foe.mark>0&&r.hp>20);
                }
                std::printf("PASS variant hero=%d arts=%d,%d seed=%u level=%d\n",r.pilot,key,other,seed,level);
                found=true;break;
            }
        }
        assert(found);
    }
}
static void guards(){
    for(int rank=1;rank<=3;++rank){
        auto& e=prepare(8);r.perks[11]=rank;
        group=&t;
        for(int seat:{3,0,1,2}){
            t.current=seat;
            assert(std::abs(opening(r,e)-1-.01f*rankValue(11,rank))<.0001f);
            assert(opening(r,e)==1);
        }
        assert(e.opened==15);group=nullptr;
        for(int marked:{0,1,6}){
            auto& b=prepare(7);b.hp=b.maxHp=10000;
            for(int i=1;i<6;++i){r.enemies[i]=b;r.enemies[i].uid=++r.serial;}
            for(int i=0;i<marked;++i)r.enemies[i].mark=4;
            r.nEnemies=6;r.talents=rank==1?0:1<<7;
            Input in{};in.skill=true;technique(r,in);
            assert(r.shield==lower(4,marked)*(rank==1?5:8));
        }
        prepare(8);r.spec=1;r.artRank(10)=uint8_t(rank);r.power.cooldown=10;
        assert(readyForHand(r,r,NPerks+10,0,0)==(rank<MaxRank));
        shiftArts(r,{});assert(!r.signature.echo&&r.power.cooldown==10);
        r.skill.minions[0]={r.p,r.dir,8,.2f};
        shiftArts(r,{});assert(!r.signature.echo&&r.power.cooldown==10-r.art(10));
    }
    int changed=0;
    for(unsigned seed=1;seed<=1024;++seed){
        int prev=0,now=0;
        const auto a=actPiece(seed,4,0,prev,0,3,true),b=actPiece(seed,4,0,now,0,3,false,true);
        assert(prev<Reliquary&&grade(a)==grade(b)&&roll(a)==roll(b)&&gearSlotOf(prev)==gearSlotOf(now));
        if(a!=b){++changed;assert(gearSlotOf(prev)==5);}
    }
    assert(changed>0);
    std::puts("PASS per-seat opener, Judgment guard cap, Bone Lord cooldown, legacy drop table across 1024 seeds");
}
static void crossLinks(){
    for(float d:{6.f,7.f,7.1f,9.f})for(bool helm:{false,true}){
        auto& e=prepare(2,d);r.artRank(3)=1;
        if(helm)r.gear.pieces[1]=packGear(3,7);
        e.hp=e.maxHp=3;
        shoot(r,e.p-V{.1f,0},{20,0},50,1);projectiles(r,Dt);
        const bool triggers=helm&&d>7;
        assert(e.hp<=0&&bool(e.mark)==triggers);
        int before=r.nShots;defeat(r);
        assert(r.nShots-before==(triggers?r.art(3):0));
    }
    for(bool parry:{false,true}){
        prepare(0);r.artRank(3)=1;
        if(parry){
            r.shots[0]={};r.nShots=1;r.shots[0].hostile=true;r.shots[0].p=r.p+V{.9f,0};
            swing(r,{1,0},{2,1},false);
            assert(!r.nShots&&r.line.ember==10);
        }else{
            r.shield=10;
            for(int n=0;n<3;++n)swing(r,{1,0},{2,1},false);
            assert(r.line.ember==1);
        }
        swing(r,{-1,0},{2,1},false);assert(r.line.ember);
        swing(r,{1,0},{2,1},false);assert(!r.line.ember);
    }
    std::puts("PASS Far Eye into Wild Hunt on lethal hit beyond 7m, Knight charged parry or three guarded swings then miss and hit");
}
static void forks(){
    // Use the real personal draw, without advancing the clock or forcing cards.
    for(unsigned seed=1;seed<50000;++seed){
        start(r,{},seed,8);beginAct(r);
        r.gear.pieces[5]=packGear(4,11);
        int picked[7]{},offers[7][3]{};
        for(int level=2;level<=6;++level){
            r.level=r.act.offered=level;actHand(r);
            for(int i=0;i<3;++i)offers[level][i]=r.choice[i];
            const int want=level==2?60:level==4?61:-1;
            if(want>=0&&r.choice[0]!=want&&r.choice[1]!=want&&r.choice[2]!=want)break;
            picked[level]=want<0?0:r.choice[0]==want?0:r.choice[1]==want?1:2;
            choose(r,picked[level]);
            if(level!=6)continue;
            assert(r.art(0)&&r.art(1)&&r.hollow()&&valid(r));
            std::printf("PASS sample Necromancer with amulet, seed %u, personal draws without combat\n",seed);
            for(int l=2;l<=6;++l)std::printf("level %d choices %d %d %d take slot %d\n",l,offers[l][0],offers[l][1],offers[l][2],1+picked[l]);
            return;
        }
    }
    assert(false);
}
int main(){necro();support();guards();paths();variants();crossLinks();forks();}
