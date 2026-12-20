// Isolate conditions and channels independently of roll weights. The
// ordinary Foundry suite checks random production and saved copies.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
using namespace flight;
static int test=-1,stage=-1;
static Run r;
static Team party;
#define EXPECT(x) do{if(!(x)){std::fprintf(stderr,"test %d stage %d line %d: %s\n",test,stage,__LINE__,#x);std::exit(1);}}while(false)
static bool nearValue(float x,float y){return std::fabs(x-y)<.001f;}
static Enemy& target(float distance=1){
    auto& e=r.enemies[r.nEnemies++];e={};e.uid=++r.serial;e.age=8;e.hp=e.maxHp=1000;
    e.p=r.p+V{distance,0};e.r=.3f;return e;
}
static void reset(int hero=0){
    group=nullptr;start(r,{},788,hero);beginAct(r);r.imprint.schema=1;
    r.hp=r.maxHp*.4f;r.dashCD=r.skill.cooldown=r.power.cooldown=3;r.shield=0;
}
static void condition(Enemy& e,int key,bool pass){
    switch(key){
    case 0:e.burn=float(pass);break;
    case 1:e.chill=float(pass);break;
    case 2:e.mark=float(pass);break;
    case 3:e.hp=pass?399.f:400.f;break;
    case 4:e.hp=pass?800.f:799.f;break;
    case 5:case 6:e.p=r.p+V{pass==(key==5)?4.f:4.01f,0};break;
    case 7:r.shield=pass?6.f:0.f;break;
    case 8:r.hp=.5f*r.maxHp-(pass?1.f:0.f);break;
    case 9:r.skill.cooldown=pass?3.f:0.f;break;
    case 10:e.elite=pass?2:-1;break;
    case 11:r.dashCD=pass?3.f:0.f;break;
    }
}
static void traits(){
    constexpr float factor[]={.2f,.1f,.01f,.02f,.02f};
    constexpr float cap[]={8.f,4.f,.5f,1.f,1.f};
    int checked=0;
    for(test=0;test<120;++test)for(int tier=1;tier<=5;++tier)
    for(int points:{modMin(tier),modMax(tier)})for(int flag=0;flag<2;++flag){
        reset();
        const int effect=test%10;
        const bool enabled=flag!=0;
        auto& e=target();
        condition(e,test/10,enabled);
        const auto packed=uint16_t(((test+1)<<8)|points);
        r.gear.pieces[0]=makePiece(1,14);
        r.imprint.slots[0].lines[effect<5?0:3]=packed;
        EXPECT(modTier(points)==tier&&r.imprint.sound(r.gear));
        for(stage=0;stage<8;++stage){
            const bool direct=stage<2,crit=stage==1;
            const bool tick=stage>=4&&stage<=6;
            const int types[]={PhysicalHit,PhysicalHit,BlastHit,MinionHit,FlameHit,WoundHit,FusionHit,ArcHit};
            const bool channels[]={direct,!direct,crit,stage==3,tick};
            const float initial[]={r.shield,r.hp,r.dashCD,r.skill.cooldown,r.power.cooldown};
            r.modLock=0;
            const float multiplier=runeHit(r,e,direct,crit,tick,types[stage]);
            EXPECT(nearValue(multiplier,1+(effect<5&&channels[effect]&&enabled?.01f*points:0.f)));
            const float actual[]={r.shield-initial[0],r.hp-initial[1],initial[2]-r.dashCD,
                                  initial[3]-r.skill.cooldown,initial[4]-r.power.cooldown};
            const bool recovery=enabled&&direct&&effect>=5;
            for(int i=0;i<5;++i)EXPECT(nearValue(actual[i],recovery&&i==effect-5?factor[i]*points:0.f));
            EXPECT(r.modLock==(recovery?1.5f:0.f));
            if(recovery){
                const float total=r.hp+r.shield+r.dashCD+r.skill.cooldown+r.power.cooldown;
                runeHit(r,e,true,true,false,PhysicalHit);
                EXPECT(nearValue(total,r.hp+r.shield+r.dashCD+r.skill.cooldown+r.power.cooldown));
            }
            r.shield=initial[0];r.hp=initial[1];r.dashCD=initial[2];r.skill.cooldown=initial[3];r.power.cooldown=initial[4];
            ++checked;
        }
    }
    for(test=0;test<10;++test){
        reset(8);auto& e=target();e.burn=2;
        for(int slot:{0,4,5}){
            r.gear.pieces[slot]=makePiece(1,14);
            r.imprint.slots[slot].lines[test<5?0:3]=uint16_t(((test+1)<<8)|32);
        }
        EXPECT(r.imprint.sound(r.gear));
        const float initial[]={r.shield,r.hp,r.dashCD,r.skill.cooldown,r.power.cooldown};
        const auto mul=runeHit(r,e,test!=1&&test!=3&&test!=4,test==2,test==4,test==3?MinionHit:PhysicalHit);
        EXPECT(nearValue(mul,test<5?1.65f:1.f));
        const float actual[]={r.shield-initial[0],r.hp-initial[1],initial[2]-r.dashCD,
                              initial[3]-r.skill.cooldown,initial[4]-r.power.cooldown};
        for(int i=0;i<5;++i)EXPECT(nearValue(actual[i],test==i+5?cap[i]:0.f));
    }
    std::printf("PASS %d trigger, tier, range and channel cases, shared Cooldown, 10 combined caps\n",checked);
}
static int servants(){
    int n=0;for(const auto& s:r.skill.minions)n+=s.life>0;return n;
}
static void intrinsic(int hero,int id,int rollValue){
    reset(hero);test=id;stage=hero*100+rollValue;
    const bool leg=rollValue>=19;
    const int slot=gearSlotOf(id),house=gearHouseOf(id);
    const auto gear=makePiece(house,rollValue);
    r.gear.pieces[slot]=gear;
    EXPECT(gearIndex(slot,house)==id&&legendary(r.gear,slot)==leg);
    constexpr int first[]={2,2,1,1,3,2,4,2,4,3,3,3,6,5,1,9,8,2};
    constexpr int last[]={4,4,2,2,6,4,7,4,7,6,6,6,12,8,2,15,16,4};
    const int v=id<18?(leg?last[id]:first[id]):0;
    EXPECT(equippedEffect(r,slot)==v);
    auto& e=target(id==5?8.f:1.f);
    auto& other=target(2.f);
    const float old=r.hp;
    auto proc=[&](bool crit=true){float hitValue=10;relicHit(r,e,hitValue,crit,true);};
    if(slot==0){
        const int hits=id==2?7:4;
        for(int i=1;i<hits;++i)proc(false);
        EXPECT(!e.burn&&!e.chill&&!e.mark&&!r.shield&&!r.healing&&!servants());
        if(id==19)e.chill=1;
        if(id==24)e.mark=1;
        if(id==30)e.burn=1;
        proc(false);
        if(id==0)EXPECT(other.burn==3);
        if(id==1)EXPECT(other.chill==2);
        if(id==2){
            if(hero==8)EXPECT(servants()==v&&r.hp==old&&other.hp==1000);
            else EXPECT(!servants()&&r.hp==old+3*v&&nearValue(1000-other.hp,32*v*(1+.01f*rollValue)));
            EXPECT(r.resonance.weapon==2);
            for(int i=0;i<7;++i)proc(false);
            EXPECT(!r.resonance.strikes);
            if(hero==7){
                r.artRank(4)=1;addWounds(r,e.uid,3);addWounds(r,other.uid,3);
                r.tick=30;signatureStep(r);EXPECT(nearValue(r.hp-old,4.f*v));
            }
        }
        if(id==19)EXPECT(e.mark==3&&other.mark==3&&r.shield==5);
        if(id==24)EXPECT(e.burn==3&&nearValue(r.skill.cooldown,2.2f));
        if(id==30)EXPECT(e.chill==2&&r.dashCD==2);
        return;
    }
    if(slot==1){
        if(id==5){
            e.p=r.p+V{7,0};proc(false);EXPECT(!e.mark);
            e.p.x+=.01f;proc(false);EXPECT(e.mark==v);
            return;
        }
        if(id==3)target(3);
        if(id==20)e.mark=1;
        if(id==25)r.shield=2;
        if(id==31)e.burn=1;
        proc(false);EXPECT(!r.resonance.helm);
        proc();EXPECT(r.resonance.helm==(id==3?1.5f:2.f));
        if(id==3)EXPECT(nearValue(r.dealt,23.f*v)&&e.hp==1000);
        if(id==4)EXPECT(r.shield==v);
        if(id==20)EXPECT(r.power.cooldown==2);
        if(id==25)EXPECT(other.burn==3);
        if(id==31)EXPECT(r.shield==4&&other.chill==2);
        return;
    }
    if(slot==2){
        if(id==7){
            for(int j=0;j<3;++j)relicKill(r,e);
            EXPECT(!r.shield);relicKill(r,e);EXPECT(r.shield==v);
        }else{
            relicHurt(r,id==26?0.f:1.f);
            if(id==6)EXPECT(e.burn==4);
            if(id==8)EXPECT(e.mark==3);
            if(id==21)EXPECT(nearValue(r.dashCD,2.35f));
            if(id==26)EXPECT(r.frenzy==.8f);
            if(id==32)EXPECT(e.chill==2);
        }
        return;
    }
    if(slot==3){
        relicDash(r);
        if(id==9)EXPECT(e.burn==3);
        if(id==10)EXPECT(e.chill==2);
        if(id==11)EXPECT(e.mark==2&&e.vel.x<0);
        if(id==22)EXPECT(r.shield==5);
        if(id==27){
            EXPECT(r.shield==4&&!e.burn);
            relicDash(r);EXPECT(e.burn==3&&r.shield==4);
        }
        if(id==33)EXPECT(nearValue(r.skill.cooldown,1.8f));
        return;
    }
    if(slot==4){
        if(id==12){
            relicShift(r);EXPECT(r.nShots==v);
            for(int i=0;i<r.nShots;++i)EXPECT(!weaponShot(r.shots[i])&&(r.shots[i].style&ShotForm)==Seeking);
        }else if(id==14){
            relicKill(r,e);EXPECT(r.frenzy==v&&r.resonance.ring==4);
        }else{
            if(id==34)r.shield=2;
            relicCast(r);
            if(id==13)EXPECT(e.chill==2&&e.hp==971);
            if(id==23)EXPECT(e.mark==3&&e.vel.x<0);
            if(id==28){
                EXPECT(r.hp==old+10&&!e.burn);
                r.hp=r.maxHp;relicCast(r);EXPECT(e.burn==4);
            }
            if(id==34)EXPECT(e.chill==2&&r.skill.cooldown==1);
        }
        return;
    }
    if(id==15){
        e.burn=1;relicCast(r);
        if(other.mark)std::fprintf(stderr,"Sun Brand, burning target first: Mark %.1f on burning foe, %.1f on neighbour with %.1fs of new Burn.\n",e.mark,other.mark,other.burn);
        const float nextMark=other.mark;
        reset(hero);r.gear.pieces[slot]=gear;
        auto& bystander=target(2);auto& burning=target();burning.burn=1;
        relicCast(r);
        if(nextMark!=bystander.mark)std::fprintf(stderr,"Sun Brand, burning target last: %.1f versus %.1f on neighbour.\n",nextMark,bystander.mark);
        EXPECT(nearValue(burning.mark,4)&&!nextMark&&!bystander.mark&&bystander.burn==3);
    }else if(id==18){
        EXPECT(r.hollow()==(hero==8));
        if(hero==8){
            r.artRank(0)=r.artRank(1)=1;
            traceAt(r,r.p,8);advanceArts(r);
            EXPECT(1000-e.hp==(leg?24:16));
            r.shield=0;
            for(int i=0;i<4;++i)traceAt(r,r.p,8);
            shiftArts(r,{});EXPECT(r.shield==(leg?6:3));
        }
    }else{
        if(id==29)r.frenzy=1;
        relicShift(r);
        if(id==16)EXPECT(r.shield==v);
        if(id==17)EXPECT(nearValue(r.dealt,52));
        if(id==29)EXPECT(e.burn==3&&r.power.cooldown==1);
        if(id==35){
            EXPECT(r.shield==7&&!e.mark);
            relicShift(r);EXPECT(e.mark==3&&r.shield==7);
        }
    }
}
static void stars(){
    for(int hero=0;hero<9;++hero)for(test=0;test<36;++test){
        reset(hero);stage=hero;
        const int type=gearSlotOf(test),familyId=type*3+(gearHouseOf(test)-1)%3;
        r.gear.pieces[type]=makePiece(gearHouseOf(test),19);
        const float old=r.hp;
        if(familyId==5||familyId==7)r.shield=5;
        if(hero==8)raiseEchoes(r,r.p,1);
        auto& e=target();
        starfall(r,(type+1)%3,r.p);
        EXPECT(e.hp==1000&&!e.burn&&!e.chill&&!e.mark&&r.hp==old&&r.skill.cooldown==3);
        starfall(r,type%3,r.p);
        switch(familyId){
        case 0:case 16:EXPECT(e.burn==3);break;
        case 1:EXPECT(e.mark==2);break;
        case 2:EXPECT(e.hp<1000&&e.chill==2);break;
        case 3:EXPECT(e.mark==3);break;
        case 4:case 15:EXPECT(e.chill==2);break;
        case 5:EXPECT(e.hp<1000&&!r.shield);break;
        case 6:EXPECT(r.shield==6);break;
        case 7:EXPECT(r.shield==1&&r.hp==old+3);break;
        case 8:EXPECT(r.shield==2);break;
        case 9:EXPECT(e.mark==1.5f&&e.vel.x<0);break;
        case 10:EXPECT(e.hp<1000&&e.vel.x>0);break;
        case 11:EXPECT(r.hp==old+5);break;
        case 12:EXPECT(e.burn==2);break;
        case 13:EXPECT(r.shield==9);break;
        case 14:EXPECT(e.hp<1000);break;
        case 17:EXPECT(nearValue(r.skill.cooldown,2.3f));break;
        }
    }
    int pilots[]={1,1,8,7};
    party.begin(79,pilots);party.enterAct();party.count=4;party.connected=15;
    group=&party;auto& w=party.world;
    w.gear.pieces[2]=makePiece(3,19);w.imprint.schema=1;w.shield=0;
    for(int i=1;i<4;++i){
        party.heroes[i].shield=0;
        party.heroes[i].p=w.p+V{float(3*i),0};
    }
    party.heroes[2].dead=true;
    starfall(w,2,w.p);
    EXPECT(!w.shield&&party.heroes[1].shield==3&&!party.heroes[2].shield&&!party.heroes[3].shield);
    group=nullptr;
}
// Pick up a real Bone. Compare a conventional kill to the amulet's
// detonation, including a personal sixth kill that's not the team's sixth.
static void earnedEcho(){
    int failures=0,cases=0;
    for(int seat:{-1,0,1})for(int prior:{4,5,6})for(bool rites:{false,true})for(bool echo:{false,true}){
        reset(8);
        if(seat>=0){
            int ids[]={8,8,0,0};party.begin(788,ids);party.enterAct();
            party.count=2;party.connected=3;group=&party;party.select(seat);
            party.scores[seat].kills=prior;party.scores[1-seat].kills=2;
        }
        auto& w=group?party.world:r;
        w.kills=prior+(group?2:0);
        w.p=land(w.act).sites[3].p;
        w.artRank(0)=1;w.shield=0;w.power.cooldown=3;
        w.gear.pieces[5]=makePiece(4,11); // Hollow Reliquary
        w.gear.pieces[2]=makePiece(2,11);
        w.resonance.rampart=3;
        if(rites){w.resonance.passives[0]=LastRites;w.resonance.fallen=uint8_t(prior%6);}
        w.talents=schoolBits(0,2)|1;
        EXPECT(lesson(8,1,0)==4&&w.hollow());
        const int credit=w.kills+1;
        EXPECT(enlist(w,0,0,w.p+V{echo?1.f:4.f,0}));
        auto& e=w.enemies[0];e.breed=0;e.hp=e.maxHp=5;
        traceAt(w,w.p,8);advanceArts(w);
        EXPECT(w.shield==4&&bool(e.secondary)==echo&&((e.hp<=0)==echo));
        if(!echo)hit(w,e,12);
        EXPECT(e.hp<=0);
        defeat(w);
        if(group)party.select(seat);
        int bones=0,allies=0;
        for(auto& node:w.line.nodes)bones+=node.life>0;
        for(auto& pet:w.skill.minions)allies+=pet.life>0;
        EXPECT(w.kills==credit&&w.nEnemies==0);
        if(group){
            EXPECT(party.scores[seat].kills==prior+1&&party.scores[1-seat].kills==2);
            EXPECT(party.scores[seat].damage==5&&!party.scores[1-seat].damage);
            for(auto& node:party.heroes[1-seat].line.nodes)EXPECT(!node.life);
        }
        const bool summon=rites&&prior==5;
        if(!nearValue(w.power.cooldown,prior==5?2.5f:3.f)||allies!=int(summon)||
           bones!=int(!echo)+int(summon)||w.resonance.rampart||
           w.resonance.fallen!=(rites?(prior+1)%6:0)){
            std::printf("Credit mismatch seat=%d prior=%d rites=%d echo=%d cooldown=%.2f summons=%d bones=%d rampart=%d fallen=%d\n",
                seat,prior,int(rites),int(echo),w.power.cooldown,allies,bones,int(w.resonance.rampart),int(w.resonance.fallen));
            ++failures;
        }
        const float shield=w.shield;
        defeat(w);
        EXPECT(w.kills==credit&&w.shield==shield);
        group=nullptr;++cases;
    }
    std::printf("Hollow Reliquary %d cases, %d credit mismatches\n",cases,failures);
    EXPECT(cases==36&&!failures);
}

// Two sixth kills in one blast. Only new summons give new Bones. A full
// formation denies both raises, and another collection needs another step.
static void crowdEcho(){
    for(int value:{11,19})for(int paths=0;paths<4;++paths)for(bool full:{false,true}){
        reset(8);r.p=land(r.act).sites[3].p;
        r.artRank(0)=1;r.gear.pieces[5]=makePiece(4,value);
        if(paths&1)r.resonance.passives[0]=LastRites;
        if(paths&2)r.talents=schoolBits(0,2)|1|(1<<12)|(1<<18);
        EXPECT(legalTree(r.talents)&&traitSpent(r.talents)<=MaxTraining&&lesson(8,1,6)==15);
        int occupied=0;
        if(full)for(auto& pet:r.skill.minions){
            pet={r.p,{1,0},4,1};++occupied;
        }
        traceAt(r,r.p,8);
        for(int i=0;i<12;++i){auto& e=target(.35f);e.hp=e.maxHp=5;}
        auto& far=target(5);
        advanceArts(r);
        EXPECT(far.hp==1000&&r.shield==4);
        for(auto& node:r.line.nodes)EXPECT(!node.life);
        defeat(r);
        EXPECT(r.nEnemies==1&&r.kills==12&&r.enemies[0].hp==1000);
        auto remains=[](){int n=0;for(auto& node:r.line.nodes)n+=node.life>0;return n;};
        const int created=full?0:2*((paths&1)+((paths>>1)&1));
        int countPets=0;
        for(auto& pet:r.skill.minions)countPets+=pet.life>0;
        EXPECT(remains()==created&&countPets==occupied+created);
        for(int step=0;step<60;++step){
            advanceArts(r);defeat(r);
            EXPECT(r.nEnemies==1&&r.kills==12&&!remains()&&r.enemies[0].hp==1000);
        }
        EXPECT(nearValue(r.shield,4.f*(1+created)));
    }
    std::puts("PASS 16 echo waves, 12 kills at once, Last Rites and Reveille, empty or full Legion, 60 steps without recursion");
}

int main(){
    traits();
    for(int h=0;h<9;++h)for(int id=0;id<36;++id)for(int points:{14,19})intrinsic(h,id,points);
    std::puts("PASS 36 models x 2 grades x 9 heroes, isolated intrinsic triggers");
    earnedEcho();
    crowdEcho();
    stars();
    std::puts("PASS 324 legendary gesture cases and ally distance and KO gates");
}
