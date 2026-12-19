// Mechanism probes. The test sets up a condition, never gives an art. Remove
// only the candidate in the control copy. Compare a concrete result, not
// damage dealt by the auto-attack in an unrelated part of the simulation.
static Run arena;
static int proven[45][2];
static float action(const Run& build,int index,bool boss,bool control){
    auto& r=arena;r=build;
    if(control)r.artRank(plans[index].core)=0;
    r.nEnemies=boss?1:4;r.nFx=r.nShots=0;r.dir=r.dashDir={1,0};
    r.hp=r.maxHp;r.shield=0;
    for(int j=0;j<r.nEnemies;++j){
        auto& target=r.enemies[j];target={};target.uid=++r.serial;
        target.p=r.p+V{1.f+.85f*j,0};target.r=.5f;target.type=boss?20:0;target.age=9;
        target.hp=target.maxHp=10000;
    }
    auto& e=r.enemies[0];
    float force=100;
    auto strike=[&]{signatureHit(r,e,force);};
    auto delay=[&]{for(int tick=0;tick<65;++tick){r.tick=tick%60;advanceArts(r);}};
    auto melee=[&]{swing(r,{1,0},{1,1},false);};
    auto cast=[&]{castArts(r,r.p,e.p);signatureCast(r,e.p);};
    switch(index){
    case 0:parryArts(r);return 10000-e.hp;
    case 1:dashArts(r);delay();return 10000-e.hp;
    case 2:r.shield=12;strike();return force;
    case 3:cast();return r.shield;
    case 4:signatureShift(r);strike();return e.chill;
    case 5:melee();return 10000-e.hp;
    case 6:r.shield=12;cast();return 12-r.shield;
    case 7:dashArts(r);return e.mark; // pull ignores bosses
    case 8:signatureDash(r);return e.chill;
    case 9:shiftArts(r,{});delay();return 10000-e.hp;
    case 10:
        e.p=r.p+V{8,0};shoot(r,e.p-V{.1f,0},{20,0},50,1);
        projectiles(r,Dt);return 10000-e.hp;
    case 11:e.mark=1;strike();return force;
    case 12:signatureCast(r,e.p);return 10000-e.hp;
    case 13:dashArts(r);delay();return 10000-e.hp;
    case 14:signatureDash(r);strike();return force;
    case 15:cast();return 10000-e.hp;
    case 16:cast();delay();return 10000-e.hp;
    case 17:signatureCast(r,e.p);return 10000-e.hp;
    case 18:strike();return e.burn;
    case 19:signatureShift(r);return r.shield;
    case 20:heal(r,12);return r.shield;
    case 21:
        r.velocity={4,0};r.power.focus=r.p+V{12,0};r.power.ticks=uint16_t(Powers[4].ticks);
        advancePower(r);return 10000-e.hp;
    case 22:shiftArts(r,{});return e.burn;
    case 23:e.burn=2;signatureShift(r);return 10000-e.hp;
    case 24:signatureCast(r,e.p);return e.chill;
    case 25:r.hp=r.maxHp*.4f;melee();return r.shield;
    case 26:melee();melee();return 10000-e.hp;
    case 27:r.hp=r.maxHp*.4f;shiftArts(r,{});return r.hp;
    case 28:signatureDash(r);return e.chill;
    case 29:signatureShift(r);strike();strike();return force;
    case 30:cast();delay();return 10000-e.hp;
    case 31:shiftArts(r,{});return 10000-e.hp;
    case 32:e.chill=2;shiftArts(r,{});return r.shield;
    case 33:e.chill=2;signatureDash(r);return e.burn;
    case 34:dashArts(r);delay();return 10000-e.hp;
    case 35:strike();strike();strike();return float(woundCount(r,e.uid));
    case 36:melee();return boss?0:10000-r.enemies[1].hp;
    case 37:e.mark=2;r.hp=r.maxHp*.4f;shiftArts(r,{});return r.hp;
    case 38:e.mark=2;signatureDash(r);return 10000-e.hp;
    case 39:{
        signatureCast(r,e.p);int count=0;
        for(const auto& minion:r.skill.minions)count+=minion.life>0;
        return float(count);
    }
    case 40:r.skill.minions[0].life=5;strike();return force;
    case 41:r.skill.minions[0].life=5;signatureShift(r);return r.shield;
    case 42:traceAt(r,r.p,8);advanceArts(r);return r.shield;
    case 43:traceAt(r,e.p,8);shiftArts(r,{});return 10000-e.hp;
    case 44:r.dashCD=3;shiftArts(r,{});return 3-r.dashCD;
    default:assert(false);return 0;
    }
}
static void prove(const Run& r,int index){
    for(int boss:{0,1}){
        if(proven[index][boss])continue;
        const auto before=action(r,index,boss!=0,true);
        const auto after=action(r,index,boss!=0,false);
        if(after>before+.001f)proven[index][boss]=int(r.seed);
    }
}
static bool verifyActions(){
    int failures=0;
    for(int style=0;style<45;++style){
        bool works=proven[style][0]&&((style==7||style==36)?!proven[style][1]:proven[style][1]!=0);
        if(!works)++failures;
        std::printf("%s ACTION %d %d hordeSeed=%d bossSeed=%d\n",works?"PASS":"FAIL",
            style/5,style%5,proven[style][0],proven[style][1]);
    }
    return !failures;
}
