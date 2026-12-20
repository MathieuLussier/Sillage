// A crystal can chill the victim of a later shard, not the shard that
// created it. Test the neighbour so that no direct Chill is inherited.
static void primeIce(int source,Enemy& victim){
    if(source==0||source==11){
        if(source==11)signatureShift(r,r.dir);
        auto& firstHit=targetAt(2,2);
        bolt(firstHit);
        if(source==0){
            EXPECT(!victim.chill);waitArts(61);
        }
    }
    if(source==7)dashArts(r);
    if(source==10){
        signatureShift(r,r.dir);
        EXPECT(r.nShots==r.art(10));
        for(int i=0;i<6;++i)projectiles(r,Dt);
    }
    EXPECT((victim.chill>0)==(r.art(source)>0));
}

static void oracle(){
    for(int donor:{0,1,3,7}){
        compare(6,lower(2,donor),higher(2,donor),"chilled_targets",[=]{
            auto& e=targetAt(2);
            if(donor==0)castArts(r,r.p,e.p);
            if(donor==3||donor==7)dashArts(r);
            if(donor!=7)EXPECT(!e.chill);
            const float before=r.shield;
            shift();
            const bool cold=r.art(donor)>0;
            EXPECT((e.chill>0)==cold);
            const float extra=r.shield-before;
            EXPECT(extra==(cold?techniqueStats(r).shield+r.art(2):0.f));
            return extra;
        });
    }
    for(int donor:{7,10,11}){
        compare(6,4,donor,"frost_damage",[=]{
            auto& e=targetAt(2);
            primeIce(donor,e);
            const float before=e.hp;
            bolt(e);
            EXPECT(closeEnough(before-e.hp,20*(1+(right()?.01f*r.art(4):0.f))));
            return before-e.hp;
        });
    }
    for(int donor:{0,10,11}){
        compare(6,lower(5,donor),higher(5,donor),"ice_forks",[=]{
            auto& e=targetAt(2);
            primeIce(donor,e);
            const int prior=r.nShots;
            bolt(e);
            EXPECT(r.nShots-prior==(both()?r.art(5):0));
            return r.nShots-prior;
        });
    }
}
