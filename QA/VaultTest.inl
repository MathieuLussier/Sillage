static void vaultChecks(){
    Profile bare;
    const int ids[]={4,8,1,6};
    static Team party;
    auto enter=[&](){
        start(r,bare,174,5);r.wave=2;r.path=1;
        embark(r);takeRoad(r,0);step(r,{});
        assert(r.vault.room==1&&valid(r));
    };
    enter();
    for(int room=1;room<=3;++room){
        assert(r.wave==2&&r.vault.room==room&&r.route.trail[1]==1);
        assert(waveSize(r)==r.waiting+r.nEnemies);
        if(room==3)assert(r.nEnemies&&r.enemies[0].type>=15);
        r.nEnemies=r.waiting=0;r.p=vaultChest(r);
        for(int tick=0;tick<110;++tick)step(r,{});
        assert(valid(r)&&r.vault.opened&&!r.vault.solved&&!r.drops);
        assert(r.vault.stake==room*(room+1)/2+room);
        r.p=vaultPad(vaultKey(r)^1);
        for(int tick=0;tick<75;++tick)step(r,{});
        assert(!r.vault.solved);
        r.p=vaultPad(vaultKey(r));
        for(int tick=0;tick<65;++tick)step(r,{});
        assert(r.vault.solved);
        r.p=vaultGate(r);
        for(int tick=0;tick<36;++tick)step(r,{});
        assert(valid(r));
        if(room<3){
            assert(r.route.choosing&&!r.drops);
            takeRoad(r,1);
            step(r,{});
        }
    }
    assert(!r.vault.room&&r.rest>0&&r.drops==10&&r.coins==57);
    takeRoad(r,0);assert(r.drops==10&&r.coins==57);
    enter();
    r.invuln=30;
    for(int i=0;i<225;++i)step(r,{});
    bool warned=false;
    for(int i=0;i<r.nZones;++i)warned|=r.zones[i].kind==Blast;
    assert(warned);
    t=r;t.vault.room=4;assert(!valid(t));
    t=r;t.vault.stake=100;assert(!valid(t));
    t=r;t.charm=-1;assert(!valid(t));
    // Each occupied plate counts once. Disconnecting a player reduces the requirement.
    for(int mask:{3,15}){
        party.begin(141,ids);auto& w=party.world;
        w.wave=2;embark(w);party.deal();
        assert(party.vote(0,party.turn,0));party.resolve();
        party.tick(mask);w.nEnemies=w.waiting=0;
        w.p=vaultPad(vaultKey(w));
        for(auto& h:party.heroes)h.p=w.p;
        for(int tick=0;tick<75;++tick)party.tick(mask);
        assert(w.vault.required==2&&w.vault.cleared&&!w.vault.solved);
        party.heroes[1].p=vaultPad(vaultKey(w)^3);
        for(int tick=0;tick<65;++tick)party.tick(mask==3?1:mask);
        assert(w.vault.solved&&w.vault.required==(mask==3?1:2));
        w.p=vaultGate(w);
        for(int tick=0;tick<40;++tick)party.tick(mask);
        assert(w.route.choosing&&w.vault.stake==1&&!w.drops);
        party.resolve();
        assert(!w.vault.room&&w.drops==1&&w.coins==6&&!w.route.choosing);
        party.resolve();assert(w.drops==1&&w.coins==6);
        for(int i=0;i<4;++i){party.view(i,t);assert(t.drops==1&&valid(t));}
    }
    for(int k=0;k<5;++k){
        start(r,bare,100+k,0);r.wave=5;r.biome=k;
        step(r,{});
        assert(r.vault.entrance>0&&r.nEnemies==1&&valid(r));
        for(int i=0;i<115;++i)step(r,{});
        auto& boss=r.enemies[0];assert(boss.type==20+k&&!r.vault.entrance);
        r.p=pillar(0);r.dashTime=.2f;boss.hp=boss.maxHp*.4f;
        step(r,{});
        assert(r.vault.awakened&&boss.r>2&&boss.mark>0&&r.vault.broken==1&&r.shield==8&&valid(r));
        step(r,{});assert(r.shield==8);
        boss.hp=0;step(r,{});
        assert(r.vault.earned==(1<<k)&&r.bosses==1);
    }
    for(int k:{0,1,2,3,5,6,7}){
        start(r,bare,44,k);r.waveTime=1;r.fire=4;r.nEnemies=1;r.nShots=1;
        auto& e=r.enemies[0];e.p={3,0};e.hp=e.maxHp=500;e.uid=2;
        // Isolate each legacy reaction. A target with all three elements
        // now triggers SteamBurst before any single-element bonus.
        if(k==1||k==5)e.chill=3;
        else if(k==2||k==3)e.mark=3;
        else e.burn=3;
        auto& missile=r.shots[0];missile.p=e.p;missile.dmg=20;missile.life=1;
        step(r,{});
        assert(r.vault.flare>0&&r.vault.combo==(k==1||k==5?1:k==2||k==3?2:k==6?5:3));
    }
    party.begin(12,ids);party.controls[1].cast=true;party.tick(3);
    party.controls[0].skill=true;party.tick(3);
    assert(party.heroes[1].blessed>7&&party.world.vault.combo==4);
    start(r,bare,33,3);t=r;
    r.charm=1;r.hp-=10;Input dodge;dodge.dash=true;step(r,dodge);assert(r.maxHp-r.hp==7);
    r.charm=3;assert(powerDelay(r)<powerDelay(t));
    r.charm=4;assert(stride(r)>stride(t));
    r.charm=5;assert(attackRate(r)>attackRate(t));
    std::cout<<"PASS 3 chambers, cache, traps, solo and team seals, extraction, 5 guardians, 5 combos and trophies\n";
}
