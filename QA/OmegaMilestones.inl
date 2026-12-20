// Compare identical weapon gestures with the selected milestone on and
// off. No casting, technique or dodge. Deliberately hit the wrong target,
// turn and projectile role as well as the positive cases.
static Shot contact(int flags=CoreShot){
    Shot s{};
    s.source=-1;s.vel={23,0};s.p=run.p;s.dmg=10;s.life=1;s.style=flags;
    return s;
}
static void strike(){
    swing(run,{1,0},attackProfile(run).arc,false);
}
static void milestones(){
    auto& r=run;
    float axe[2]{},duel[2]{},skeleton[2]{},frost[2]{};
    for(int on=0;on<=1;++on){
        fresh(0);r.spec=on;r.path=2*on;dummy(1);
        shoot(r,r.p+V{1,0},{-8,0},10,1,0);
        shoot(r,r.p+V{1,.2f},{-8,0},10,1,0);
        const float before=r.hp;
        strike();
        CHECK(r.nShots==0&&r.parries==2&&r.shield==3+3*on&&r.hp==before+2*on);
        fresh(0);r.spec=2*on;r.path=3*on;
        auto& front=dummy(1);strike();strike();
        CHECK(!r.nShots&&front.vel.x>0);
        strike();CHECK(r.nShots==on&&(front.vel.x<0)==bool(on));
        if(on)CHECK(!weaponShot(r.shots[0])&&r.shots[0].dmg==42);

        fresh(1);r.spec=on;r.path=2*on;
        auto& soldier=dummy(1);auto& edge=dummy(2);
        auto heavy=contact(Tempered|CoreShot);
        impactShot(r,heavy,soldier);CHECK(r.shield==2+3*on);
        CHECK(edge.maxHp-edge.hp==22*on);
        heavy.last=soldier.uid;impactShot(r,heavy,edge);CHECK(r.shield==2+3*on);
        fresh(1);r.spec=3*on;r.path=3*on;
        auto& pulled=dummy(1);strike();
        axe[on]=pulled.vel.x;
        heavy=contact(Tempered|CoreShot);
        impactShot(r,heavy,pulled);CHECK((pulled.vel.x<0)==bool(on));
        pulled.type=16;pulled.vel={};impactShot(r,heavy,pulled);CHECK(pulled.vel.x==0);

        fresh(2);r.spec=on;r.path=on;
        auto& prey=dummy(3);auto& next=dummy(5);
        auto arrow=contact();arrow.crit=true;
        impactShot(r,arrow,prey);CHECK(!prey.burn&&prey.maxHp-prey.hp==10+3*on);
        arrow.last=prey.uid;impactShot(r,arrow,next);CHECK(next.burn==4*on);
        fresh(2);r.spec=2*on;r.path=3*on;
        arrow=contact();arrow.pierce=4;
        auto& direct=dummy(2);auto& indirect=dummy(4);
        impactShot(r,arrow,direct);
        CHECK(!r.healing&&r.nShots==2*on);
        if(on)CHECK(!weaponShot(r.shots[0])&&r.shots[0].vel.y*r.shots[1].vel.y<0);
        arrow.last=direct.uid;impactShot(r,arrow,indirect);
        CHECK(r.healing==on&&r.nShots==2*on);

        fresh(3);r.spec=3*on;r.path=on;
        auto& one=dummy(3);auto& two=dummy(4);
        auto orb=contact();
        impactShot(r,orb,one);impactShot(r,orb,two);
        CHECK(!r.shield&&!r.nShots);
        impactShot(r,orb,two);CHECK(r.shield==on&&r.nShots==on);
        if(on)CHECK(!weaponShot(r.shots[0])&&r.shots[0].last==two.uid);
        fresh(3);r.spec=4*on;r.path=2*on;
        auto& centre=dummy(3);auto& inRange=dummy(4);
        auto& outside=dummy(7);
        shoot(r,r.p,{24,0},14,1,-1,CoreShot);CHECK(r.shots[0].pierce==on);
        impactShot(r,orb,centre);CHECK(!inRange.vel.x);
        impactShot(r,orb,centre);CHECK((inRange.vel.x<0)==bool(on)&&outside.vel.x==0);

        fresh(4);r.spec=3*on;r.path=on;
        auto& coal=dummy(2.6f);coal.burn=1;dummy(2.1f).burn=1;
        auto& rear=dummy(-2);
        strike();CHECK(r.shield==2*on&&rear.maxHp-rear.hp==12*on);
        fresh(4);r.spec=2*on;r.path=3*on;r.hp=r.maxHp;
        dummy(1).burn=2;auto& witness=dummy(1,1.6f);
        // Outside the swing, inside the burst.
        witness.p=r.p+V{.01f,1};witness.r=.01f;
        strike();CHECK(witness.maxHp-witness.hp==12*(1+on));
        auto& lit=dummy(7);lit.burn=2;hit(r,lit,20);
        CHECK(lit.maxHp-lit.hp==20+5*on);
        fresh(5);r.spec=on;r.path=on;
        dummy(1);dummy(1,1);dummy(1,-1);
        const float arc=attackProfile(r).arc.y;
        strike();CHECK(r.healing==2*on&&((attackProfile(r).arc.y==arc)==bool(on)));
        fresh(5);r.spec=4*on;r.path=3*on;
        auto& wounded=dummy(1);
        strike();CHECK((wounded.vel.x<0)==bool(on));
        wounded.hp=4000;strike();duel[on]=4000-wounded.hp;

        fresh(6);r.spec=on;r.path=2*on;
        auto& target=dummy(3);
        shoot(r,r.p,{38,0},19,1,-1,0);
        CHECK(r.shots[0].pierce==on);
        impactShot(r,r.shots[0],target);CHECK(target.chill==1.25f+on);
        fresh(6);r.spec=4*on;r.path=3*on;r.artRank(4)=1;
        auto& first=dummy(1);auto ice=contact();
        impactShot(r,ice,first);
        frost[on]=first.maxHp-first.hp;
        CHECK(r.shield==2*on&&first.chill>0);
        first.chill=1;ice.pierce=1;
        impactShot(r,ice,first);CHECK(r.shield==2*on);

        fresh(7);r.spec=on;r.path=2*on;
        auto& haunted=dummy(2);auto blade=contact(CoreShot|Returning);
        impactShot(r,blade,haunted);CHECK((haunted.vel.x<0)==bool(on));
        haunted.hp=0;defeat(r);CHECK(r.healing==on);
        fresh(7);r.spec=3*on;r.path=3*on;
        auto& shade=dummy(2);auto outward=contact();
        impactShot(r,outward,shade);CHECK(shade.mark==3*on&&!r.healing);
        impactShot(r,blade,shade);CHECK(r.healing==on);
        shade.mark=0;impactShot(r,blade,shade);CHECK(r.healing==on);

        fresh(8);r.spec=2*on;r.path=2*on;
        auto& firstKill=dummy(1,0,5);
        auto& ordered=dummy(2);auto sceptre=contact();
        impactShot(r,sceptre,firstKill);CHECK(r.healing==on&&sceptre.pierce==1);
        r.skill.minions[0]={ordered.p,{1,0},4,0};
        const float full=ordered.hp;
        technique(r,{});
        skeleton[on]=full-ordered.hp;
        CHECK(!r.skill.uses&&!r.casts);
        fresh(8);r.spec=3*on;r.path=3*on;
        auto& secondKill=dummy(1,0,5);auto& another=dummy(1,2);
        sceptre=contact();sceptre.last=777;
        impactShot(r,sceptre,secondKill);
        CHECK(sceptre.pierce==on);
        r.skill.minions[0]={another.p,{1,0},4,0};
        technique(r,{});CHECK(r.healing==on&&!r.skill.uses&&!r.casts);
    }
    CHECK(axe[0]>0&&axe[1]==2*axe[0]);
    CHECK(duel[0]>0&&std::abs(duel[1]-1.5f*duel[0])<.01f);
    CHECK(std::abs(frost[0]-10)<.001f&&std::abs(frost[1]-11.6f)<.001f);
    CHECK(skeleton[0]>0&&std::abs(skeleton[1]-1.5f*skeleton[0])<.01f);
    std::puts("PASS 36 weapon interactions at L5 and L9 with positive and negative controls");
}
