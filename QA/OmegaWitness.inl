// Exact-input counterfactuals, in the simulator only. The reference run
// always keeps its hand. At each reveal, clone its post-pick state before
// the next input and subtract one acquired art from each experiment.
// Ignore the rank itself, offer weights, FX, stored targets and RNG.
// A favourable difference is NOT required. A movement change can hurt.
namespace Witness {
static bool enabled=false;
struct Trial {
    Run hero;
    int slot=0,observed=0;
    const char* channel=nullptr;
    bool tracking=false;
};
static Trial trial[4];
static int effects[54][3]{},paired[54][2]{},reached[54][2]{};
static bool differs(V a,V b){return a.x!=b.x||a.y!=b.y;}
static const char* difference(const Run& a,const Run& b){
    if(std::abs(a.dealt-b.dealt)>.01f||a.kills!=b.kills)return "damage";
    if(a.healing!=b.healing||a.hp!=b.hp)return "health";
    if(a.shield!=b.shield)return "guard";
    if(a.skill.cooldown!=b.skill.cooldown||a.power.cooldown!=b.power.cooldown||
       a.dashCD!=b.dashCD||a.skill.active!=b.skill.active||a.frenzy!=b.frenzy)return "clock";
    if(a.nShots!=b.nShots||a.parries!=b.parries)return "volley";
    if(a.nEnemies!=b.nEnemies)return "population";
    for(int i=0;i<a.nEnemies;++i){
        const auto& u=a.enemies[i];
        const auto& v=b.enemies[i];
        if(u.hp!=v.hp)return "injury";
        if(u.mark!=v.mark||u.burn!=v.burn||u.chill!=v.chill)return "state";
        if(differs(u.vel,v.vel)||differs(u.p,v.p))return "position";
    }
    for(int i=0;i<5;++i){
        const auto& u=a.skill.minions[i];
        const auto& v=b.skill.minions[i];
        if(u.life!=v.life||u.wait!=v.wait)return "skeleton";
    }
    for(int i=0;i<16;++i)if(a.signature.wounds[i].stacks!=b.signature.wounds[i].stacks)return "bleed";
    return nullptr;
}
static void clear(Plan p){
    const int slots[]={p.core,p.one,p.two,-1};
    for(int i=0;i<4;++i){
        auto& q=trial[i];q.tracking=false;q.slot=slots[i];q.observed=0;q.channel=nullptr;
    }
}
static void begin(const Run& real){
    for(auto& q:trial){
        q.tracking=!q.observed&&(q.slot<0||real.art(q.slot));
        if(q.tracking){
            q.hero=real;
            if(q.slot>=0)q.hero.artRank(q.slot)=0;
        }
    }
}
static void compare(const Run& real,Input in,int now){
    for(auto& q:trial){
        if(!q.tracking)continue;
        step(q.hero,in);
        q.channel=difference(real,q.hero);
        if(q.slot<0){
            assert(!q.channel&&real.rng==q.hero.rng&&real.reward==q.hero.reward);
        }else if(q.channel){
            q.tracking=false;q.observed=now+1;
        }else if(q.hero.dead||q.hero.reward!=real.reward||q.hero.route.ending)q.tracking=false;
    }
}
static void finish(int index,const Run& real,unsigned seed){
    std::printf("DELTA %d %d %u",index/6,index%6,seed);
    for(int i=0;i<3;++i){
        auto& q=trial[i];effects[index][i]+=q.observed>0;
        std::printf(" %d %s",q.observed,q.channel?q.channel:"none");
        if(i&&real.art(q.slot)){
            ++reached[index][i-1];
            paired[index][i-1]+=trial[0].observed&&q.observed;
        }
    }
    std::puts("");
}
static void totals(){
    for(int i=0;i<54;++i){
        std::printf("EFFECT %d %d %d %d %d %d/%d %d/%d\n",i/6,i%6,effects[i][0],
            effects[i][1],effects[i][2],paired[i][0],reached[i][0],paired[i][1],reached[i][1]);
    }
}
}
