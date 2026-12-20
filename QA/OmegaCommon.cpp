// The card pool is tested separately from the draft. Give each rank in
// isolation, perform its real gesture, inspect targets, timing and ownership.
// No links, localised descriptions or draft weights serve as the oracle.
#include "Flight.cpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace flight;

static Run r,copyRun;
static int current=-1,rankNow=0,failed=0,checks[NPerks][3]={};
static bool nearValue(float a,float b){return std::abs(a-b)<.002f;}
static void require(bool ok,int line,const char* expression){
    if(!ok){
        std::fprintf(stderr,"Card %d (%s) rank %d line %d: %s\n",current,
            current>=0?Perks[current].name:"timer",rankNow,line,expression);
        ++failed;
    }
}
#define TEST(x) require(bool(x),__LINE__,#x)
static int take(int id,int hero=2){
    group=nullptr;start(r,{},788,hero);beginAct(r);
    current=id;++checks[id][rankNow-1];
    r.perks[id]=uint8_t(rankNow);r.dir={1,0};r.fire=99;r.pulse=99;
    r.shield=0;r.invuln=0;r.dashCD=0;r.power.cooldown=0;
    return r.rankValue(id);
}
static Enemy& enemy(float x=1,float y=0){
    Enemy& e=r.enemies[r.nEnemies++];e={};e.uid=++r.serial;e.age=10;
    e.r=.35f;e.hp=e.maxHp=10000;e.p=r.p+V{x,y};return e;
}
static Shot shot(float damage=10){
    Shot s{};s.source=-1;s.vel={24,0};s.p=r.p;s.r=.2f;s.dmg=damage;s.life=1;
    return s;
}
static void release(){
    r.fire=0;Input input;input.aim={1,0};input.manual=true;fire(r,input);
}
static int chains(){
    int n=0;for(int i=0;i<r.nFx;++i)if(r.fx[i].kind==Chain)++n;return n;
}
static void many(int n){
    for(int i=0;i<n;++i)enemy(.6f+.4f*i,.1f*(i%2));
}
static float lost(){
    float damage=0;for(int i=0;i<r.nEnemies;++i)damage+=r.enemies[i].maxHp-r.enemies[i].hp;return damage;
}
static void attacks(){
    int n=take(0);release();TEST(r.nShots==n+1);
    for(int i=0;i<r.nShots;++i){
        const auto& s=r.shots[i];
        TEST(nearValue(s.dmg/(s.crit?2.1f:1.f),51.f*(i==n/2?1.23f*1.16f:.65f)));
    }
    n=take(1);release();TEST(r.nShots==n+1);
    for(int i=1;i<r.nShots;++i)TEST(r.shots[i].vel.x<0);
    n=take(2);release();TEST(r.shots[0].pierce==4+n);
    n=take(3);enemy(.6f);enemy(.6f,2);release();projectiles(r,Dt);
    TEST(r.nShots==1&&r.shots[0].pierce==3+n&&r.shots[0].vel.y>47);
    n=take(4);enemy(0,2);
    Shot ray=shot();guideShot(r,ray);
    TEST(nearValue(ray.vel.y/ray.vel.x,n/60.f));
    ray=shot();r.enemies[0].p=r.p+V{0,19};guideShot(r,ray);TEST(ray.vel.y==0);
    n=take(5);auto& kindle=enemy();ray=shot();impactShot(r,ray,kindle);
    TEST(kindle.burn==3&&nearValue(burnRate(r,false),10.5f*n/100));
    take(5,4);auto& doubling=enemy();weaponEffects(r,doubling,false,{1,0});TEST(doubling.burn==6);
    n=take(6);auto& frost=enemy();weaponEffects(r,frost,false,{1,0});TEST(nearValue(frost.chill,n*.1f));
    frost.chill=8;weaponEffects(r,frost,false,{1,0});TEST(frost.chill==8);
    n=take(7);many(n+1);auto& origin=r.enemies[0];
    weaponEffects(r,origin,false,{1,0});TEST(chains()==0);
    weaponEffects(r,origin,true,{1,0});TEST(chains()==n&&lost()==21*n&&r.criticals==0);
    n=take(8);TEST(nearValue(critChance(r,true),.45f)&&nearValue(critChance(r,false),.08f*n/100));
    n=take(9);auto& pushed=enemy();pushed.warn=pushed.rush=3;
    weaponEffects(r,pushed,true,{1,0});TEST(pushed.vel.x==n&&!pushed.warn&&!pushed.rush&&!pushed.mark);
    pushed.type=15;pushed.vel={};pushed.rush=2;
    weaponEffects(r,pushed,true,{1,0});TEST(!pushed.vel.x&&pushed.rush==2);
    n=take(10);release();TEST(nearValue(r.shots[0].life,1+.01f*n)&&nearValue(r.shots[0].vel.x,48*(1+.01f*n)));
    n=take(11);auto& first=enemy();ray=shot(100);Shot secondary=shot(100);secondary.style=Secondary;
    impactShot(r,secondary,first);TEST(!first.opened&&first.hp==9900);
    impactShot(r,ray,first);impactShot(r,ray,first);TEST(first.hp==9700-n&&first.opened==1);
    n=take(12);ray=shot(10);
    for(int kind=0;kind<4;++kind){
        auto& f=enemy();f.maxHp=100;f.hp=float(n+10)-(kind?1:0);
        if(kind==2)f.elite=1;
        if(kind==3)f.type=15;
        impactShot(r,ray,f);TEST((f.hp==0)==(kind==1));
    }
    n=take(13);shoot(r,r.p,{24,0},100,1);
    TEST(nearValue(r.shots[0].dmg,(100.f+n)*(r.shots[0].crit?2.1f:1.f))&&nearValue(r.shots[0].r,.38f));
    n=take(14);auto& cause=enemy();auto& witness=enemy(2);
    copyRun=r;
    int triggered=0;
    for(int i=0;i<240;++i){
        bool expected=toss(copyRun,100)<n;
        const float was=witness.hp;
        weaponEffects(r,cause,false,{1,0});
        TEST(witness.hp==was-(expected?13:0));triggered+=expected;
    }
    TEST(triggered>0&&triggered<240);
}
static void dodge(){
    Input in;in.dash=true;in.move={1,0};pilot(r,in);
}
static void mobility(){
    int n=take(15);dodge();TEST(r.nShots==n);
    for(int i=0;i<n;++i)TEST(r.shots[i].dmg==24&&!weaponShot(r.shots[i])&&!r.shots[i].crit);
    n=take(16);auto& through=enemy(2);through.r=1.5f;auto& missed=enemy(-2);
    dodge();for(int j=0;j<16;++j)pilot(r,{});
    TEST(through.hp==10000-n&&missed.hp==10000);
    n=take(17);auto& warm=enemy(n-.1f);auto& out=enemy(n+.1f);
    dodge();TEST(warm.burn==4&&!out.burn);
    n=take(18);const auto origin=r.p;dodge();
    auto& icy=enemy(5.6f);for(int i=0;i<12;++i)pilot(r,{});
    TEST(len2(r.p-origin)>9&&icy.chill==2&&icy.hp==9988&&n>=4);
    n=take(19);r.dashTime=.05f;shoot(r,r.p,{-10,0},10,1,2);projectiles(r,Dt);
    TEST(r.nShots==1&&!r.shots[0].hostile&&!weaponShot(r.shots[0])&&r.shots[0].vel.x==20&&r.shots[0].dmg==n*10);
    n=take(20);dodge();TEST(nearValue(r.dashCD,1.55f*(1-n*.01f)));
    n=take(21);dodge();TEST(nearValue(r.invuln,.01f*n)&&nearValue(r.dashTime,.2f-Dt));
    n=take(22);dodge();TEST(r.shield==n);dodge();TEST(r.shield==n);
    n=take(23);dodge();TEST(nearValue(r.frenzy,.1f*n));
    // Back in Stride must have a marginal effect on the Knight, on Momentum
    // and on a longer Haste already running. Never clip a stronger instance.
    for(int k=0;k<NPilots;++k){
        take(23,k);r.resonance.passives[0]=SecondWind;dodge();
        TEST(nearValue(r.frenzy,.1f*n+1));
        take(23,k);r.perks[23]=0;r.resonance.passives[0]=SecondWind;dodge();
        TEST(nearValue(r.frenzy,k==0?2.f:1.f));
        take(23,k);r.frenzy=4.6f;r.resonance.passives[0]=SecondWind;dodge();
        TEST(nearValue(r.frenzy,5.f));
        take(23,k);r.frenzy=7;r.resonance.passives[0]=SecondWind;dodge();
        TEST(nearValue(r.frenzy,7-Dt));
    }
    take(23,0);r.perks[23]=0;dodge();TEST(nearValue(r.frenzy,1)&&r.fire<=0);
    for(int j=0;j<12;++j)enemy(1,.03f*j);
    release();TEST(r.criticals==12&&r.nShots>0&&critChance(r,true)<1);
    n=take(24);r.power.cooldown=5;dodge();TEST(nearValue(r.power.cooldown,5-Dt-.1f*n));
}
static void ranks(){
    for(int i=0;i<NPerks;++i){
        take(i,0);
        const int expected=(i==56||(i>=25&&i<=34))?rankNow:0;
        TEST(focusRanks(r)==expected);
        TEST(nearValue(techniqueDelay(r),Skills[0].cooldown/(1+.055f*expected)));
        if(i!=27)TEST(nearValue(powerDelay(r),Powers[0].cooldown/(1+.075f*expected)));
        copyRun=r;copyRun.perks[i]=0;
        TEST(nearValue(powerStats(r).damage,powerStats(copyRun).damage*(1+.085f*expected)));
    }
}
static void powers(){
    int n=take(25,0);
    const float radius=Powers[0].radius*(1+n*.01f);
    TEST(nearValue(radius,powerRadius(r)));
    auto& within=enemy(radius+.32f);auto& beyond=enemy(radius+.38f);
    beginPower(r,{});advancePower(r);TEST(within.hp<10000&&beyond.hp==10000);
    n=take(26,0);r.hp=25;many(6);
    beginPower(r,{});while(r.power.ticks)advancePower(r);
    TEST(r.hp==25+5*n&&r.power.hits==6);
    n=take(27,0);beginPower(r,{});TEST(nearValue(r.power.cooldown,Powers[0].cooldown*(1-n*.01f)/(1+.075f*rankNow)));
    n=take(28,0);r.dashCD=3;many(n-1);beginPower(r,{});advancePower(r);TEST(r.dashCD==3);
    enemy();while(r.power.ticks)advancePower(r);
    TEST(!r.dashCD&&r.power.hits==n);
    n=take(29,0);enemy();shoot(r,r.p,{1,0},10,2,1);// Hold Power rank fixed. Otherwise its damage scaling enters the difference.
    copyRun=r;copyRun.perks[29]=0;copyRun.perks[32]=uint8_t(rankNow);
    beginPower(r,{});advancePower(r);beginPower(copyRun,{});advancePower(copyRun);
    TEST(copyRun.enemies[0].hp-r.enemies[0].hp==n);
    n=take(30,0);many(8);beginPower(r,{});TEST(chains()==n&&lost()==n*42);
    n=take(31,0);auto& foe=enemy();beginPower(r,{});advancePower(r);
    TEST(foe.chill==n&&foe.mark==0);
    n=take(32,0);beginPower(r,{});TEST(r.shield==n);beginPower(r,{});TEST(r.shield==n);
    n=take(33,0);auto& a=enemy();auto& b=enemy(2);a.hp=5000;b.hp=4999;
    beginPower(r,{});advancePower(r);
    TEST(nearValue(4999-b.hp,(5000-a.hp)*n)&&a.hp<5000);
    n=take(34,0);beginPower(r,{});TEST(nearValue(r.slow,.1f*n));
}
static void kill(int elite=-1){
    auto& f=enemy(1.5f);f.elite=elite;f.hp=0;defeat(r);
}
static void triggers(){
    int n=take(35);auto& bystander=enemy(2);enemy().burn=1;r.enemies[1].hp=0;
    defeat(r);TEST(bystander.hp==10000-n);kill();TEST(bystander.hp==10000-n);
    n=take(36);enemy().chill=1;r.enemies[0].hp=0;defeat(r);TEST(r.nShots==n);
    for(int i=0;i<r.nShots;++i)TEST(r.shots[i].dmg==12&&!weaponShot(r.shots[i]));
    n=take(37);auto& steam=enemy();steam.burn=1;Shot ray=shot(10);impactShot(r,ray,steam);
    TEST(steam.hp==9990);steam.chill=1;r.resonance.lock=96;impactShot(r,ray,steam);
    TEST(steam.hp==9990-n*10&&steam.burn&&steam.chill);
    n=take(38,3);many(4);lightning(r,r.p,3,12);int hot=0;
    for(int j=0;j<4;++j)hot+=r.enemies[j].burn==n;TEST(hot==3);
    n=take(39);TEST(nearValue(burnRate(r,false),10.5f)&&nearValue(burnRate(r,true),10.5f*n));
    n=take(40,7);r.kills=6;kill();TEST(r.nShots==0);kill();TEST(r.nShots==n);
    for(int j=0;j<r.nShots;++j)TEST(r.shots[j].dmg==26&&!weaponShot(r.shots[j])&&(r.shots[j].style&Seeking));
    n=take(41);r.streak=n-2;r.dashCD=1;kill();TEST(r.dashCD==1);kill();TEST(!r.dashCD);
    n=take(42);auto& f=enemy(2);hurt(r,2,1);TEST(f.hp==10000-n&&len2(f.vel)>0);
    n=take(43);hurt(r,2,1);TEST(r.frenzy==n);
    n=take(44);r.hp=20;kill();TEST(r.hp==20);kill(1);TEST(r.hp==20+n&&r.grace==4&&r.shield==3);
    kill(1);TEST(r.hp==20+n&&r.shield==3);
    for(int h:{2,4}){
        n=take(45,h);auto& close=enemy();auto& far=enemy(4.6f);r.pulse=0;pilot(r,{});
        TEST(nearValue(10000-close.hp,(h==4?55.f:27.f)*n*.01f)&&close.burn==3&&!far.burn);
    }
    n=take(46);r.pulse=0;r.hp=r.maxHp*.35f;const float edge=r.hp;pilot(r,{});TEST(r.hp==edge);
    r.pulse=0;r.hp-=1;pilot(r,{});TEST(nearValue(r.hp,edge-1+n));
}
static void chooseCard(int id){
    r.reward=true;r.gift=Normal;r.choice[0]=id;choose(r,0);TEST(!r.reward);
}
static void resources(){
    int n=take(47);r.perks[47]=0;const float cap=r.maxHp;
    for(int j=1;j<=rankNow;++j){r.hp=1;chooseCard(47);}
    TEST(r.hp==cap+n&&r.maxHp==r.hp);
    n=take(48);r.hp=10;zone(r,Shrine,r.p,1,5);auto& foe=enemy(7);
    areas(r,Dt);areas(r,Dt);TEST(r.shield==n&&r.hp==19&&foe.hp==9915&&r.shrines==1);
    n=take(49);r.hp=10;zone(r,Shrine,r.p+V{1.5f+n,0},1,5);areas(r,Dt);
    TEST(!r.shrines);r.zones[0].a.x-=.1f;areas(r,Dt);TEST(r.hp==25&&r.shrines==1);
    n=take(50);copyRun=r;copyRun.perks[50]=0;secureMarch(r,1,r.p);secureMarch(copyRun,1,copyRun.p);
    TEST(r.shield==lower(60.f,copyRun.shield+n));
    n=take(51);const V spawnAt=r.p;
    TEST(onTrail(r.act,spawnAt,3.5f));
    const float pace=stride(r),rate=attackRate(r);
    bool reached=false;
    for(int j=0;j<12&&!reached;++j){
        r.p=spawnAt;
        for(int i=0;i<80;++i){
            r.p=walkRoom(r,r.p,r.p+angle(Tau*j/12)*.2f,.4f);
            if(!onTrail(r.act,r.p,3.5f)&&onTrail(r.act,r.p)){
                reached=true;break;
            }
        }
    }
    std::printf("Forced March %d: %.1f m from spawn, %.3f to %.3f m/s, %.3f to %.3f releases/s\n",
        rankNow,std::sqrt(len2(r.p-spawnAt)),pace,stride(r),rate,attackRate(r));
    TEST(reached&&nearValue(stride(r),pace*1.22f)&&nearValue(attackRate(r),rate*(1+n*.01f)));
    n=take(52);r.velocity={1,0};float walking=attackRate(r);
    r.velocity.x=.99f;TEST(nearValue(attackRate(r),walking*(1+n*.01f)));
    n=take(53);
    for(int max:{84,90,94,98,100,106,115,130,153,220}){
        r.maxHp=float(max);r.hp=float(max*n/100.0);
        TEST(critChance(r,false)==1&&critChance(r,true)==1);
        r.hp+=.01f;TEST(critChance(r,false)<1&&critChance(r,true)<1);
        r.hp-=.02f;TEST(critChance(r,false)==1&&critChance(r,true)==1);
    }
    n=take(54);r.hp=10;--r.perks[54];chooseCard(54);TEST(r.hp==10+n);
    chooseCard(ArtEnd-1);TEST(r.hp==10+2*n);
    n=take(55);release();TEST(r.nShots==1+n);
    for(int i=1;i<r.nShots;++i)TEST(r.shots[i].dmg==9&&!weaponShot(r.shots[i])&&(r.shots[i].style&Seeking));
    n=take(56,0);
    for(int j=1;j<=n;++j){
        r.power.cooldown=0;beginPower(r,{});TEST((r.power.cooldown==0)==(j==n));
        beginPower(r,{});TEST(r.casts==j);
        while(r.power.ticks)advancePower(r);
    }
    n=take(57,3);many(8);dodge();TEST(chains()==n&&lost()==50*n);
    n=take(58);enemy();shoot(r,r.p,{1,0},1,1,1);shoot(r,r.p,{0,1},1,1);
    for(int j=1;j<=n;++j){
        r.invuln=0;hurt(r,10000,1);TEST(!r.dead&&r.invuln==3&&nearValue(r.hp,.8f*r.maxHp));
        TEST(r.nShots==1&&!r.shots[0].hostile&&r.rules.spent==j&&r.enemies[0].hp==10000-150*j);
    }
    r.invuln=0;hurt(r,10000,1);TEST(r.dead);
    n=take(59,3);auto& small=enemy(1);auto& big=enemy(8);big.hp=50;big.maxHp=20000;
    r.pulse=0;pilot(r,{});TEST(small.hp==10000&&big.hp==50-n);
}
int main(){
    for(rankNow=1;rankNow<=3;++rankNow){
        attacks();mobility();powers();triggers();resources();ranks();
        for(int i=0;i<NPerks;++i){current=i;TEST(checks[i][rankNow-1]>0);}
    }
    if(failed){std::fprintf(stderr,"%d checks failed\n",failed);return 1;}
    std::puts("PASS 60 shared cards at three ranks, trigger, bounds, legal movement, multiple targets and exclusions");
}
