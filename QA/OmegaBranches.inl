// Orthogonal to the natural draft tests. Isolate both halves of a
// branch and the two single-card controls at each rank.
static void swordCycle(){
    for(int rank=0;rank<=3;++rank)for(bool manual:{false,true})for(bool echo:{false,true}){
        auto& r=fresh(0);
        auto& close=dummy(4.02f);
        auto& far=dummy(4.04f);
        r.perks[0]=r.perks[1]=rank;
        r.spec=2;
        if(echo){r.artRank(11)=1;r.signature.surge=1;}
        Input press{};press.manual=manual;press.aim={1.f,0.f};
        for(int i=0;i<4;++i){
            const bool finish=i==2;
            const auto w=attackProfile(r);
            const int front=1+r.rankValue(0),back=r.rankValue(1);
            CHECK(std::fabs(w.arc.x-(finish?3.65f:2.45f))<1.e-5f);
            CHECK(w.damage==(finish?45.f:31.f));
            CHECK(w.frontShot(front/2,front)==(finish?37.f:23.f));
            CHECK(weaponBeat(r)==(finish?SwordFinish:PlainBeat));
            const float life=close.hp;
            r.nShots=0;r.fire=0;
            fire(r,press);
            CHECK(r.signature.strikes==(i+1)%3);
            CHECK(far.hp==far.maxHp);
            CHECK(finish?(life-close.hp==45||life-close.hp==90):close.hp==life);
            CHECK(r.nShots==front+back+int(finish)+int(echo));
            int centers=0,sideShots=0,rear=0,extra=0,storm=0;
            for(int j=0;j<r.nShots;++j){
                const auto& s=r.shots[j];
                if(s.style&CoreShot){
                    ++centers;
                    CHECK(s.dmg==shotDamage(r,finish?37.f:23.f,true,s.crit));
                }else if(s.style&Secondary){
                    // Stormblade and Lion Guard do not inherit the centre bonus.
                    if(s.dmg==42)++storm;else if(s.dmg==23)++extra;
                    else CHECK(false);
                }else if(s.vel.x<0){
                    ++rear;
                    CHECK(s.dmg==shotDamage(r,23,true,s.crit));
                }else{
                    ++sideShots;
                    CHECK(s.dmg==shotDamage(r,23*.65f,true,s.crit));
                }
            }
            CHECK(centers==1&&storm==int(finish)&&extra==int(echo)&&sideShots==front-1&&rear==back);
        }
    }
    std::puts("PASS Knight: 64 releases, third swing reach +/-1 cm, centre vs side/rear, Stormblade and Lion Guard");
}
static void branches(int rank){
    Run& r=run;
    Input press{};press.skill=true;press.aim={1,0};
    // Shatter scores at most three targets on its own. Glacier Heart
    // scores the same chilled set up to six. Include the edge of the
    // footprint, a missed body, a dead foe and an unprimed neighbour.
    for(int cold=0;cold<=7;++cold)for(bool card:{false,true})for(bool blocked:{false,true}){
        fresh(6);
        if(card)r.artRank(2)=uint8_t(rank);
        if(blocked)r.pending=9;
        for(int i=0;i<cold;++i)dummy(i?float(i):10.37f).chill=2;
        auto& far=dummy(10.39f);far.chill=2;
        auto& dead=dummy(-1,0,0);dead.chill=2;
        auto& warm=dummy(-3);
        technique(r,press);
        const int values[]={0,3,5,8};
        const int base=4*lower(3,cold),extra=card?values[rank]*lower(6,cold):0;
        CHECK(r.skill.uses==1&&r.shield==(blocked?0.f:float(base+extra)));
        CHECK(far.hp==far.maxHp&&warm.hp<warm.maxHp&&dead.hp==0);
        if(cold)CHECK(r.enemies[0].hp<r.enemies[0].maxHp);
    }
    auto delay=[&](int n){for(int j=0;j<n;++j)advanceArts(r);};
    auto assign=[&](int art,bool on){if(on)r.artRank(art)=uint8_t(rank);};
    for(int mask=0;mask<4;++mask){
        const bool core=(mask&1)!=0,relay=(mask&2)!=0;
        // The third successful sword swing can fund the *following*
        // sweep. Put the second target between the two arc boundaries.
        fresh(0);assign(5,core);assign(4,relay);
        dummy(1);
        const auto plain=attackProfile(r);
        for(int i=0;i<3;++i){
            CHECK(r.shield==0);
            swing(r,r.dir,attackProfile(r).arc,false);
        }
        const auto next=attackProfile(r);
        CHECK(r.shield==r.art(5));
        const auto edge=angle(plain.arc.y+.2f)*1.5f;
        auto& outside=dummy(edge.x,edge.y);
        swing(r,r.dir,next.arc,false);
        CHECK((outside.hp<outside.maxHp)==(core&&relay));
        CHECK((next.damage>plain.damage)==(core&&relay));
        r.shield=0;
        CHECK(attackProfile(r).arc.y==plain.arc.y);

        fresh(0);assign(2,core);assign(8,relay);
        auto& home=dummy(1);auto& away=dummy(14);
        beginPower(r,{});
        CHECK(r.shield==r.art(2));
        advancePower(r);
        // The origin does not deal a second hit while the circles overlap.
        const auto guard=powerStats(r);
        CHECK(std::abs(home.maxHp-home.hp-guard.damage)<.01f);
        const auto homeAfter=home.hp;
        r.p=away.p;
        for(int j=0;j<guard.ticks/guard.beats;++j)advancePower(r);
        CHECK(homeAfter-home.hp==r.art(8)&&away.hp<away.maxHp);

        fresh(2);assign(4,core);assign(5,relay);
        auto& quarry=dummy(2);
        volley(3);CHECK((quarry.mark>0)==core&&r.nShots==1);
        r.nShots=0;volley(3);
        int barbs=0;
        for(int i=0;i<r.nShots;++i)barbs+=!weaponShot(r.shots[i]);
        CHECK(barbs==(core&&relay?2:0));
        quarry.mark=0;
        r.nShots=0;volley(3);
        CHECK(r.nShots==1);

        fresh(1);assign(3,core);assign(7,relay);
        // Pull, Dodge amidst the crowd, gain protection before the
        // delayed shock pushes enemies out of range. No second pulse.
        auto& prey=dummy(2);dummy(3);dummy(4);
        technique(r,press);
        CHECK(prey.vel.x<0);
        const float before=prey.hp;
        dashArts(r);r.p.y-=8;
        CHECK(r.shield==3*r.art(7));
        delay(45);CHECK(prey.hp==before);
        delay(8);CHECK(prey.hp==before-r.art(3));
        CHECK((prey.vel.x>0)==core);
        delay(65);CHECK(prey.hp==before-r.art(3));

        fresh(3);assign(11,core);assign(1,relay);
        auto& near=dummy(1);auto& far=dummy(9);
        Input blink{};blink.hasTarget=true;blink.target=far.p;
        beginPower(r,blink);
        CHECK(len2(r.p-near.p)>49);
        technique(r,press);
        const auto a=near.hp,b=far.hp;
        delay(40);CHECK(near.hp==a);
        delay(5);CHECK(near.hp==a-r.art(11));
        delay(6);CHECK(near.hp==a-r.art(11)-r.art(1)&&far.hp==b);

        fresh(4);assign(2,core);assign(4,relay);
        auto& lit=dummy(1);auto& behind=dummy(3.8f);
        technique(r,press);
        CHECK((lit.burn>0)==core);
        // Only the wider blast reaches this neighbour.
        swing(r,r.dir,attackProfile(r).arc,false);
        const float lost=behind.maxHp-behind.hp;
        CHECK(lost==(core&&relay?float(r.art(4)):0.f));

        fresh(5);assign(10,core);assign(4,relay);
        dummy(1);dummy(-1,0,1);
        technique(r,press);const float duration=r.skill.active;
        swing(r,r.dir,attackProfile(r).arc,false);
        CHECK(r.enemies[1].hp==1);
        swing(r,r.dir,attackProfile(r).arc,false);
        defeat(r);
        CHECK(r.kills==int(relay));
        CHECK(r.skill.active==duration+(core&&relay?.5f:0.f));

        // Preparation and payoff share the first real input. A clean foe
        // cannot have been primed by a previous attack or a teammate.
        fresh(6);assign(1,core);assign(2,relay);
        auto& line=dummy(1);
        auto& side=dummy(0,3);
        const auto shatter=techniqueStats(r);
        technique(r,press);
        const auto shieldAfter=r.shield,expectedShield=core?shatter.shield+r.art(2):0.f;
        CHECK(line.maxHp-line.hp==(core?shatter.conditional+r.art(1):shatter.damage));
        CHECK(side.maxHp-side.hp==shatter.damage&&!side.chill);

        fresh(7);assign(3,core);assign(7,relay);
        auto& clean=dummy(2);auto& rim=dummy(5.9f);
        dashArts(r);
        const float ink=clean.maxHp-clean.hp,expectedInk=r.art(7)*(core?3.f:1.f);
        if(shieldAfter!=expectedShield||ink!=expectedInk)
            std::fprintf(stderr,"rank %d case %d Glacier Heart Shield %.1f vs %.1f, Black Ink %.1f vs %.1f\n",
                         rank,mask,shieldAfter,expectedShield,ink,expectedInk);
        CHECK(ink==expectedInk&&shieldAfter==expectedShield);
        CHECK((rim.mark>0)==core&&rim.hp==rim.maxHp);
        delay(35);CHECK(clean.maxHp-clean.hp==ink);
        delay(3);CHECK(clean.maxHp-clean.hp==ink+1.5f*r.art(3)&&rim.hp==rim.maxHp);

        fresh(8);assign(10,core);assign(0,relay);
        // No pre-existing Bones. The delayed return must be the only
        // source within pickup range after the Necromancer has moved.
        r.skill.minions[0]={r.p+V{6,0},r.dir,5,0};
        technique(r,press);
        CHECK(!active(r));delay(40);CHECK(!r.shield&&!active(r));
        delay(6);CHECK(active(r)==r.art(10));
        CHECK(r.shield==r.art(0)*r.art(10));
        delay(30);CHECK(r.shield==r.art(0)*r.art(10));

        // Both effects inspect the original army. Shield capacity can
        // hide the tribute even though the delayed replacement succeeds.
        for(int keep=0;keep<2;++keep)for(int present=0;present<=5;++present)for(int capped=0;capped<2;++capped){
            fresh(8);assign(10,core);assign(11,relay);
            r.spec=keep;r.power.cooldown=12;
            if(capped)r.shield=r.shieldCap();
            for(int j=0;j<present;++j)r.skill.minions[j]={r.p+V{6.f,float(j)},r.dir,6,0};
            technique(r,press);
            const float tribute=capped?r.shieldCap():float(present*r.art(11));
            CHECK(r.shield==tribute);
            CHECK(r.power.cooldown==12-(present&&keep?r.art(10):0));
            CHECK(active(r)==(keep?present:0));
            delay(41);
            CHECK(active(r)==(keep?present:0));
            delay(1);
            CHECK(active(r)==(keep?present:present?r.art(10):0));
            CHECK(r.shield==tribute);
            delay(45);
            CHECK(active(r)==(keep?present:present?r.art(10):0)&&r.shield==tribute);
        }

        // These pairs do not activate one another. Prove both useful
        // outcomes and their separation, including the order of contact.
        fresh(1);
        assign(8,core);assign(9,relay);
        auto& close=dummy(1);Input fissure{};fissure.hasTarget=true;
        fissure.target=r.p+V{16,0};
        beginPower(r,fissure);
        CHECK((close.vel.x<0)==core);
        for(int i=0;i<40;++i)advancePower(r);
        CHECK(r.nShots==0);
        advancePower(r);
        CHECK(r.nShots==r.art(9));
        for(int i=0;i<r.nShots;++i){
            CHECK(!weaponShot(r.shots[i]));
            CHECK(len2(r.shots[i].p-r.power.focus)>64);
        }

        fresh(4);
        assign(1,core);assign(6,relay);
        r.tick=1;r.fire=60;
        auto& landing=dummy(6.3f);
        Input stride{};stride.move=r.dir;stride.dash=true;
        for(int i=0;i<9;++i){pilot(r,stride);stride.dash=false;}
        CHECK(!r.dashTime&&!landing.burn);
        CHECK(landing.maxHp-landing.hp==r.art(6));
        delay(25);CHECK(!landing.burn);
        delay(5);CHECK((landing.burn>0)==core);
        CHECK(landing.maxHp-landing.hp==r.art(6)+r.art(1));
        // A subsequent landing on a prepared enemy can use the full hit.
        const float afterEmbers=landing.hp;
        r.p.x-=6.3f;r.dashCD=0;stride.dash=true;
        for(int i=0;i<9;++i){pilot(r,stride);stride.dash=false;}
        CHECK(afterEmbers-landing.hp==r.art(6)*(core?2:1));

        fresh(5);
        assign(8,core);assign(9,relay);
        const float injured=r.hp;
        beginPower(r,{});
        CHECK(r.nShots==r.art(9)&&r.hp==injured);
        const auto feast=powerStats(r);
        for(int i=0;i<(feast.beats-1)*(feast.ticks/feast.beats);++i)advancePower(r);
        CHECK(r.hp==injured);
        r.hp-=10;
        const float fraction=(r.maxHp-r.hp)*.01f*r.art(8);
        advancePower(r);
        CHECK(std::abs(r.hp-(injured-10+fraction))<.01f);
        while(r.power.ticks)advancePower(r);
        CHECK(std::abs(r.hp-(injured-10+fraction))<.01f);
    }
    // Actual weapon shots. A side shard, the pierced body and the
    // secondary splinters may not plant a second Crystal.
    fresh(6);assign(0,true);assign(5,true);
    dummy(1).chill=2;
    auto& end=dummy(3);end.chill=2;
    volley(8);
    int seeds=0;
    for(const auto& node:r.line.nodes)if(node.life>0){
        ++seeds;CHECK(len2(node.p-end.p)<.01f);
    }
    CHECK(seeds==1);
    const auto prior=end.hp;
    delay(63);CHECK(end.hp==prior-r.art(0));
    delay(63);CHECK(end.hp==prior-r.art(0));
    fresh(6);assign(0,true);r.perks[2]=1;
    dummy(1);dummy(3);volley(8);
    for(const auto& node:r.line.nodes)CHECK(!node.life);
}
