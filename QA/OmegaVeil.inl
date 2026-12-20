static void reap(){
    compare(7,0,1,"relay_mark",[]{
        auto& front=targetAt(1);
        targetAt(-3,0,1);
        cut();const float current=front.mark;
        defeat(r);
        EXPECT((r.kills==1)==left());
        EXPECT((front.mark>current)==both());
        return front.mark-current;
    });
    compare(7,0,4,"relay_bleed",[]{
        auto& front=targetAt(1);
        auto& rear=targetAt(-3);
        for(int n=0;n<4;++n)bolt(rear);
        rear.mark=1;rear.hp=1;
        cut();defeat(r);
        EXPECT((r.kills==1)==left());
        const int stacks=woundCount(r,front.uid);
        EXPECT(stacks==(right()?1:0)+(both()?2:0));
        return stacks;
    });
    compare(7,1,4,"second_handoff",[]{
        auto& last=targetAt(7);
        auto& next=targetAt(5);
        auto& body=targetAt(2);
        for(int n=0;n<5;++n)bolt(body);
        body.mark=2;
        body.hp=0;
        defeat(r);
        EXPECT(woundCount(r,next.uid)==(right()?2:0));
        EXPECT((next.mark>0)==left());
        next.hp=0;
        defeat(r);
        EXPECT(woundCount(r,last.uid)==int(both()));
        return woundCount(r,last.uid);
    });
    compare(7,1,5,"return_kill",[]{
        auto& next=targetAt(3);
        auto& body=targetAt(5,0,25);
        bolt(body,CoreShot|Returning);
        defeat(r);
        EXPECT((r.kills==1)==right());
        EXPECT((next.mark>0)==both());
        return next.mark;
    });
    compare(7,4,5,"prior_bleed",[]{
        auto& e=targetAt(1);
        bolt(e);bolt(e);
        EXPECT(woundCount(r,e.uid)==(left()?2:0));
        const float hp=e.hp;
        bolt(e,CoreShot|Returning);
        EXPECT(closeEnough(hp-e.hp,20.f+(left()?2:1)*r.art(5)));
        return hp-e.hp;
    });
    compare(7,2,6,"harvest_dash",[]{
        auto& e=targetAt(2);dashArts(r);
        EXPECT((e.mark>0)==right());
        const float hp=r.hp;
        shift();
        EXPECT(closeEnough(r.hp-hp,both()?float(r.art(2)):0.f));
        return r.hp-hp;
    });
    // Spectral Scythe can arm a later Judgment without external
    // cooldown reductions only at rank three. Let the whole clock run.
    compare(7,2,11,"next_judgment",[]{
        shift();
        EXPECT(r.skill.cooldown==9);
        auto& e=targetAt(3);
        bool marked=false;
        for(int tick=1;tick<=545;++tick){
            advanceArts(r);tickEffect(e.mark);
            if(tick==330)bolt(e); // At 5.5 seconds the last rank is still open.
            if(r.skill.cooldown<=Dt)marked=e.mark>0;
            const float before=r.hp;
            shift();
            if(r.skill.uses==2){
                EXPECT(tick>=539&&tick<=542);
                EXPECT(marked==(right()&&rightRank==3));
                EXPECT(closeEnough(r.hp-before,marked?float(r.art(2)):0.f));
                return r.hp-before;
            }
        }
        failure(__LINE__,"Judgment did not return");
        return -1.f;
    },false);
    for(int source:{3,6}){
        compare(7,source,7,"marked_ink",[]{
            auto& e=targetAt(2);
            dashArts(r);
            EXPECT((e.mark>0)==left());
            EXPECT(injury(e)==r.art(7)*(left()?3:1));
            return injury(e);
        });
    }
    for(int source:{1,6,11}){
        compare(7,lower(9,source),higher(9,source),"draw_to_centre",[=]{
            auto& e=targetAt(2);
            if(source==1){
                targetAt(3,0,1);
                r.enemies[1].hp=0;defeat(r);
            }
            if(source==6)dashArts(r);
            if(source==11){shift();bolt(e);}
            EXPECT((e.mark>0)==(r.art(source)>0));
            const float before=e.hp;
            e.vel={};
            signatureCast(r,r.p);
            EXPECT((e.vel.x<0)==both());
            EXPECT(closeEnough(before-e.hp,both()?MarkMultiplier*r.art(9):0.f));
            return before-e.hp;
        });
    }
}

// A discarding draft priority is not a ban. This optional hybrid gets
// the second Judgment back during a Mark even at the lowest two ranks.
// Run actual Dodge inputs through pilot() with the same position and
// cooldown, then remove the boots or one of the three Dodges.
static void judgmentWindow(){
    hero=7;first=2;second=11;
    int total=0,heals=0;
    for(leftRank=1;leftRank<=3;++leftRank)for(rightRank=1;rightRank<=3;++rightRank)
    for(int slot=0;slot<4;++slot)for(int boots=0;boots<2;++boots)for(int steps=2;steps<=3;++steps){
        prepare(slot);
        if(boots)r.gear.pieces[3]=makePiece(6,4);
        r.fire=10;
        shift();
        auto& e=targetAt(6.3f,1.5f);
        int activations=0;
        for(int tick=1;tick<=545&&r.skill.uses==1;++tick){
            ++r.tick;
            tickEffect(e.mark);
            Input command{};
            command.skill=true;
            command.aim=tick==104?V{-1,0}:V{1,0};
            command.dash=tick==6||tick==104||(steps==3&&tick==202);
            if(tick==102)bolt(e);
            const float hp=r.hp;
            pilot(r,command);
            if(command.dash){
                EXPECT(r.dashTime>0);
                ++activations;
            }
            if(r.skill.uses==2){
                const int exact=540-boots*72*steps;
                EXPECT(tick>=exact-1&&tick<=exact+2);
                const bool inTime=boots&&steps==3;
                EXPECT((e.mark>0)==(inTime&&right()));
                EXPECT(closeEnough(r.hp-hp,inTime&&both()?float(r.art(2)):0.f));
                heals+=r.hp>hp;
            }
        }
        EXPECT(r.skill.uses==2&&activations==steps);
        ++total;
    }
    EXPECT(heals==9&&total==144);
    std::printf("HYBRID Ice_crossing %d setups %d heals\n",total,heals);
}
