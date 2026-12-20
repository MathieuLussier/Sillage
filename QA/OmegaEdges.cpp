// Controlled interactions in the actual combat handlers. The draft and the
// vocabulary tables do not decide what should happen in any of these cases.
// For every rank pair compare the same setup with no art, A, B, then both.
#include "Flight.cpp"
#include <cstdio>
#include <cstdlib>
using namespace flight;

static Run r;
static int hero,first,second,leftRank,rightRank,mask;
static int tests,profiles;
static bool checked[NPilots][ClassCards][ClassCards];
static void failure(int line,const char* message){
    std::fprintf(stderr,"Edge H%d %d/%d rank %d/%d mask %d line %d: %s\n",
                 hero,first,second,leftRank,rightRank,mask,line,message);
    std::exit(1);
}
#define EXPECT(x) do { if(!(x))failure(__LINE__,#x); } while(false)
static bool left(){return (mask&1)!=0;}
static bool right(){return (mask&2)!=0;}
static bool both(){return mask==3;}
static bool closeEnough(float x,float y){return std::abs(x-y)<.012f;}
static Enemy& targetAt(float x,float y=0,float hp=10000){
    auto& e=r.enemies[r.nEnemies++];e={};
    e.p=r.p+V{x,y};e.r=.38f;e.hp=e.maxHp=hp;e.uid=++r.serial;e.age=10;
    return e;
}
static int nodes(){
    int n=0;
    for(const auto& mark:r.line.nodes)if(mark.life>0)++n;
    return n;
}
static void waitArts(int countSteps){
    for(int i=0;i<countSteps;++i)advanceArts(r);
}
static void cut(){
    swing(r,r.dir,attackProfile(r).arc,false);
}
static void shift(){
    Input command{};
    command.skill=true;command.aim=r.dir;
    technique(r,command);
}
static void bolt(Enemy& e,int flags=CoreShot,float amount=20){
    // Feed a known centre contact irrespective of travel and critical RNG.
    Shot s{};
    s.source=-1;s.p=e.p;s.vel=r.dir*32;s.style=flags;s.dmg=amount;s.life=1;
    impactShot(r,s,e);
}
static float injury(const Enemy& e){return e.maxHp-e.hp;}

static void prepare(int slot){
    mask=slot;
    group=nullptr;
    start(r,{},47,hero);beginAct(r);
    r.dir=r.dashDir={1,0};r.pulse=100;r.shield=0;r.hp=.4f*r.maxHp;
    if(left())r.artRank(first)=uint8_t(leftRank);
    if(right())r.artRank(second)=uint8_t(rightRank);
    EXPECT(wideFen(r.act)&&r.nEnemies==0&&r.nShots==0);
}

// Return one value whose dependence on both cards is part of the claim.
// A simple overlap or an explicit trade can also be checked without
// requiring any non-additive term.
template<class Trial>
static void compare(int pilot,int a,int b,const char* metric,Trial trial,bool coupled=true){
    hero=pilot;first=a;second=b;
    EXPECT(a<b&&linkedArts(hero,a,b)&&!checked[hero][a][b]);
    checked[hero][a][b]=true;
    ++tests;
    int observed=0;
    for(leftRank=1;leftRank<=3;++leftRank)for(rightRank=1;rightRank<=3;++rightRank){
        float values[4]{};
        for(int slot=0;slot<4;++slot){
            prepare(slot);
            values[mask]=float(trial());
            EXPECT(std::isfinite(values[mask])&&r.hp<=r.maxHp&&r.shield<=r.shieldCap());
            ++profiles;
        }
        const float delta=(values[3]-values[2])-(values[1]-values[0]);
        const bool changes=!closeEnough(delta,0);
        std::printf("EDGE %d %d %d %d %d %s %.4f %.4f %.4f %.4f %.4f %d\n",
            hero,a,b,leftRank,rightRank,metric,values[0],values[1],values[2],values[3],delta,int(coupled));
        if(changes)++observed;
        if(coupled&&!changes)failure(__LINE__,metric);
        if(!coupled)EXPECT(hero==7&&a==2&&b==11&&changes==(rightRank==3));
    }
    EXPECT(observed==(coupled?9:3));
    std::printf("CHECKED %d %d %d %d %s\n",hero,a,b,observed,metric);
}
#include "OmegaSteel.inl"
#include "OmegaFires.inl"
#include "OmegaIce.inl"
#include "OmegaVeil.inl"
#include "OmegaBones.inl"
#include "OmegaTactics.inl"
#include "OmegaField.inl"

int main(){
    EXPECT(partnerArt(7,11)==9&&partnerArt(7,2)==6&&linkedArts(7,11,2));
    steel();arcanist();paladin();berserker();oracle();reap();necromancer();
    EXPECT(tests==75&&profiles==2700);
    timing();
    EXPECT(tests==96&&profiles==3456);
    tradeOffs();
    EXPECT(tests==105&&profiles==3780);
    knightField();dwarfField();rangerField();
    EXPECT(tests==125&&profiles==4500);
    mageField();paladinField();ravagerField();
    EXPECT(tests==144&&profiles==5184);
    oracleField();veilField();boneField();
    EXPECT(tests==154&&profiles==5544);
    for(int h=0;h<NPilots;++h)for(int a=0;a<ClassCards;++a)for(int b=a+1;b<ClassCards;++b)
        EXPECT(checked[h][a][b]==linkedArts(h,a,b));
    judgmentWindow();
    std::printf("PASS %d edges x nine rank pairs x four setups = %d checks\n",tests,profiles);
}
