// Keep the oracle independent from the coefficients in the simulation.
// Acquire the oath, then exercise its benefit and drawback with a plain kit.
static void oaths(){
    auto& r=run;
    auto eq=[](float a,float b){return std::abs(a-b)<.001f;};
    for(int hero=0;hero<NPilots;++hero){
        auto take=[&](int id){
            fresh(hero);
            r.fire=90;r.velocity={};
            if(id){
                r.reward=true;r.heat=1;r.gift=Normal;r.choice[0]=id-1;
                r.shield=12;
                choose(r,0);
                CHECK(r.pending==id&&!r.reward&&r.shield==(id==9?0:12));
            }
            r.invuln=r.shield=0;
        };
        auto walk=[&](){
            Input step{};step.move={1,0};
            pilot(r,step);
            return r.velocity.x;
        };
        auto dodge=[&](){
            Input step{};step.dash=true;step.move={1,0};
            pilot(r,step);
            return r.dashCD;
        };
        auto loss=[&](){
            const float life=r.hp;
            hurt(r,9,0);
            CHECK(r.hp<life);
            return life-r.hp;
        };
        auto loot=[&](){
            r.kills=12;r.act.live[0]=1;
            dummy(1).hp=0;
            defeat(r);
            CHECK(r.kills==13&&r.shards.size==1&&r.xp>0);
            return r.shards.piles[0].amount;
        };
        take(0);
        const float power=powerStats(r).damage,rate=attackRate(r);
        const float speed=walk(),delay=dodge();
        take(0);
        const float cost=loss();
        const int pile=loot();
        const float xp=r.xp;
        CHECK(speed>0&&delay>0&&pile>0);
        take(1);
        CHECK(eq(walk(),speed*1.32f)&&eq(dodge(),delay*1.2f));
        take(2);
        beginPower(r,{});
        CHECK(r.casts==1&&r.nShots==8);
        beginPower(r,{});
        CHECK(r.casts==1&&r.nShots==8);
        for(int j=0;j<8;++j){
            const auto& s=r.shots[j];
            CHECK(s.style==(Seeking|Secondary)&&s.dmg==72&&eq(s.life,.84f)&&!weaponShot(s));
            CHECK(eq(len2(s.vel),625));
        }
        shoot(r,r.p,{1,0},20,1);
        shoot(r,r.p,{1,0},20,1,1);
        CHECK(eq(r.shots[8].life,.7f)&&r.shots[9].life==1);
        take(3);
        shoot(r,r.p,{1,0},20,1);
        shoot(r,r.p,{1,0},20,1,-1,Secondary);
        shoot(r,r.p,{1,0},20,1,1);
        CHECK(eq(r.shots[0].dmg,r.shots[0].crit?31.5f:15.f));
        CHECK(r.shots[1].dmg==15&&r.shots[2].dmg==20&&eq(powerStats(r).damage,power*3));
        take(4);
        CHECK(eq(loss(),.6f*cost)&&eq(walk(),.8f*speed));
        take(5);
        CHECK(eq(loss(),1.3f*cost)&&loot()==2*pile&&eq(r.xp,2*xp));
        take(6);
        r.pulse=0;
        shoot(r,r.p+V{4,0},{-2,1},12,2,1);
        shoot(r,r.p+V{4.1f,0},{-2,1},12,2,1);
        shoot(r,r.p,{1,0},12,1,-1,Secondary);
        pilot(r,{});
        auto& reflected=r.shots[0];
        CHECK(!reflected.hostile&&reflected.dmg==36&&reflected.vel.x==4&&reflected.vel.y==-2);
        CHECK(reflected.style==(Seeking|Secondary)&&r.parries==1&&r.shots[1].hostile&&r.shots[2].dmg==12);
        r.shots[1].p=r.p;
        for(int t=0;t<59;++t)pilot(r,{});
        CHECK(r.shots[1].hostile&&r.parries==1);
        pilot(r,{});
        CHECK(!r.shots[1].hostile&&r.parries==2&&reflected.dmg==36);
        CHECK(eq(dodge(),delay*1.28f));
        take(7);
        CHECK(eq(powerStats(r).damage,.7f*power));
        const V origin=r.p;
        dodge();
        CHECK(r.nShots==4);
        for(int j=0;j<4;++j){
            const auto& mine=r.shots[j];
            CHECK((mine.style&ShotForm)==MineShot&&mine.life==4&&mine.dmg==46&&!mine.crit&&!weaponShot(mine));
            CHECK(!len2(mine.vel));
        }
        CHECK(!len2(r.shots[0].p-origin));
        auto& centre=dummy(0);centre.p=origin;
        auto& edge=dummy(0);edge.p=origin+V{0,2.9f};
        auto& outer=dummy(0);outer.p=origin+V{0,4};
        projectiles(r,Dt);
        CHECK(r.nShots==3&&centre.maxHp-centre.hp==101&&edge.maxHp-edge.hp==55&&outer.hp==outer.maxHp);
        take(8);
        CHECK(eq(attackRate(r),rate*.5f));
        dummy(6);CHECK(eq(attackRate(r),rate*.5f));
        auto& close=dummy(5.95f);CHECK(eq(attackRate(r),rate*2));
        close.hp=0;CHECK(eq(attackRate(r),rate*.5f));
        take(9);
        protect(r,50);CHECK(!r.shield);
        auto& lesser=dummy(8.9f);
        auto& boss=dummy(6);boss.type=15;
        auto& overlap=dummy(3); // Also in the Paladin’s 4 m aura.
        auto& distant=dummy(10);
        r.pulse=0;
        pilot(r,{});
        CHECK(lesser.maxHp-lesser.hp==72&&lesser.vel.x<0);
        CHECK(overlap.maxHp-overlap.hp==(hero==4?99:72));
        CHECK(boss.maxHp-boss.hp==72&&!len2(boss.vel)&&distant.hp==distant.maxHp&&!len2(distant.vel));
        for(int t=0;t<59;++t)pilot(r,{});
        CHECK(lesser.maxHp-lesser.hp==72);
        pilot(r,{});CHECK(lesser.maxHp-lesser.hp==144&&!r.shield);
        r.reward=true;r.heat=1;r.choice[0]=0;
        choose(r,0);protect(r,1);CHECK(r.shield==1&&r.pending==1);
    }
    std::puts("PASS 9 Oaths x 9 heroes, benefits and costs, two pulses and spatial controls");
    int mismatches=0;
    for(int hero=0;hero<NPilots;++hero){
        fresh(hero);
        r.pending=7;r.talents=1|8;r.fire=90;
        Input key{};key.dash=true;
        pilot(r,key);
        CHECK(r.nShots==4);
        for(int j=0;j<4;++j){
            if(r.shots[j].dmg!=46){
                if(!j)std::printf("H%d weapon talent also changed a mine to %.2f\n",hero,r.shots[j].dmg);
                ++mismatches;
            }
        }
        shoot(r,r.p,{1,0},40,1,-1,CoreShot);
        const auto& weapon=r.shots[4];
        CHECK(eq(weapon.dmg,(hero>=5?46.f:40.f)*(weapon.crit?2.1f:1.f)));
    }
    std::printf("Forge: %d/36 mines affected by a weapon talent\n",mismatches);
    CHECK(!mismatches);
    std::puts("PASS weapon talents do not affect Forge mines");
}
