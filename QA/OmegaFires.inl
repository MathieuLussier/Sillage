static void arcanist(){
    // With no other enemy in reach the first lightning hit is also its end.
    for(int source:{0,2,4}){
        compare(3,lower(3,source),higher(3,source),"terminal_burst",[=]{
            auto& test=targetAt(6);
            if(source==0)castArts(r,r.p,r.p);
            if(source==2)dashArts(r);
            if(source==4){
                auto& origin=targetAt(1);
                bolt(origin);bolt(origin);
            }
            const float plain=source==0?34.f:(source==2?29.f:18.f);
            EXPECT(closeEnough(injury(test),r.art(source)?plain+r.art(3):0.f));
            return injury(test);
        });
    }
    compare(3,4,5,"third_orb",[]{
        // One of the two initial orbs misses. The additional projectile
        // must come from the real volley and be accepted as a weapon hit.
        auto& near=targetAt(3);
        auto& distant=targetAt(8);
        r.fire=0;fire(r,{});
        EXPECT(r.nShots==2+int(right()));
        impactShot(r,r.shots[0],near);
        EXPECT(!injury(distant));
        if(right())impactShot(r,r.shots[2],near);
        EXPECT((injury(distant)>0)==both());
        return injury(distant);
    });
}

static void rays(int source,Enemy& victim){
    if(source==1){r.dashDir={-1,0};dashArts(r);waitArts(38);}
    if(source==2)shift();
    if(source==9){
        signatureCast(r,r.p);
        EXPECT(r.nShots==r.art(9));
        for(int i=0;i<6;++i)projectiles(r,Dt);
    }
    EXPECT((victim.burn>0)==(r.art(source)>0));
}

static void paladin(){
    compare(4,0,5,"tithe_overheal",[]{
        r.hp=r.maxHp;
        auto& e=targetAt(1);
        cut();
        EXPECT(!r.shield&&e.burn>0);
        cut();
        EXPECT(closeEnough(r.shield,r.art(5)*r.art(0)*.01f));
        return r.shield;
    });
    compare(4,0,7,"incense_overheal",[]{
        r.hp=r.maxHp;
        dashArts(r);
        EXPECT(closeEnough(r.shield,r.art(7)+(right()?.02f*r.art(0):0.f)));
        return r.shield;
    });
    for(int donor:{1,2,9}){
        compare(4,lower(4,donor),higher(4,donor),"wide_burst",[=]{
            auto& centre=targetAt(2);
            auto& remote=targetAt(4.9f);
            rays(donor,centre);
            const auto hp=remote.hp;
            cut();
            EXPECT(hp-remote.hp==(both()?r.art(4):0));
            return hp-remote.hp;
        });
    }
    compare(4,1,5,"tithe_after_embers",[]{
        auto& ember=targetAt(2);
        rays(1,ember);
        const float hp=r.hp;
        cut();
        EXPECT(closeEnough(r.hp-hp,both()?float(r.art(5)):0.f));
        return r.hp-hp;
    });
    compare(4,4,5,"tithe_after_burst",[]{
        auto& old=targetAt(2);auto& next=targetAt(4.9f);
        ignite(r,old,3);
        cut();
        EXPECT((next.burn>0)==left());
        r.p=old.p+V{1,0};
        const float hp=r.hp;
        cut();
        EXPECT(closeEnough(r.hp-hp,both()?float(r.art(5)):0.f));
        return r.hp-hp;
    });
    for(int donor:{2,9}){
        compare(4,lower(6,donor),higher(6,donor),"landing_burn",[=]{
            auto& e=targetAt(2);
            rays(donor,e);
            const float hp=e.hp;
            r.dashTime=Dt;r.fire=10;
            pilot(r,{});
            EXPECT(r.dashTime==0);
            EXPECT(hp-e.hp==(r.art(donor)?2:1)*r.art(6));
            return hp-e.hp;
        });
        compare(4,donor,11,"verdict_burn",[=]{
            auto& e=targetAt(2);
            if(donor==9)rays(donor,e);
            const float hp=e.hp;
            shift();
            EXPECT((e.burn>0)==left());
            EXPECT(hp-e.hp==(left()?2:1)*r.art(11));
            return hp-e.hp;
        });
    }
}

static void berserker(){
    for(int receiver:{10,11}){
        compare(5,2,receiver,receiver==10?"instant_extension":"instant_howl",[=]{
            auto& neighbour=targetAt(6);
            targetAt(4,0,1);
            shift();
            const auto before=r.skill.active;
            defeat(r);
            EXPECT((r.kills==1)==left());
            EXPECT(closeEnough(r.skill.active-before,both()&&receiver==10?.5f:0.f));
            EXPECT(injury(neighbour)==(both()&&receiver==11?r.art(11):0));
            return receiver==10?r.skill.active-before:injury(neighbour);
        });
    }
    compare(5,4,5,"back_heal",[]{
        targetAt(1);auto& victim=targetAt(-1);
        victim.hp=.4f*victim.maxHp;
        const auto hp=r.hp;
        cut();EXPECT(r.hp==hp);
        cut();
        EXPECT(closeEnough(r.hp-hp,both()?float(r.art(5)):0.f));
        return r.hp-hp;
    });
    for(int source:{4,9}){
        compare(5,source,10,"kill_extension",[=]{
            shift();
            const auto before=r.skill.active;
            if(source==4){
                targetAt(1);targetAt(-1,0,1);
                cut();cut();
            }else{
                targetAt(2,0,1);
                signatureCast(r,r.p);
                for(int i=0;i<6;++i)projectiles(r,Dt);
            }
            defeat(r);
            EXPECT((r.kills==1)==left());
            EXPECT(closeEnough(r.skill.active-before,both()?.5f:0.f));
            return r.skill.active-before;
        });
    }
    compare(5,10,11,"second_extension",[]{
        shift();const auto before=r.skill.active;
        auto& third=targetAt(6);
        targetAt(4,0,1);
        auto& victim=targetAt(1,0,1);
        bolt(victim);
        defeat(r);
        EXPECT(r.kills==1+int(right()));
        EXPECT(injury(third)==0);
        EXPECT(closeEnough(r.skill.active-before,left()?.5f*r.kills:0.f));
        return r.skill.active-before;
    });
}
