static void seedArmy(Enemy& e){
    for(int i=0;i<2;++i)bolt(e);
    EXPECT(!legionStatus(r).active);
    const float hp=e.hp;
    bolt(e);
    EXPECT(closeEnough(hp-e.hp,20));
    EXPECT(legionStatus(r).active==r.art(5));
}
static void sacrifice(){
    r.skill.minions[0]={r.p+V{7,0},r.dir,5,0};
    shift();EXPECT(!legionStatus(r).active);
    waitArts(41);EXPECT(!legionStatus(r).active&&!r.shield);
    waitArts(2);
    EXPECT(legionStatus(r).active==r.art(10));
}
static void necromancer(){
    for(int source:{5,10}){
        compare(8,0,source,"bone_pickup",[=]{
            if(source==5){
                auto& e=targetAt(6);seedArmy(e);r.p=e.p;
                waitArts(1);
            }else sacrifice();
            EXPECT(closeEnough(r.shield,float(r.art(0)*r.art(source))));
            return r.shield;
        });
        compare(8,2,source,"summon_shield",[=]{
            if(source==5)seedArmy(targetAt(6));else sacrifice();
            EXPECT(closeEnough(r.shield,float(r.art(2)*r.art(source))));
            return r.shield;
        });
    }
    compare(8,1,5,"distant_detonation",[]{
        auto& e=targetAt(6);
        seedArmy(e);
        const int countBones=legionStatus(r).bones;
        EXPECT(countBones==(both()?r.art(5):0));
        const float hp=e.hp;
        shiftArts(r,{});
        EXPECT(!legionStatus(r).bones);
        EXPECT(closeEnough(hp-e.hp,float(r.art(1)*countBones)));
        return hp-e.hp;
    });
    for(int source:{5,8,10}){
        compare(8,4,source,"sceptre_army",[=]{
            if(source==5)seedArmy(targetAt(6));
            if(source==10)sacrifice();
            if(source==8){
                beginPower(r,{});
                for(int n=0;n<60*skeletonBaseLife(r)+30;++n)technique(r,{});
                EXPECT(legionStatus(r).active==(right()?legion(r).size:0));
            }
            const int alive=legionStatus(r).active;
            auto& quarry=targetAt(2);
            bolt(quarry);
            EXPECT(closeEnough(injury(quarry),20.f*(1+.01f*r.art(4)*alive)));
            return injury(quarry);
        });
    }
    compare(8,5,11,"seed_tribute",[]{
        seedArmy(targetAt(5));
        shift();
        EXPECT(!legionStatus(r).active);
        EXPECT(r.shield==r.art(5)*r.art(11));
        return r.shield;
    });
}
