// Some pulls are instantaneous velocity changes. Let actual hostile
// movement resolve before looking at the boundary of the next effect.
static void advanceTargets(int frames){
    for(int j=0;j<frames;++j){
        ++r.tick;advanceArts(r);advancePower(r);foes(r,Dt);
    }
}
static void forwardFan(int art){
    EXPECT(r.nShots==r.art(art));
    for(int j=0;j<r.nShots;++j){
        const auto& s=r.shots[j];
        EXPECT(dot(s.vel,r.dashDir)>0&&!weaponShot(s));
    }
}
static void knightField(){
    observe('P',0,0,11,"guard_pierce",[]{
        auto& e=targetAt(2.75f);
        shift();
        EXPECT((e.vel.x>0)==left()&&injury(e)==r.art(0));
        advanceTargets(6);
        EXPECT((len2(e.p-r.p)>sq(3.f))==left());
        releaseWeapon();
        EXPECT(r.nShots==1+int(right()));
        if(right()){
            const auto& blade=r.shots[1];
            EXPECT(blade.pierce>0&&!weaponShot(blade)&&blade.dmg==23.f);
        }
        auto& far=targetAt(6);
        for(int j=0;j<16;++j)projectiles(r,Dt);
        EXPECT(injury(far)>=23.f*(1+int(right())));
    });
    observe('P',0,1,7,"fan_trail",[]{
        r.dashDir={0,1};
        dashArts(r);
        forwardFan(7);
        EXPECT(nodes()==3*int(left()));
        auto& e=targetAt(0,5.4f);
        auto& beyond=targetAt(0,6);
        waitArts(38);
        EXPECT(injury(e)==2*r.art(1)&&injury(beyond)==r.art(1));
    });
    observe('P',0,2,8,"origin_exclusion",[]{
        auto& home=targetAt(1);
        auto& away=targetAt(11);
        beginPower(r,{});
        EXPECT(r.shield==r.art(2));
        advancePower(r);
        const auto stats=powerStats(r);
        EXPECT(closeEnough(injury(home),stats.damage)&&!injury(away));
        const auto before=home.hp;
        r.p=away.p;
        for(int j=0;j<stats.ticks/stats.beats;++j)advancePower(r);
        EXPECT(before-home.hp==r.art(8)&&closeEnough(injury(away),stats.damage));
    });
    observe('P',0,6,7,"fan_repel",[]{
        auto& front=targetAt(2);
        auto& back=targetAt(-2);
        dashArts(r);
        forwardFan(7);
        EXPECT((front.vel.x>0)==left()&&(back.vel.x<0)==left());
        const auto a=front.hp,b=back.hp;
        for(int j=0;j<6;++j)projectiles(r,Dt);
        EXPECT((a>front.hp)==right()&&b==back.hp);
    });
}
static void dwarfField(){
    for(int b:{2,8})observe('P',1,0,b,b==2?"axe_after_step":"axe_after_fissure",[=]{
        auto& e=targetAt(3.4f,2.7f);
        targetAt(3.4f,-2.7f);
        if(b==2)dashArts(r);
        else focusAt(r.p+V{0,8});
        EXPECT((e.vel.x<0)==right());
        advanceTargets(6);
        EXPECT(inArc(r,e.p,e.r,r.dir,attackProfile(r).arc)==right());
        cut();
        EXPECT(r.shield==(both()?3.f:0.f));
    });
    observe('P',1,0,4,"axe_edge_wave",[]{
        auto& front=targetAt(2);
        auto& rear=targetAt(6);
        cut();
        EXPECT(injury(rear)==r.art(0));
        EXPECT(injury(front)>=attackProfile(r).damage*(right()?1.19f:1.f));
    });
    observe('P',1,1,9,"fissure_end",[]{
        r.shield=10;
        auto& e=targetAt(17);
        focusAt(r.p+V{5,0});
        const auto stats=powerStats(r);
        EXPECT(r.line.ember==(left()?10:0));
        for(int j=0;j<40;++j)advancePower(r);
        EXPECT(!injury(e)&&r.nShots==0);
        advancePower(r);
        EXPECT(closeEnough(injury(e),stats.finish)&&r.nShots==r.art(9));
        const V end=constrainRoom(r,r.p+V{14.55f,0},.3f);
        for(int j=0;j<r.nShots;++j)EXPECT(len2(r.shots[j].p-end)<.001f);
    });
    observe('P',1,2,3,"return_to_fault",[]{
        auto& e=targetAt(4);
        shift();
        e.vel={}; // intercept a charge back across the cast point
        e.rush=1;
        dashArts(r);
        EXPECT((e.vel.x<0)==left()&&(e.rush==0)==left());
        r.p.x+=8;
        const auto before=e.hp;
        waitArts(50);
        EXPECT(before-e.hp==r.art(3)&&(e.vel.x>0)==right());
    });
    observe('P',1,2,6,"opposed_ends",[]{
        auto& home=targetAt(-2);
        auto& away=targetAt(8);
        dashArts(r);
        EXPECT((home.vel.x>0)==left());
        r.p.x+=5.6f;land();
        EXPECT((away.vel.x>0)==right()&&injury(away)==(right()?24:0));
        EXPECT(!injury(home));
    });
    observe('P',1,2,7,"count_before_motion",[]{
        auto& e=targetAt(5.5f);targetAt(-3);
        dashArts(r);
        EXPECT(r.shield==r.art(7));
        EXPECT((e.vel.x<0)==(r.art(2)>5.5f));
        advanceTargets(5);
        EXPECT(r.shield==r.art(7));
    });
    observe('P',1,3,11,"line_then_fault",[]{
        auto& lateral=targetAt(0,3);
        auto& distant=targetAt(9);
        shiftArts(r,{});
        EXPECT(!injury(lateral)&&injury(distant)==r.art(11));
        waitArts(50);
        EXPECT(injury(lateral)==r.art(3)&&injury(distant)==r.art(11));
    });
    observe('P',1,4,6,"edge_after_landing",[]{
        auto& e=targetAt(1.55f);e.clock=.48f; // avoid the separate recoil from its bite
        land();EXPECT((e.vel.x>0)==right());
        advanceTargets(4);
        const float distance=len2(e.p-r.p);
        EXPECT((distance>1)==right()&&distance<4);
        const float hp=e.hp;
        cut();
        EXPECT(hp-e.hp>=attackProfile(r).damage*(both()?1.19f:1.f));
    });
    observe('P',1,8,11,"pull_to_line",[]{
        auto& e=targetAt(2,4);
        focusAt(r.p+V{5,0});
        EXPECT((e.vel.y<0)==left());
        advanceTargets(6);
        EXPECT((std::abs(e.p.y-r.p.y)<1.98f)==left());
        const auto hp=e.hp;
        signatureShift(r,r.dir);
        EXPECT(hp-e.hp==(both()?r.art(11):0));
    });
    observe('P',1,7,8,"next_density",[]{
        auto& e=targetAt(0,4.9f);
        focusAt(r.p+V{6,0});
        EXPECT((e.vel.y<0)==right());
        r.p.y-=2;
        advanceTargets(6);
        EXPECT((len2(e.p-r.p)<=25)==right());
        dashArts(r);
        EXPECT(r.shield==(both()?r.art(7):0));
    });
}
static void rangerField(){
    for(int b:{6,10})observe('P',2,0,b,b==6?"arrow_after_step":"arrow_after_cover",[=]{
        auto& e=targetAt(2.8f);
        if(b==6){r.dashDir={-1,0};dashArts(r);}
        else{r.dashCD=1;shift();EXPECT((r.dashCD==0)==right());}
        EXPECT((e.vel.x>0)==right());
        r.p.x-=3.7f;
        advanceTargets(6);
        EXPECT((len2(e.p-r.p)>49)==right());
        const auto hp=e.hp;
        bolt(e);
        EXPECT(closeEnough(hp-e.hp,20.f*(1+(right()?.01f*r.art(0):0.f))));
    });
    observe('P',2,1,2,"trap_redirect",[]{
        auto& e=targetAt(-2);
        auto& mark=targetAt(5.5f);
        mark.mark=2;
        dashArts(r);
        focusAt(r.p);
        EXPECT((e.vel.x>0)==left());
        const auto hp=mark.hp;
        waitArts(38);
        EXPECT(closeEnough(hp-mark.hp,r.art(2)*MarkMultiplier)&&!injury(e));
    });
    for(int a:{1,8})observe('P',2,a,9,a==1?"pull_then_ring":"ring_then_pull",[=]{
        auto& e=targetAt(5);
        focusAt(r.p+V{3,0});
        EXPECT((e.vel.x<0)==(a==1&&left()));
        EXPECT(r.nShots==r.art(9));
        for(int j=0;j<r.nShots;++j)EXPECT(len2(r.shots[j].p-r.power.focus)<.001f);
        e.vel={};
        const auto stats=powerStats(r);
        for(int j=0;j<=stats.ticks/stats.beats;++j){
            advancePower(r);
            if(j==0)projectiles(r,Dt);
        }
        EXPECT((e.vel.x<0)==(a==8&&left()));
        for(int j=0;j<r.nShots;++j)EXPECT(len2(r.shots[j].p-r.power.focus)>.01f);
    });
}

static void mageField(){
    observe('P',3,0,8,"arrival_discharge",[]{
        auto& e=targetAt(7);
        const auto pos=e.p;
        focusAt(r.p+V{10,0});
        EXPECT(injury(e)==(left()?34:0));
        EXPECT(len2(e.p-pos)<.001f&&(e.vel.x>0)==right());
    });
    for(int b:{7,11}){
        observe('P',3,1,b,b==7?"shards_from_home":"storm_at_home",[=]{
            const auto home=r.p;
            auto& e=targetAt(1);
            focusAt(r.p+V{9,0});
            if(b==11)shift();else dashArts(r);
            const auto hp=e.hp;
            EXPECT(r.nShots==r.art(7));
            for(int j=0;j<r.nShots;++j)EXPECT(len2(r.shots[j].p-home)<.001f);
            waitArts(45);EXPECT(hp-e.hp==r.art(11));
            waitArts(6);EXPECT(hp-e.hp==r.art(11)+r.art(1));
            waitArts(192);
            EXPECT(!r.line.ember);
            r.nShots=0;r.skill.cooldown=0;
            if(b==11)shift();else dashArts(r);
            for(int j=0;j<r.nShots;++j)EXPECT(len2(r.shots[j].p-r.p)<.001f);
            if(r.art(11))EXPECT(len2(r.signature.anchor-r.p)<.001f);
        });
    }
    observe('P',3,2,6,"origin_discharge",[]{
        auto& e=targetAt(2);
        dashArts(r);
        EXPECT(injury(e)==(left()?29:0)&&(e.vel.x<0)==right());
    });
    observe('P',3,5,6,"opposite_flanks",[]{
        auto& e=targetAt(2);
        dashArts(r);EXPECT((e.vel.x<0)==right());
        releaseWeapon();
        const int firstShots=r.nShots;
        releaseWeapon();
        EXPECT(firstShots==2+int(left())&&r.nShots==firstShots*2);
        if(left()){
            const auto& a=r.shots[firstShots-1];const auto& b=r.shots[r.nShots-1];
            EXPECT((a.p.y-r.p.y)*(b.p.y-r.p.y)<0);
            EXPECT(a.vel.y*b.vel.y<0&&(a.style&Seeking)&&(b.style&Seeking));
        }
    });
    observe('P',3,6,7,"seeking_from_entry",[]{
        const auto home=r.p;
        focusAt(home+V{9,0});
        auto& e=targetAt(-2);
        dashArts(r);
        EXPECT((e.vel.x>0)==left()&&r.nShots==r.art(7));
        for(int j=0;j<r.nShots;++j)
            EXPECT((r.shots[j].style&Seeking)&&len2(r.shots[j].p-home)<.001f);
    });
    observe('P',3,6,10,"storm_after_dodge",[]{
        auto& e=targetAt(-2.9f);
        dashArts(r);
        EXPECT((e.vel.x>0)==left());
        r.p.x+=6.3f;
        advanceTargets(6);
        EXPECT((len2(e.p-r.p)<64)==left());
        shift();
        EXPECT(r.shield==(both()?r.art(10):0));
    });
    observe('P',3,8,9,"nova_overlap",[]{
        auto& e=targetAt(2);
        focusAt(r.p+V{4,0});
        EXPECT(injury(e)==2*r.art(9)&&(e.vel.x>0)==left());
    });
}
static void paladinField(){
    observe('P',4,3,6,"halo_boundary",[]{
        beginPower(r,{});
        advancePower(r);
        r.p.x+=powerRadius(r)+2;
        auto& e=targetAt(3);
        for(int j=0;j<60;++j)advancePower(r);
        EXPECT(injury(e)==r.art(3)&&(e.burn>0)==left());
        const auto hp=e.hp;
        land();EXPECT(hp-e.hp==(left()?2:1)*r.art(6));
    });
    observe('P',4,4,8,"hammer_in_group",[]{
        auto& e=targetAt(4.75f);
        focusAt(e.p);
        EXPECT((e.vel.x<0)==right());
        advanceTargets(5);
        EXPECT(e.burn>0&&inArc(r,e.p,e.r,r.dir,attackProfile(r).arc)==right());
        auto& behind=targetAt(2.9f,2.8f);
        behind.p=e.p+V{0,2.8f};
        const auto bearing=normal(e.p-r.p);
        const V arc=attackProfile(r).arc;
        // Keep this witness out of the swing even if the pull changed
        // the epicentre. Only the wider burst may reach it.
        if(inArc(r,behind.p,behind.r,bearing,arc))behind.p=e.p-V{2.8f,0};
        EXPECT(!inArc(r,behind.p,behind.r,bearing,arc));
        cut();
        EXPECT(injury(behind)==(both()?r.art(4):0));
    });
    observe('P',4,8,9,"outgoing_rays",[]{
        auto& e=targetAt(2);
        beginPower(r,{});
        EXPECT((e.vel.x<0)==left()&&r.nShots==r.art(9));
        for(int j=0;j<r.nShots;++j)EXPECT((r.shots[j].style&HotShot)&&len2(r.shots[j].p-r.p)<.001f);
        for(int j=0;j<6;++j)projectiles(r,Dt);
        EXPECT((e.burn>0)==right()&&injury(e)==(right()?30:0));
    });
    observe('P',4,8,10,"group_recovery",[]{
        targetAt(4.5f,1.5f);targetAt(4.5f,-1.5f);
        beginPower(r,{});
        advanceTargets(5);
        shift();
        const float cd=r.power.cooldown;
        cut();
        EXPECT(closeEnough(cd-r.power.cooldown,both()?.6f:0.f));
    });
}
static void ravagerField(){
    observe('P',5,1,4,"rear_not_duelist",[]{
        auto& e=targetAt(2);
        auto& back=targetAt(-1);
        cut();cut();
        EXPECT((r.line.target==e.uid)==left()&&r.line.streak==int(left()));
        EXPECT((injury(back)>0)==right());
        cut();
        EXPECT(r.line.streak==2*int(left()));
    });
    for(int b:{6,7}){
        observe('P',5,1,b,b==6?"pull_then_duel":"separate_landings",[=]{
            auto& body=targetAt(1);
            cut();cut();cut();
            auto& front=targetAt(-6);
            r.dashDir={-1,0};
            const auto hp=body.hp;
            dashArts(r);
            EXPECT(hp-body.hp==(left()?50:0)&&r.line.streak==0);
            EXPECT((front.vel.x>0)==bool(r.art(6)));
            r.p.x-=5.6f;
            land();
            EXPECT(closeEnough(injury(front),1.6f*r.art(7)));
            EXPECT(hp-body.hp==(left()?50:0));
        });
    }
    observe('P',5,3,6,"pull_beyond_burst",[]{
        auto& near=targetAt(-2);
        auto& remote=targetAt(6);
        dashArts(r);
        EXPECT(injury(near)==r.art(3));
        EXPECT(!injury(remote)&&(remote.vel.x<0)==right());
    });
    observe('P',5,3,7,"overlap_landings",[]{
        auto& middle=targetAt(3);
        auto& remote=targetAt(7);
        dashArts(r);
        EXPECT(injury(middle)==r.art(3)&&!injury(remote));
        r.p.x+=5.6f;
        land();
        EXPECT(closeEnough(injury(middle),r.art(3)+1.6f*r.art(7)));
        EXPECT(closeEnough(injury(remote),1.6f*r.art(7)));
    });
    observe('P',5,6,7,"pull_to_impact",[]{
        auto& e=targetAt(2.5f,3.8f);
        dashArts(r);
        EXPECT((e.vel.y<0)==left());
        advanceTargets(6);
        r.p.x+=5.6f;
        land();
        EXPECT(closeEnough(injury(e),both()?1.6f*r.art(7):0.f));
    });
    observe('P',5,6,9,"axes_after_pull",[]{
        auto& e=targetAt(6);
        dashArts(r);
        EXPECT((e.vel.x<0)==left());
        advanceTargets(5);
        EXPECT((e.p.x-r.p.x<4.5f)==left());
        beginPower(r,{});
        EXPECT(r.nShots==r.art(9));
        for(int j=0;j<9;++j)projectiles(r,Dt);
        EXPECT((injury(e)>0)==both());
    });
}

static void oracleField(){
    observe('P',6,0,8,"crystal_centre",[]{
        auto& e=targetAt(4.8f);
        focusAt(r.p);
        EXPECT((e.vel.x<0)==right());
        advanceTargets(57);
        EXPECT((len2(e.p-r.p)<=sq(3+e.r))==right());
        const auto hp=e.hp;
        advanceTargets(5);
        EXPECT(hp-e.hp==(both()?r.art(0):0));
    });
    observe('P',6,1,10,"line_before_fan",[]{
        auto& e=targetAt(3);
        shiftArts(r,{});
        EXPECT(injury(e)==r.art(1)&&r.nShots==r.art(10));
        EXPECT((e.chill>0)==left());
        for(int j=0;j<9;++j)projectiles(r,Dt);
        EXPECT((injury(e)>r.art(1))==right());
        EXPECT((e.chill>0)==(left()||right()));
    });
    observe('P',6,3,6,"pull_to_trail",[]{
        auto& e=targetAt(-2.8f);
        dashArts(r);
        EXPECT((e.vel.x>0)==right()&&nodes()==3*int(left()));
        if(left())EXPECT(len2(r.line.nodes[0].p-r.p)<.001f);
        waitArts(38);
        EXPECT(injury(e)==r.art(3));
    });
    observe('P',6,6,7,"chill_once",[]{
        auto& e=targetAt(2.5f);
        auto& late=targetAt(4.6f);
        dashArts(r);
        EXPECT((e.vel.x<0)==left()&&(e.chill>0)==right());
        EXPECT((late.vel.x<0)==(r.art(6)>4.6f));
        EXPECT(!late.chill);
        late.p=r.p+V{3,0};
        waitArts(5);
        EXPECT(!late.chill);
    });
    observe('P',6,8,9,"ice_echo",[]{
        auto& e=targetAt(4);
        auto& other=targetAt(-4);
        focusAt(r.p);
        EXPECT((e.vel.x<0)==left()&&(other.vel.x>0)==left());
        // Isolate a cold and a warm contact of the same delayed pulse.
        advancePower(r);EXPECT(e.chill>0);
        waitArts(40);
        auto& warm=targetAt(0,3);
        const auto hp=e.hp,arrival=warm.hp;
        waitArts(4);
        EXPECT(hp-e.hp==2*r.art(9)&&arrival-warm.hp==r.art(9));
    });
}
static void veilField(){
    observe('P',7,3,6,"pull_then_gate",[]{
        auto& e=targetAt(-3.9f);
        dashArts(r);
        EXPECT(e.mark==(right()?3:(left()?2:0))&&(e.vel.x>0)==right());
        waitArts(38);
        EXPECT(closeEnough(injury(e),MarkMultiplier*r.art(3)));
    });
    observe('P',7,6,8,"future_centre",[]{
        auto& e=targetAt(-3.9f);
        dashArts(r);
        const V centre=r.p+V{5,0};
        EXPECT(len2(e.p-centre)>49);
        advanceTargets(7);
        EXPECT((len2(e.p-centre)<=49)==left());
        focusAt(centre);
        EXPECT(r.shield==(both()?r.art(8):0));
    });
}
static void boneField(){
    observe('P',8,1,6,"bone_pull",[]{
        if(left())traceAt(r,r.p+V{1.7f,0},8);
        auto& e=targetAt(-3.9f);
        r.skill.minions[0]={r.p,r.dir,4,2};
        dashArts(r);
        EXPECT((e.vel.x>0)==right());
        advanceTargets(7);
        shiftArts(r,{});
        EXPECT(injury(e)==(both()?r.art(1):0));
    });
    observe('P',8,6,7,"two_anchors",[]{
        auto& e=targetAt(-2);
        auto& pet=r.skill.minions[4];
        pet={r.p+V{-5,0},r.dir,4,2};
        dashArts(r);
        EXPECT((e.vel.x<0)==left()&&r.shield==r.art(7));
        r.p.x+=5.6f;
        land();
        EXPECT((len2(pet.p-r.p)<4)==right()&&(pet.wait==0)==right());
        EXPECT(e.p.x<r.p.x-5);
    });
    observe('P',8,7,9,"rally_then_pulse",[]{
        auto& pet=r.skill.minions[4];
        pet={r.p+V{-6,0},r.dir,4,2};
        dashArts(r);r.p.x+=5.6f;
        land();
        EXPECT((len2(pet.p-r.p)<4)==left());
        const auto home=pet.p;
        auto& e=targetAt(4);
        beginPower(r,{});
        EXPECT(len2(pet.p-home)<.001f&&legionStatus(r).active==legion(r).size+1);
        // The first member of the renewed formation is at 1.6 m.
        // A gathered reserve at 1.4 m reaches the same target.
        EXPECT(injury(e)==r.art(9)*(1+int(left())));
    });
}
