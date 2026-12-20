static void prepareGuard(int donor){
    if(donor==2)beginPower(r,{});
    if(donor==5)for(int j=0;j<3;++j)cut();
    if(donor==6)dashArts(r);
    EXPECT(r.shield==r.art(donor));
}

static void steel(){
    // The Knight is beyond the blast of all three blades. Only the
    // remote interception can trigger a pulse around the Knight.
    for(int receiver:{0,3}){
        compare(0,receiver?1:0,receiver?3:1,receiver?"oath":"riposte",[=]{
            dashArts(r);
            auto& body=targetAt(-3.4f);
            shoot(r,r.p+V{5.4f,0},{},1,2,0);
            waitArts(38);
            EXPECT(r.parries==int(r.art(1)>0));
            EXPECT((r.line.ember==10)==(receiver&&both()));
            EXPECT(injury(body)==(!receiver&&both()?r.art(0):0));
            if(!receiver)return injury(body);
            targetAt(1);cut();
            EXPECT(injury(body)==(both()?45:0));
            return injury(body);
        });
    }
    for(int donor:{2,5,6}){
        compare(0,lower(4,donor),higher(4,donor),"arc",[=]{
            targetAt(1);
            const auto plain=attackProfile(r).arc;
            prepareGuard(donor);
            const auto edge=angle(plain.y+.2f)*1.5f;
            auto& foe=targetAt(edge.x,edge.y);
            cut();
            EXPECT((injury(foe)>0)==both());
            return injury(foe);
        });
        compare(0,donor,10,"rampart",[=]{
            auto& e=targetAt(1);
            prepareGuard(donor);
            const float shield=r.shield,hp=e.hp;
            shift();
            const float amount=hp-e.hp;
            EXPECT(amount==(right()?r.art(10)+shield:0));
            return amount;
        });
    }
    for(int donor:{5,6}){
        compare(0,3,donor,"shielded_swings",[=]{
            targetAt(1);
            prepareGuard(donor);
            if(donor==6)cut();
            cut();EXPECT(!r.line.ember);
            cut();EXPECT((r.line.ember==1)==both());
            auto& witness=targetAt(7);
            cut();
            EXPECT(injury(witness)==(both()?26:0));
            return injury(witness);
        });
    }
    for(int receiver:{10,11}){
        compare(0,9,receiver,receiver==10?"early_pulse":"early_blade",[=]{
            auto& e=targetAt(1);
            r.skill.cooldown=.5f;
            beginPower(r,{});
            shift();
            EXPECT((r.skill.uses>0)==left());
            EXPECT((injury(e)>0)==(receiver==10&&both()));
            EXPECT((r.signature.surge>0)==(receiver==11&&both()));
            return receiver==10?injury(e):r.signature.surge;
        });
    }

    // Ironbreaker. Compare the final blast with the same cast before
    // acquisition of Shield. Never spend on the second shock.
    for(int donor:{0,7,10}){
        compare(1,lower(donor,1),higher(donor,1),"shield_spent",[=]{
            targetAt(1);targetAt(1,1);
            const float base=powerStats(r).finish;
            if(donor==0)cut();
            if(donor==7)dashArts(r);
            if(donor==10)shift();
            EXPECT((r.shield>0)==(r.art(donor)>0));
            const float shield=r.shield;
            const float preview=powerStats(r).finish;
            beginPower(r,{});
            const float spent=r.line.ember;
            EXPECT(spent==(both()?lower(12.f,shield):0));
            EXPECT(closeEnough(preview,base+6*spent)&&closeEnough(preview,powerStats(r).finish));
            EXPECT(r.shield==shield-spent);
            return spent;
        });
    }

    compare(2,0,7,"ranged_arrow",[]{
        auto& e=targetAt(8);
        dashArts(r);
        bolt(e);
        EXPECT(closeEnough(injury(e),20*(1+.01f*r.art(0))*(right()?1.35f:1.f)));
        const float before=e.hp;
        bolt(e,Secondary);
        EXPECT(before-e.hp==20);
        return e.maxHp-before;
    });
    for(int donor:{4,11}){
        compare(2,2,donor,"trap_target",[=]{
            auto& e=targetAt(5.5f);
            dashArts(r);
            if(donor==4)bolt(e);else shift();
            EXPECT((e.mark>0)==right());
            const float hp=e.hp;
            waitArts(38);
            EXPECT(closeEnough(hp-e.hp,both()?MarkMultiplier*r.art(2):0.f));
            return hp-e.hp;
        });
        compare(2,3,donor,"hunt_after_kill",[=]{
            auto& e=targetAt(2,0,1);
            targetAt(0,2);
            if(donor==4)bolt(e);else shift();
            if(e.hp>0)bolt(e,Secondary);
            EXPECT(e.hp<=0&&(e.mark>0)==right());
            defeat(r);
            EXPECT(r.nEnemies==1&&(r.enemies[0].mark>0)==both());
            return r.enemies[0].mark;
        });
        compare(2,lower(donor,5),higher(donor,5),"barbs",[=]{
            auto& e=targetAt(2);
            if(donor==4)bolt(e);else shift();
            EXPECT((e.mark>0)==(r.art(donor)>0));
            const int initial=r.nShots;
            bolt(e);
            EXPECT(r.nShots-initial==(both()?2:0));
            return r.nShots-initial;
        });
    }
    compare(2,7,10,"early_dodge",[]{
        auto& e=targetAt(2);
        r.dashCD=.5f;
        shift();
        EXPECT((r.dashCD==0)==right());
        if(r.dashCD==0)dashArts(r);
        const float hp=e.hp;
        bolt(e);
        EXPECT(closeEnough(hp-e.hp,both()?27.f:20.f));
        return hp-e.hp;
    });
}
