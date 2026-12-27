// A06. Two seats cross the opposite banks of II.2, then meet at the third site.
// Wave bodies are cleared so the gate can be reached without a full fight.
// Movement, encounter start and secureMarch still advance at 60 Hz.
#include "Flight.cpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace flight;

static Team party;
static Run view;
static constexpr CampaignId stamp{6,2,2,31};

static int fail(const char* why,uint32_t seed){
    const auto& a=party.world.act;
    const auto& h0=party.heroes[0],&h1=party.heroes[1];
    std::printf("FAIL %s graine=%u chapitre=%d region=%d province=%d done=%d started=%d "
        "beat=%d/%d live=%d/%d p0=%.1f,%.1f p1=%.1f,%.1f\n",
        why,seed,int(party.world.campaign.chapter),int(party.world.campaign.region),province(a),
        a.done,a.started,a.beat[1],a.beat[2],a.live[1],a.live[2],h0.p.x,h0.p.y,h1.p.x,h1.p.y);
    std::fflush(stdout);
    return 1;
}
static void hold(int seat){
    auto& h=party.heroes[seat];
    h.invuln=30.f;h.hp=h.maxHp;h.dead=false;
}
static void freezeXp(){
    party.world.xp=0;party.world.need=1.e8f;
}
static bool confirmHands(){
    for(int n=0;n<6;++n){
        bool pending=false;
        for(int seat=0;seat<2;++seat)if(party.heroes[seat].reward){
            pending=true;
            if(!party.pick(seat,handToken(party.heroes[seat]),0,true))return false;
        }
        if(!pending)return !party.world.reward;
    }
    return false;
}
static void steer(int seat,int site){
    hold(seat);
    party.view(seat,view);
    const V goal=marchWaypoint(view.act,party.heroes[seat].p,site);
    const V delta=goal-party.heroes[seat].p;
    party.controls[seat]={};
    if(len2(delta)>.04f)party.controls[seat].move=normal(delta);
}
static int stepPair(int site0,int site1){
    steer(0,site0);steer(1,site1);freezeXp();
    for(int j=0;j<party.world.nEnemies;++j)party.world.enemies[j].hp=0;
    party.tick(3);freezeXp();
    if(party.heroes[0].reward||party.heroes[1].reward||party.world.reward){
        if(!confirmHands())return 2;
    }
    if(party.heroes[0].dead||party.heroes[1].dead)return 3;
    return party.world.act.started&8?4:0;
}
static bool enterCity(uint32_t seed){
    const int ids[]={0,5,1,2};
    Preparation plans[4]{};
    party.begin(seed,ids);
    party.enterCampaign(stamp,3,plans);
    for(int i=0;i<4;++i){
        party.heroes[i].campaign.cleared=1;
        party.heroes[i].campaign.chapter=2;
        party.heroes[i].campaign.region=2;
    }
    party.world.campaign=party.heroes[0].campaign;
    party.enterAct(2);
    freezeXp();
    party.tick(3);
    freezeXp();
    const auto& a=party.world.act;
    const auto& map=land(a);
    if(party.world.campaign.chapter!=2||province(a)!=4||crossing(a)!=2)return false;
    if(!windingFen(a)||!braidedFen(a)||!expedition(a))return false;
    if(!objectiveOpen(a,1)||!objectiveOpen(a,2)||objectiveOpen(a,3))return false;
    if(!(map.sites[1].p.y*map.sites[2].p.y<0.f))return false;
    if(len2(map.sites[1].p-map.sites[2].p)<sq(20.f))return false;
    Act probe=a;
    probe.done=2;if(objectiveOpen(probe,3))return false;
    probe.done=4;if(objectiveOpen(probe,3))return false;
    probe.done=6;if(!objectiveOpen(probe,3)||objectiveOpen(probe,4))return false;
    return !party.heroes[0].dead&&!party.heroes[1].dead;
}
static int reach(uint32_t seed,int site0,int site1,int budget){
    for(int n=0;n<budget;++n){
        const int bits=(site0>=0?1<<site0:0)|(site1>=0?1<<site1:0);
        if((party.world.act.started&bits)==bits)return 0;
        const int code=stepPair(site0<0?0:site0,site1<0?0:site1);
        if(code==4)return fail("herse ouverte pendant la separation",seed);
        if(code)return fail(code==2?"main refusee":"siege a terre",seed);
    }
    return fail("rive non atteinte",seed);
}
static int clearSite(uint32_t seed,int site,int other,int budget){
    const int flag=1<<site;
    for(int n=0;n<budget;++n){
        if(party.world.act.done&flag)return 0;
        if(party.world.act.started&8)return fail("herse ouverte avant les deux rives",seed);
        const int code=stepPair(site,other);
        if(code==4)return fail("herse ouverte avant les deux rives",seed);
        if(code)return fail(code==2?"main refusee":"siege a terre",seed);
    }
    return fail("rive non liberee",seed);
}
static int clearBoth(uint32_t seed,int budget){
    for(int n=0;n<budget;++n){
        if((party.world.act.done&6)==6)return 0;
        if(party.world.act.started&8)return fail("herse ouverte avant les deux rives",seed);
        const int code=stepPair(1,2);
        if(code==4)return fail("herse ouverte avant les deux rives",seed);
        if(code)return fail(code==2?"main refusee":"siege a terre",seed);
    }
    return fail("rives non liberees",seed);
}
static int meet(uint32_t seed,int budget){
    const auto& map=land(party.world.act);
    const V centre=map.sites[3].p;
    for(int n=0;n<budget;++n){
        const auto& h0=party.heroes[0],&h1=party.heroes[1];
        const bool here=len2(h0.p-centre)<sq(8.f)&&len2(h1.p-centre)<sq(8.f);
        const bool opened=(party.world.act.started&8)!=0&&(party.world.act.done&6)==6;
        if(here&&opened){
            party.view(0,view);
            const bool host=(view.act.started&8)!=0&&(view.act.done&6)==6&&len2(view.p-h0.p)<.01f;
            party.view(1,view);
            const bool guest=(view.act.started&8)!=0&&(view.act.done&6)==6&&len2(view.p-h1.p)<.01f;
            if(!host||!guest)return fail("vue de siege differente",seed);
            std::printf("PASS regroupement II.2 graine=%u rives=%.1f m ecart=%.1f m pas=%d\n",
                seed,std::sqrt(len2(map.sites[1].p-map.sites[2].p)),std::sqrt(len2(h0.p-h1.p)),n);
            std::fflush(stdout);
            return 0;
        }
        const int code=stepPair(3,3);
        if(code&&code!=4)return fail(code==2?"main refusee":"siege a terre",seed);
    }
    return fail("groupe non retrouve",seed);
}
static int split(uint32_t seed){
    if(!enterCity(seed))return fail("entree II.2",seed);
    if(reach(seed,1,2,8000))return 1;
    if((party.world.act.started&6)!=6||(party.world.act.started&8))
        return fail("separation incomplete",seed);
    if(clearBoth(seed,16000))return 1;
    if((party.world.act.done&6)!=6||(party.world.act.started&8))
        return fail("porte avant le regroupement",seed);
    return meet(seed,8000);
}
static int closedGate(uint32_t seed){
    if(!enterCity(seed))return fail("entree II.2",seed);
    if(reach(seed,1,-1,8000))return 1;
    if((party.world.act.started&2)==0||(party.world.act.started&4))
        return fail("une seule rive attendue",seed);
    if(clearSite(seed,1,0,16000))return 1;
    if((party.world.act.done&6)!=2)return fail("masque d'une rive",seed);
    int crossed=0;
    const V centre=land(party.world.act).sites[3].p;
    for(int n=0;n<4000;++n){
        if(len2(party.heroes[0].p-centre)<sq(fenRadius(party.world.act,3)))++crossed;
        if(party.world.act.started&8)return fail("herse ouverte avec une rive",seed);
        const int code=stepPair(3,0);
        if(code==4)return fail("herse ouverte avec une rive",seed);
        if(code)return fail(code==2?"main refusee":"siege a terre",seed);
    }
    party.heroes[0].p=centre;party.heroes[0].velocity={};
    for(int n=0;n<90;++n){
        if(party.world.act.started&8)return fail("presence insuffisante pour ouvrir",seed);
        const int code=stepPair(3,0);
        if(code==4)return fail("presence insuffisante pour ouvrir",seed);
        if(code)return fail(code==2?"main refusee":"siege a terre",seed);
    }
    std::printf("PASS herse fermee avec une rive graine=%u approche=%d\n",seed,crossed);
    std::fflush(stdout);
    return 0;
}
static void rules(){
    Act sequential{};sequential.active=true;sequential.terrain=0x6fea;sequential.plan=1;
    assert(!windingFen(sequential)&&!objectiveOpen(sequential,2));
    sequential.done=2;assert(objectiveOpen(sequential,2)&&!objectiveOpen(sequential,3));
    Act legacy{};legacy.active=true;legacy.terrain=0x6fec;legacy.plan=1;
    assert(windingFen(legacy)&&!braidedFen(legacy)&&objectiveOpen(legacy,2)&&!objectiveOpen(legacy,3));
    legacy.done=4;assert(!objectiveOpen(legacy,3));
    legacy.done=6;assert(objectiveOpen(legacy,3)&&!objectiveOpen(legacy,4));
    bool drawn=false;
    for(uint32_t seed=1;seed<=128&&!drawn;++seed)
        drawn=itinerary(seed,2,drawnVariants(2),drawnVariants(2)).region==2;
    assert(drawn&&drawnVariants(2)==2);
    std::puts("PASS regles: marais sequentiel, ancienne ville, tirage II.2");
}
int main(){
    rules();
    if(closedGate(917))return 1;
    if(split(917))return 1;
    if(split(91321))return 1;
    std::puts("PASS A06 regroupement apres deux traverses distinctes");
    return 0;
}
