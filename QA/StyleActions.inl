// Outcomes are measured on a hand actually drafted by the test. Keep all
// its effects except the anchor under test. No art is granted here.
static Run arena;
static int proven[54][2];
static float action(const Run& build,int index,bool boss,bool control){
    auto& r=arena;r=build;
    if(control)r.artRank(plans[index].core)=0;
    r.nEnemies=boss?1:4;r.nFx=r.nShots=0;r.dir=r.dashDir={1,0};
    r.hp=r.maxHp*.45f;r.shield=0;r.pulse=20;
    for(int j=0;j<r.nEnemies;++j){
        auto& target=r.enemies[j];target={};target.uid=++r.serial;
        target.p=r.p+V{1.f+.85f*j,0};target.r=.5f;target.type=boss?20:0;target.age=9;
        target.hp=target.maxHp=10000;
    }
    auto& e=r.enemies[0];
    auto swingOnce=[&]{swing(r,r.dir,attackProfile(r).arc,false);};
    auto release=[&]{r.fire=0;fire(r,{});for(int j=0;j<6;++j)projectiles(r,Dt);};
    auto delay=[&]{for(int i=0;i<65;++i)advanceArts(r);};
    auto shift=[&]{Input in{};in.skill=true;in.aim=r.dir;technique(r,in);};
    auto dash=[&]{dashDisciplines(r);dashArts(r);};
    auto cast=[&]{Input in{};in.hasTarget=true;in.target=e.p;beginPower(r,in);advancePower(r);};
    auto shots=[&](int flag){int n=0;for(int j=0;j<r.nShots;++j)n+=(r.shots[j].style&flag)!=0;return float(n);};
    auto pets=[&]{int n=0;for(const auto& pet:r.skill.minions)n+=pet.life>0;return float(n);};
    auto charge=[&]{r.shield=15;};
    switch(index){
    // Knight
    case 0:parryArts(r);return r.dealt;
    case 1:dash();delay();return r.dealt;
    case 2:cast();return r.shield;
    case 3:cast();r.p.x+=12;for(int j=0;j<30;++j)advancePower(r);return r.dealt;
    case 4:r.skill.cooldown=9;cast();return 9-r.skill.cooldown;
    case 5:swingOnce();swingOnce();swingOnce();return r.shield;
    // Ironbreaker
    case 6:swingOnce();return r.dealt;
    case 7:charge();cast();return 15-r.shield;
    case 8:dash();return -e.vel.x;
    case 9:shift();delay();return r.dealt;
    case 10:{
        auto& sideTarget=r.enemies[r.nEnemies-1];
        sideTarget.p=r.p+V{0,4.8f};
        cast();return -sideTarget.vel.y;
    }
    case 11:release();r.nShots=0;release();return shots(Secondary);
    // Ranger
    case 12:{e.p.x+=7;Shot arrow{};arrow.source=-1;arrow.dmg=40;impactShot(r,arrow,e);return r.dealt;}
    case 13:e.mark=3;dash();delay();return r.dealt;
    case 14:e.mark=2;e.hp=0;defeat(r);return float(r.nShots);
    case 15:e.p.x+=7;cast();e.p.x-=6;e.vel={};for(int f=0;f<25;++f)advancePower(r);return e.vel.x;
    case 16:r.dashCD=4;shiftArts(r,{});return 4-r.dashCD;
    case 17:release();return e.mark;
    // Arcanist
    case 18:cast();return r.dealt;
    case 19:cast();delay();return r.dealt;
    case 20:dash();return r.dealt;
    case 21:e.p.x+=5;cast();return r.enemies[r.nEnemies-1].vel.x;
    case 22:shift();delay();return r.dealt;
    case 23:release();return r.dealt;
    // Paladin
    case 24:r.hp=r.maxHp;heal(r,20);return r.shield;
    case 25:dash();delay();return r.dealt;
    case 26:r.velocity={2,0};cast();r.p.x+=10;e.p=r.p;for(int f=0;f<60;++f)advancePower(r);return r.dealt;
    case 27:cast();return -e.vel.x;
    case 28:shiftArts(r,{});return e.burn;
    case 29:e.burn=2;swingOnce();return r.dealt;
    // Blood Berserker
    case 30:swingOnce();return r.shield;
    case 31:swingOnce();swingOnce();swingOnce();r.dashDir={-1,0};dash();return r.dealt;
    case 32:shift();e.hp=0;defeat(r);return r.skill.active;
    case 33:cast();while(r.power.ticks)advancePower(r);return r.hp;
    case 34:dash();return e.vel.x;
    case 35:r.signature.strikes=1;e.p.x-=2;swingOnce();return r.dealt;
    // Frost Oracle
    case 36:cast();delay();return r.dealt;
    case 37:shiftArts(r,{});return r.dealt;
    case 38:{
        // Glacier Heart counts targets hit by Shatter after the priming
        // arts resolve. The preparation hook alone cannot grant Shield.
        const auto uses=r.skill.uses;
        e.chill=2;
        shift();
        assert(r.skill.uses==uses+1);
        return r.shield;
    }
    case 39:dash();delay();return r.dealt;
    case 40:cast();delay();return r.dealt;
    case 41:e.chill=1;release();return shots(ColdShot);
    // Void Reaper
    case 42:e.hp=0;defeat(r);return r.nEnemies?r.enemies[0].mark+r.enemies[1].mark+r.enemies[2].mark:0.f;
    case 43:e.mark=2;shiftArts(r,{});return r.hp;
    case 44:dash();delay();return r.dealt;
    case 45:e.mark=2;cast();return r.dealt;
    case 46:addWounds(r,e.uid,3);shiftArts(r,{});return float(3-woundCount(r,e.uid));
    case 47:release();return float(woundCount(r,e.uid));
    // Necromancer
    case 48:traceAt(r,r.p,8);advanceArts(r);return r.shield;
    case 49:traceAt(r,e.p,8);shiftArts(r,{});return r.dealt;
    case 50:raiseEchoes(r,r.p,1);r.shield=0;dash();return r.shield;
    case 51:raiseEchoes(r,r.p,2);r.power.cooldown=10;shift();delay();
            return legion(r).keep?10-r.power.cooldown:pets();
    case 52:r.dashCD=4;shiftArts(r,{});return float(r.nShots);
    case 53:release();release();release();return pets();
    default:assert(false);return 0;
    }
}
static void prove(const Run& r,int index){
    for(int boss:{0,1}){
        if(proven[index][boss])continue;
        const auto before=action(r,index,boss!=0,true);
        const auto after=action(r,index,boss!=0,false);
        if(index%6==5)assert(!arena.casts&&!arena.skill.uses&&!arena.dashTime);
        if(after>before+.001f)proven[index][boss]=int(r.seed);
    }
}
static bool verifyActions(){
    int failures=0;
    for(int style=0;style<54;++style){
        // A lone boss cannot be pulled, feed a second target or extend a
        // chain which explicitly excludes the first victim.
        const bool groupOnly=style==8||style==10||style==14||style==15||style==21||style==23||
                             style==27||style==34||style==42;
        bool works=proven[style][0]&&(groupOnly?!proven[style][1]:proven[style][1]!=0);
        if(!works)++failures;
        std::printf("%s ACTION %d %d hordeSeed=%d bossSeed=%d\n",works?"PASS":"FAIL",
            style/6,style%6,proven[style][0],proven[style][1]);
    }
    return !failures;
}
