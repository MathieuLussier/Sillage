// Fixed hero inputs on a fresh detour, the last optional encounter or the guardian.
// Rebuild with -Source <alpha.5.5> to compare the same inputs against the old fights.
#include "Flight.cpp"
#include <cassert>
#include <cstdio>
using namespace flight;
static Team party;
static Run view;
enum class Style { Orbit, Still, Alert };
// Observe the same local disc/capsule as the red overlay. Sample 10 times
// per second, ignore fresh cues for 300 ms. Never inspect the next action.
static bool alert(const Run& h){
    if(h.dashCD>0||h.invuln>0)return false;
    for(int j=0;j<h.nZones;++j){
        const auto& z=h.zones[j];
        if(!timedDamage(z)&&z.kind!=Drain)continue;
        const float time=z.kind==Drain?drainDelay(z):z.time;
        if(z.total-z.time<.3f||time>.22f)continue;
        const float d2=z.kind==Beam?segment(h.p,z.a,z.b):len2(h.p-z.a);
        if(d2<=sq(dangerRadius(z)))return true;
    }
    return false;
}
struct Sample {
    float seconds=0;
    int casts=0,contacts=0;
    bool won=false;
};
static Sample fight(int players,int pilot,int site,int trial,Style style){
    int ids[]={pilot,6,0,3};
    const int mask=(1<<players)-1;
    party.begin(45179+749*trial,ids);
    party.enterAct();
    party.connected=mask;party.count=players;
    auto& w=party.world;
    auto& act=w.act;
    act.done=act.started=act.taken=site==5?0:14;
    act.patrol=120;
    w.wave=site==5?1:4;
    w.level=site==5?1:9;
    if(w.level>1)w.need=60;
    const V centre=land(act).sites[site].p;
    for(int seat=0;seat<players;++seat){
        auto& h=party.heroes[seat];
        h.p=centre+angle(2.4f+seat*.42f)*4.5f;
        if(!seat)personal(w,h);
        party.dealPersonal(seat);
        while(h.reward)assert(party.pick(seat,handNumber(h.act),0,true));
    }
    Sample out;
    int action=0;
    for(int frame=0;frame<60*120;++frame){
        bool alive=false;
        for(int i=0;i<players;++i){
            party.view(i,view);
            if(!(frame%120))assert(valid(view));
            auto& in=party.controls[i];
            in={};
            if(view.dead)continue;
            alive=true;
            if(view.reward)assert(party.pick(i,handNumber(view.act),0,true));
            if(guardianShot(view)>=0)continue;
            const auto* foe=nearest(view,view.p,-1,20.f);
            if(!foe)continue;
            in.target=foe->p;in.hasTarget=true;
            const float distance=len2(view.p-foe->p);
            in.cast=distance<100;in.skill=distance<64;
            if(style!=Style::Still){
                in.move=normal(centre+angle(2.4f+i*.88f+frame*Dt*1.52f)*4.35f-view.p);
                in.dash=distance<2.4f||(style==Style::Alert&&frame%6==0&&alert(view));
            }
        }
        if(!alive)break;
        bool aliveBefore[4]{};
        for(int i=0;i<players;++i)aliveBefore[i]=!party.heroes[i].dead;
        party.tick(mask);
        for(int i=0;i<players;++i)out.contacts+=aliveBefore[i]&&party.heroes[i].flash>.199f;
        out.seconds=Dt*(frame+1);
        if(w.act.done&(1<<site)){out.won=true;break;}
        for(int j=0;j<w.nEnemies;++j)if(w.act.origins[j]==site&&w.enemies[j].type>=15){
            const int now=w.enemies[j].action;
            out.casts+=now>action;action=now;
        }
    }
    return out;
}
static void report(int players,int pilot,int site,Style style=Style::Orbit){
    int wins=0,actions=0;
    constexpr int tests=6;
    float pressure=0,seconds=0;
    for(int i=0;i<tests;++i){
        auto result=fight(players,pilot,site,i,style);
        actions+=result.casts;
        pressure+=float(result.contacts)/players;
        if(result.won){++wins;seconds+=result.seconds;}
    }
    printf("hero %d party %d site %d style %s wins %d/%d seconds-on-win %.1f casts %.1f hits-per-seat %.1f\n",
        pilot,players,site,style==Style::Still?"still":style==Style::Alert?"alert":"orbit",
        wins,tests,wins?seconds/wins:0,1.*actions/tests,pressure/tests);
}
int main(){
    for(int i=0;i<NPilots;++i)for(int site:{5,8,4})report(1,i,site);
    for(int players:{2,3,4})for(int site:{5,8,4})report(players,8,site);
    for(int site:{5,8,4})report(2,8,site,Style::Still);
    for(int i=0;i<NPilots;++i)report(1,i,4,Style::Alert);
    for(int players:{2,3,4})report(players,8,4,Style::Alert);
}
