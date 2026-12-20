// A timing, position or trade-off may be useful without a damage
// multiplier. Check the two independent effects, their real ordering,
// targets and exclusions. Never add unrelated quantities into a score.
template<class Trial>
static void observe(char kind,int pilot,int a,int b,const char* name,Trial trial){
    hero=pilot;first=a;second=b;
    EXPECT(a<b&&linkedArts(hero,a,b)&&!checked[hero][a][b]);
    checked[hero][a][b]=true;
    ++tests;
    for(leftRank=1;leftRank<=3;++leftRank)for(rightRank=1;rightRank<=3;++rightRank){
        for(int slot=0;slot<4;++slot){
            prepare(slot);
            trial();
            EXPECT(r.hp>0&&r.hp<=r.maxHp&&r.shield>=0&&r.shield<=r.shieldCap());
            ++profiles;
        }
    }
    std::printf("TACTIC %c %d %d %d 36 %s\n",kind,pilot,a,b,name);
}
static void focusAt(V point){
    Input i{};i.target=point;i.hasTarget=true;
    beginPower(r,i);
    EXPECT(r.casts==1);
}
static void land(){
    r.dashTime=Dt;r.fire=10;
    pilot(r,{});
    EXPECT(!r.dashTime);
}
static void releaseWeapon(){
    r.fire=0;fire(r,{});
    EXPECT(r.fire>0);
}
static void timing(){
    observe('T',0,0,3,"parry_two_clocks",[]{
        auto& e=targetAt(2);
        auto& far=targetAt(6);
        shoot(r,r.p+V{1,0},{},1,1,0);
        cut();
        EXPECT(r.parries==1&&r.nShots==0&&!injury(far));
        const auto once=injury(e);
        EXPECT(once>r.art(0)&&r.line.ember==(right()?10:0));
        EXPECT((r.line.guard>0)==left());
        parryArts(r);
        EXPECT(injury(e)==once);
        cut();
        EXPECT(!r.line.ember&&injury(far)==(right()?45:0));
    });
    for(int a:{0,4}){
        observe('T',1,a,5,a?"heavy_edge":"heavy_wave",[=]{
            auto& front=targetAt(2);
            auto& rear=targetAt(5);
            const auto base=attackProfile(r).damage;
            releaseWeapon();
            EXPECT(injury(rear)==r.art(0));
            EXPECT(injury(front)>=(a==4&&left()?base*1.19f:base));
            EXPECT(r.signature.strikes==1&&r.nShots==5);
            releaseWeapon();
            EXPECT(r.nShots==10);
            for(int j=0;j<10;++j)EXPECT(bool(r.shots[j].style&Tempered)==(j==7));
            auto& heavy=r.shots[7];
            impactShot(r,heavy,rear);
            EXPECT(r.nShots==10+r.art(5));
            heavy.last=rear.uid;
            impactShot(r,heavy,front);
            EXPECT(r.nShots==10+r.art(5));
        });
    }
    for(int b:{7,10}){
        observe('T',1,3,b,b==7?"shield_before_fault":"guard_before_fault",[=]{
            auto& e=targetAt(2);targetAt(3);targetAt(4);
            shift();
            EXPECT(e.vel.x<0&&r.shield==r.art(10));
            if(b==7)dashArts(r);
            const auto hp=e.hp;
            r.p.y-=8;
            waitArts(45);
            EXPECT(hp==e.hp&&r.shield==3*r.art(7)+r.art(10));
            waitArts(7);
            EXPECT(hp-e.hp==r.art(3)&&(e.vel.x>0)==left());
        });
    }
    observe('T',2,0,4,"first_arrow",[]{
        auto& e=targetAt(8);
        const float raw=20*(1+.01f*r.art(0));
        bolt(e);
        EXPECT(closeEnough(injury(e),raw)&&e.mark==r.art(4));
        const auto hp=e.hp;
        bolt(e);
        EXPECT(closeEnough(hp-e.hp,raw*(right()?MarkMultiplier:1.f)));
        e.p.x=r.p.x+7;
        const auto remaining=e.hp;
        bolt(e);
        EXPECT(closeEnough(remaining-e.hp,20.f*(right()?MarkMultiplier:1.f)));
    });
    observe('T',2,1,8,"pull_after_volley",[]{
        auto& e=targetAt(5);
        focusAt(r.p+V{3,0});
        EXPECT((e.vel.x<0)==left());
        e.vel={};
        advancePower(r);
        EXPECT(!e.vel.x);
        const auto s=powerStats(r);
        for(int n=0;n<s.ticks/s.beats;++n)advancePower(r);
        EXPECT((e.vel.x<0)==right());
    });
    observe('T',2,6,7,"breakaway_window",[]{
        auto& e=targetAt(2);
        dashArts(r);
        EXPECT(injury(e)==(left()?8:0)&&(e.vel.x>0)==left());
        EXPECT(r.signature.surge==r.art(7));
        const auto hp=e.hp;
        bolt(e);
        EXPECT(hp-e.hp==(right()?27.f:20.f));
        waitArts(181);
        const auto after=e.hp;
        bolt(e);EXPECT(after-e.hp==20);
    });
    observe('T',3,1,9,"nova_before_trace",[]{
        auto& home=targetAt(1);
        auto& away=targetAt(10);
        focusAt(away.p);
        EXPECT(injury(home)==r.art(9)&&injury(away)==r.art(9));
        waitArts(46);
        EXPECT(injury(home)==r.art(9));
        waitArts(4);
        EXPECT(injury(home)==r.art(1)+r.art(9)&&injury(away)==r.art(9));
    });
    observe('T',3,2,7,"discharge_once",[]{
        const auto origin=r.p;
        focusAt(origin+V{10,0});
        auto& victim=targetAt(-9);
        dashArts(r);
        EXPECT(injury(victim)==(left()?58:0));
        EXPECT(r.nShots==r.art(7)&&(r.signature.lock>0)==left());
        for(int j=0;j<r.nShots;++j)EXPECT(len2(r.shots[j].p-origin)<.001f);
        dashArts(r);EXPECT(injury(victim)==(left()?87:0));
    });
    observe('T',3,10,11,"storm_banks",[]{
        auto& home=targetAt(1);
        auto& away=targetAt(10);
        focusAt(away.p);
        shift();
        EXPECT(r.shield==r.art(10));
        const auto near=home.hp,remote=away.hp;
        waitArts(40);EXPECT(home.hp==near);
        waitArts(4);EXPECT(near-home.hp==r.art(11)&&remote==away.hp);
    });
    observe('T',4,5,10,"hammer_three",[]{
        for(int j=0;j<3;++j)ignite(r,targetAt(1.f+.6f*j),3);
        shift();
        const float hp=r.hp;
        r.power.cooldown=10;
        cut();
        EXPECT(closeEnough(r.hp-hp,2.f*r.art(5)));
        EXPECT(closeEnough(r.power.cooldown,right()?9.1f:10.f));
        waitArts(362);
        const float before=r.power.cooldown;
        cut();
        EXPECT(before==r.power.cooldown);
    });
    for(int b:{3,7}){
        observe('T',5,0,b,b==3?"takeoff_threshold":"landing_missing",[=]{
            r.hp=.3f*r.maxHp;
            auto& e=targetAt(2);
            cut();const auto hp=e.hp;
            EXPECT(r.shield==r.art(0));
            dashArts(r);
            EXPECT(hp-e.hp==2*r.art(3));
            land();
            EXPECT(closeEnough((hp-e.hp)-2*r.art(3),1.7f*r.art(7)));
            EXPECT(r.shield==r.art(0));
        });
    }
    observe('T',6,0,9,"early_fracture",[]{
        auto& old=targetAt(3);
        focusAt(old.p);
        advancePower(r);
        EXPECT(old.chill>0);
        // A creature already present is chilled by the native first
        // wave. Only a later arrival can discriminate the early break.
        auto& e=targetAt(2);
        for(int j=0;j<36;++j){advanceArts(r);advancePower(r);}
        EXPECT(!injury(e)&&!e.chill);
        shift();
        EXPECT((e.chill>0)==left());
        const auto hp=e.hp,prior=old.hp;
        for(int j=0;j<7;++j){advanceArts(r);advancePower(r);}
        EXPECT(hp-e.hp==(left()?2:1)*r.art(9)&&prior-old.hp==2*r.art(9));
        EXPECT(!nodes());
    });
    observe('T',6,4,5,"no_recursive_forks",[]{
        auto& e=targetAt(1);
        auto& other=targetAt(2);
        e.chill=other.chill=2;
        bolt(e);
        EXPECT(closeEnough(injury(e),20.f*(1+.01f*r.art(4))));
        EXPECT(r.nShots==r.art(5));
        if(right()){
            impactShot(r,r.shots[0],other);
            EXPECT(injury(other)==17&&r.nShots==r.art(5));
        }
    });
    observe('T',7,2,10,"heal_then_spend",[]{
        auto& e=targetAt(2,0,1);
        e.mark=3;
        addWounds(r,e.uid,4);
        const auto hp=r.hp;
        shift();
        EXPECT(closeEnough(r.hp-hp,float(r.art(2)))&&e.hp<=0);
        EXPECT(woundCount(r,e.uid)==(right()?0:4));
    });
    observe('T',7,8,9,"count_then_kill",[]{
        auto& e=targetAt(2,0,1);
        targetAt(4);
        e.mark=3;
        focusAt(e.p);
        EXPECT((e.hp<=0)==right()&&r.shield==2*r.art(8));
    });
    observe('T',8,1,3,"empty_refund",[]{
        r.power.cooldown=8;r.dashCD=4;
        if(left())for(int j=0;j<3;++j)traceAt(r,r.p+V{2,float(j)},8);
        shift();
        EXPECT(r.dashCD==(right()?2.f:4.f)&&r.power.cooldown==(left()?6.f:8.f));
        EXPECT(!legionStatus(r).bones);
    });
    observe('T',8,8,9,"spare_slot",[]{
        auto& e=targetAt(9);
        auto& pet=r.skill.minions[4];
        pet={e.p,r.dir,4,1};
        beginPower(r,{});
        EXPECT(pet.life==4+r.art(8)&&injury(e)==r.art(9));
        EXPECT(pet.wait==(right()?0:1));
    });
    observe('T',8,10,11,"count_before_raise",[]{
        r.skill.minions[0]={r.p+V{7,0},r.dir,5,0};
        shift();EXPECT(!legionStatus(r).active&&r.shield==r.art(11));
        waitArts(41);EXPECT(!legionStatus(r).active);
        waitArts(2);
        EXPECT(legionStatus(r).active==r.art(10)&&r.shield==r.art(11));
    });
}

static void tradeOffs(){
    // Leaving a stationary sanctuary trades its local heal for the
    // traveller's blast. Incense checks departure even though it heals
    // on arrival.
    observe('C',4,3,7,"outside_halo",[]{
        beginPower(r,{});
        advancePower(r);
        r.p.x+=powerRadius(r)-1;
        const float hp=r.hp;
        dashArts(r);
        r.p.x+=4;land();
        EXPECT(closeEnough(r.hp-hp,right()?6.f:0.f));
        auto& outside=targetAt(2);
        const float after=r.hp;
        for(int j=0;j<59;++j)advancePower(r);
        EXPECT(injury(outside)==r.art(3)&&(outside.burn>0)==left()&&r.hp==after);
        dashArts(r);
        const auto before=r.hp;
        land();EXPECT(r.hp==before);
    });
    observe('C',5,0,5,"heal_over_half",[]{
        r.hp=r.maxHp*.5f-1;
        auto& e=targetAt(1);
        e.hp=4000;
        cut();EXPECT(r.shield==r.art(0));
        waitArts(62);
        cut();EXPECT(r.shield==2*r.art(0));
        EXPECT((r.hp>.5f*r.maxHp)==right());
        waitArts(62);
        cut();EXPECT(r.shield==(right()?2:3)*r.art(0));
    });
    for(int a:{0,3}){
        observe('C',5,a,8,a?"heal_over_rush":"heal_over_guard",[=]{
            const float native=powerStats(r).heal;
            r.hp=(a?.34f:.49f)*r.maxHp-native;
            auto& e=targetAt(2);
            if(a)dashArts(r);else cut();
            EXPECT(a?injury(e)==2*r.art(3):r.shield==r.art(0));
            const auto hp=r.hp;
            beginPower(r,{});
            for(int j=0;j<600&&r.power.ticks;++j){advancePower(r);advanceArts(r);}
            EXPECT(!r.power.ticks&&!r.line.guard);
            EXPECT(closeEnough(r.hp-hp,native+.01f*r.art(8)*(r.maxHp-hp-native)));
            if(a){
                const auto before=e.hp;
                dashArts(r);
                EXPECT(before-e.hp==(right()?1:2)*r.art(3));
            }else{
                cut();EXPECT(r.shield==(right()?1:2)*r.art(0));
            }
        });
    }
    observe('C',6,0,3,"four_crystals",[]{
        auto& old=targetAt(-7);
        auto& next=targetAt(-12);
        bolt(old);bolt(next);
        waitArts(55);
        dashArts(r);
        EXPECT(nodes()==lower(4,int(left())*2+int(right())*3));
        const auto a=old.hp,b=next.hp;
        waitArts(7);
        EXPECT(a-old.hp==(right()?0:r.art(0))&&b-next.hp==r.art(0));
        EXPECT(nodes()==3*int(right()));
    });
    observe('C',7,4,10,"spend_or_bleed",[]{
        auto& e=targetAt(1);
        for(int i=0;i<3;++i)bolt(e);
        EXPECT(woundCount(r,e.uid)==(left()?3:0));
        const auto hp=e.hp;
        shift();
        EXPECT(closeEnough(hp-e.hp,techniqueStats(r).damage+(left()?4:1)*r.art(10)));
        const float after=e.hp;
        r.tick=30;advanceArts(r);
        EXPECT(closeEnough(after-e.hp,right()?0.f:1.5f*r.art(4)));
    });
    observe('C',8,0,1,"collect_or_blast",[]{
        auto& e=targetAt(1);
        if(left()||right())traceAt(r,r.p,8);
        advanceArts(r);
        EXPECT(r.shield==r.art(0)&&legionStatus(r).bones==int(right()&&!left()));
        shiftArts(r,{});
        EXPECT(injury(e)==(left()?0:r.art(1)));
        r.shield=r.shieldCap();
        if(left()||right())traceAt(r,r.p,8);
        advanceArts(r);
        EXPECT(legionStatus(r).bones==int(right()||left()));
        const auto hp=e.hp;
        shiftArts(r,{});
        EXPECT(hp-e.hp==r.art(1));
    });
    observe('C',8,0,2,"reserve_at_cap",[]{
        r.shield=r.shieldCap()-1;
        beginPower(r,{});
        r.p=r.skill.minions[0].p;
        EXPECT(legionStatus(r).bones==(left()?legion(r).size:0));
        advanceArts(r);
        EXPECT((r.shield==r.shieldCap())==(left()||right()));
        EXPECT(legionStatus(r).bones==(left()?legion(r).size-int(!right()):0));
    });
    observe('C',8,3,10,"army_state",[]{
        r.dashCD=4;
        shift();
        EXPECT(r.dashCD==(left()?2:4)&&!r.signature.echo);
        r.skill.minions[0]={r.p+V{8,0},r.dir,5,1};
        r.skill.cooldown=0;r.dashCD=4;
        shift();
        EXPECT(r.dashCD==4&&(r.signature.echo>0)==right());
        waitArts(43);
        EXPECT(legionStatus(r).active==r.art(10));
    });
}
