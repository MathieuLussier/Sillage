static void trainingCheck(){
    using namespace flight;
    Profile profile;
    assert(!canTrain(profile,1));
    profile.mastery[1]=80;
    assert(canTrain(profile,1)&&train(profile,1,1)&&!(profile.pilots&2)&&valid(profile));
    assert(!validTraining({1u<<NMeta,0,0})&&!validTraining({0,8,1})&&!validTraining({0,3,1}));
    assert(!validTraining({0,31,4})&&!validTraining({0,1,MaxTraining+1})&&!validTraining({0,64,4}));
    assert(validTraining({0,1,5})&&validTraining({0,1,MaxTraining}));
    static Team squad;
    for(int k=0;k<NPilots;++k){
        profile.mastery[k]=3000;profile.talents[k]=54; // health, cooldown and their two advanced nodes
        for(auto& n:profile.meta)n=1;
        const int ids[]={k,k,k,k};
        const auto all=training(profile,k);
        const Training kits[]={{},all,all,{}};
        squad.begin(420,ids,kits);
        start(t,profile,420,k);
        assert(squad.world.need==78&&squad.heroes[0].maxHp==t.maxHp-22&&squad.heroes[0].shield==0);
        assert(all.forgeCount()==NMeta&&all.learned()==4&&validTraining(all));
        for(int i:{2,0,1,3,0}){
            squad.select(i);
            const auto active=training(squad.world);
            assert(active.forge==kits[i].forge&&active.talents==kits[i].talents);
        }
        squad.tick(15);
        squad.view(1,r);
        assert(valid(r)&&r.maxHp==t.maxHp&&r.shield==12&&powerDelay(r)==powerDelay(t));
        assert(stride(r)==stride(t)&&critChance(r,false)==critChance(t,false)&&powerStats(r).damage==powerStats(t).damage);
        assert(r.frenzy>2.9f&&r.invuln>.95f&&squad.heroes[0].frenzy==0&&squad.heroes[0].invuln==0);
        assert(r.nZones==1&&r.zones[0].kind==Shrine); // two beacons, one extra shrine
        squad.world.zones[0].a=squad.world.p;
        squad.tick(15);
        assert(squad.world.shrines==1&&squad.world.coins==6&&squad.world.xp==0&&squad.world.rules.bank==0);
        squad.world.xp=squad.world.need;
        squad.tick(15);
        assert(squad.world.reward&&squad.world.level==2);
        for(int i=0;i<4;++i){
            squad.view(i,r);
            assert(valid(r)&&r.premium==(i==1||i==2));
            if(r.premium)for(int choice:r.choice)assert(choice>=55);
        }
        squad.resolve();
        squad.world.nEnemies=squad.world.waiting=0;
        squad.world.hp=10;
        for(auto& h:squad.heroes)h.hp=10;
        squad.tick(15);
        assert(squad.heroes[0].hp==14&&squad.heroes[1].hp==19&&squad.heroes[2].hp==19);
        squad.tick(9);squad.tick(15);
        squad.view(1,r);
        assert(r.talents==54&&training(r).forge==all.forge&&r.maxHp>=t.maxHp);
    }
    // A non-owner kills the elite and the boss. Two owners should each
    // receive their own heal but only one XP bonus enters the shared pool.
    const int ids[]={0,0,0,0};
    const Training aid{(1u<<14)|(1u<<17),0,0};
    const Training mixed[]={{},aid,aid,{}};
    squad.begin(33,ids,mixed);
    auto& world=squad.world;
    world.waveTime=1;world.waiting=1;world.spawn=10;world.hp=10;
    for(auto& h:squad.heroes)h.hp=10;
    world.nEnemies=1;
    world.enemies[0].elite=1;
    squad.attacker[0]=0;
    squad.tick(15);
    assert(std::abs(world.xp-7*.44f/1.93f)<.001f&&world.rules.bank==0&&world.eliteKills==1&&world.coins==1);
    world.nEnemies=1;world.enemies[0]=Enemy{};world.enemies[0].type=20;
    squad.tick(15);
    assert(!world.reward&&world.queued==1&&world.bosses==1&&world.coins==16);
    world.xp=world.need;squad.tick(15);
    assert(world.reward&&world.premium&&world.queued==0);
    assert(squad.heroes[0].hp==32&&squad.heroes[1].hp==100&&squad.heroes[2].hp==100&&squad.heroes[3].hp==10);
    assert(squad.scores[0].bosses==1&&squad.scores[1].heals==90&&squad.scores[2].heals==90);
    for(int i=0;i<4;++i){squad.view(i,r);assert(valid(r)&&r.premium);}
    std::cout<<"training elite shared payout, boss heal per owner, shared boss rarity"<<std::endl;
    std::cout<<"training 9 heroes, 20 forge flags, selection, shared shrine, XP on kills only, personal first rarity, rest and reconnect"<<std::endl;
}
#include "VaultTest.inl"
static void expeditionCheck(){
    vaultChecks();
    trainingCheck();
    using namespace flight;
    Collection bank;
    int tiers=0,designs=0;
    for(int i=1;i<=480;++i){
        auto item=treasure(74,i,2);
        tiers|=1<<grade(item);designs|=1<<(design(item)-1);
        int old=roll(bank.items[design(item)-1]);
        bool better=bank.collect(item);
        assert(better==(roll(item)>old)&&valid(bank.worn()));
        assert(!bank.collect(item));
    }
    assert(tiers==31&&designs==255);
    Arsenal forge;
    int coins=3000,items=0;
    for(int drop=1;drop<=500;++drop){
        int i=0;auto item=spoils(143,drop,2,i);items|=1<<i;
        forge.receive(i,item);assert(!forge.receive(i,item)&&forge.sound());
    }
    assert(items==(1<<18)-1);
    for(int i=0;i<18;++i){
        if(forge.worn[i/3]==1+i%3){assert(!forge.change(i,Salvage,coins));assert(forge.change(i,Wear,coins));}
        const auto drop=forge.vault[i];
        assert(forge.change(i,Salvage,coins));
        if(i<Houses){
            // Weapons have to drop. The merchant cannot supply them.
            int funds=coins;
            assert(!forge.change(i,Trade,coins)&&coins==funds);
            assert(forge.receive(i,drop)&&forge.sound());
            continue;
        }
        assert(forge.change(i,Trade,coins));
        assert(forge.change(i,Temper,coins)&&roll(forge.vault[i])==5&&forge.sound());
    }
    bank.rack=forge;
    assert(valid(bank.worn()));
    for(int k=0;k<9;++k)for(int branch=0;branch<=2;++branch){
        start(r,p,817,k);
        if(branch){
            r.waveTime=1;r.waiting=1;r.spawn=10;r.level=4;r.xp=r.need;step(r,{});
            assert(r.gift==Calling&&r.reward&&valid(r));
            choose(r,branch-1);assert(r.spec==branch&&!r.reward);
        }
        r.gear=bank.worn();r.invuln=40;r.need=50000;r.waveTime=1;r.waiting=1;r.spawn=10;
        r.nEnemies=1;r.enemies[0].p={1.6f,0};
        r.enemies[0].hp=r.enemies[0].maxHp=99999;
        r.enemies[0].uid=1;
        Input in;in.cast=true;in.hasTarget=true;in.target={1.6f,0};
        step(r,in);in.cast=false;
        for(int i=0;i<115;++i)step(r,in);
        if(!valid(r)||!r.powerDamage)std::cerr<<"class "<<k<<" valid "<<valid(r)<<" dmg "<<r.powerDamage<<std::endl;
        assert(valid(r)&&r.powerDamage>0);
        if(k==8)for(int i=0;i<5;++i)assert((r.skill.minions[i].life>0)==(i<3||branch==1));
        in.skill=true;
        step(r,in);step(r,in);
        assert(valid(r)&&r.skill.uses==1&&r.skill.cooldown>0);
        if(k==8)for(auto& pet:r.skill.minions)assert((pet.life>0)==(branch==1));
    }
    std::cout<<"18 specializations, 3/5 minions, 18 item variants, dismantle, merchant and temper"<<std::endl;
    static Team g;
    int slots[]={8,5,7,6};g.begin(83,slots);
    g.world.level=4;g.world.xp=g.world.need;
    g.tick(15);
    assert(g.world.reward&&g.world.gift==Calling);
    for(int i=0;i<4;++i){
        assert(g.options(i)==2&&!g.vote(i,g.turn,2));
        if(i<3)assert(g.vote(i,g.turn,i%2));
    }
    g.resolve();
    assert(g.automatic==8);
    for(int i=0;i<4;++i){
        g.view(i,r);assert(valid(r)&&r.spec>=1&&r.spec<=2);
        if(i<3)assert(r.spec==1+i%2);
    }
    g.tick(7);
    assert(!g.world.reward&&g.world.level==5);
    g.world.xp=g.world.need;g.tick(7);
    assert(g.world.reward&&g.world.gift==Normal&&g.world.level==6);
    g.resolve();g.tick(15);
    assert(g.heroes[0].spec==1&&g.heroes[1].spec==2&&g.heroes[2].spec==1&&g.heroes[3].spec);
    for(int k=0;k<9;++k){
        start(r,p,817,k);r.gear=bank.worn();
        for(int frame=0;frame<360;++frame){
            Input in;in.cast=frame==90;in.skill=frame==190;
            spar(r,{-1.7f,0},{-4,0},in);
        }
        assert(r.dealt>0&&r.seconds==6&&!r.kills&&!r.drops&&!r.coins&&!r.xp&&!r.reward&&r.skill.uses==1);
    }
    std::cout<<"individual specialization x4 with timeout and reconnect, nine dummy trials without rewards"<<std::endl;
    g.begin(83,slots);
    g.heroes[1].hp=0;g.heroes[1].dead=true;g.rescues[1].time=30;
    g.controls[0].revive=true;
    for(int i=0;i<60;++i)g.rescue(3);
    assert(g.heroes[1].dead&&g.rescues[1].progress>.95f);
    g.controls[0].revive=false;g.rescue(3);
    assert(g.rescues[1].progress==0);
    g.controls[0].revive=true;
    for(int i=0;i<121;++i)g.rescue(3);
    assert(!g.heroes[1].dead&&g.scores[0].rescues==1&&g.heroes[1].hp>0);
    g.heroes[2].dead=true;g.rescues[2].time=30;
    for(int i=0;i<1810;++i)g.rescue(4);
    assert(g.heroes[2].dead&&g.rescues[2].time==0);
    g.begin(513,slots);embark(g.world);g.deal();
    assert(g.vote(0,1,0)&&g.vote(1,1,1)&&g.vote(2,1,1)&&!g.vote(3,1,2));
    g.resolve();
    int right=0;
    for(int i=0;i<12000;++i){
        embark(g.world);
        g.deal();
        g.vote(0,g.turn,0);g.vote(1,g.turn,1);g.vote(2,g.turn,1);
        g.resolve();right+=g.world.route.trail[0]==2;
    }
    std::cout<<"weighted vote (2:1) "<<right<<"/12000"<<std::endl;
    assert(right>7750&&right<8250);
    g.begin(513,slots);embark(g.world);g.deal();g.vote(0,1,0);g.resolve();
    assert(g.world.route.trail[0]==1);
    g.world.wave=5;g.world.waveTime=0;g.world.need=99999;
    g.tick(3);
    auto& boss=g.world.enemies[0];
    assert(boss.type>=20);
    boss.hp=boss.maxHp*.6f;
    g.tick(3);
    assert(g.world.ritual.phase==1&&g.world.ritual.need==2);
    g.heroes[0].p=g.world.p=g.world.ritual.a;
    g.heroes[1].p=g.world.ritual.b;
    for(int i=0;i<81;++i)g.tick(3);
    assert(g.world.ritual.stun>0&&g.world.drops>0);
    for(int end=1;end<=3;++end){
        start(r,p,711,8);embark(r);
        int decisions=0;
        for(int i=0;i<60000&&!r.route.ending;++i){
            assert(valid(r));
            if(r.route.choosing){if(!r.vault.room)++decisions;takeRoad(r,end==3?r.wave%2:end-1);}
            if(r.reward)choose(r,0);
            r.hp=r.maxHp;
            Input in=autopilot(r);
            in.skill=true;
            step(r,in);
            // Skip reinforcement waits and destroy stragglers to reach each branch.
            r.spawn=0;
            for(int j=0;j<r.nEnemies;++j)if(r.enemies[j].type<20||r.ritual.phase==2)r.enemies[j].hp=0;
        }
        assert(valid(r)&&r.route.ending==end&&r.route.completed==10&&decisions==10);
    }
    // Run whole parties to the credits on real spawn schedules. Only restore
    // hero health, without touching the enemies, encounters or wave clocks.
    for(int size:{2,4}){
        g=Team{};
        g.begin(438+size,slots);
        embark(g.world);g.deal();
        const int mask=(1<<size)-1;
        int decisions=0;
        for(int i=0;i<108000&&!g.world.route.ending;++i){
            if(g.world.reward||g.world.route.choosing){
                decisions+=g.world.route.choosing&&!g.world.vault.room;
                for(int seat=0;seat<size;++seat){
                    assert(g.vote(seat,g.turn,(seat+decisions)%g.options(seat)));
                    assert(!g.vote(seat,g.turn,0));
                }
                g.resolve();
            }
            for(int seat=0;seat<size;++seat){
                g.view(seat,t);
                assert(valid(t)&&t.pilot==slots[seat]);
                g.controls[seat]=autopilot(t,seat);
                g.controls[seat].skill=(i%300==156);
                g.heroes[seat].hp=g.heroes[seat].maxHp;
            }
            g.world.hp=g.world.maxHp;
            g.tick(mask);
        }
        assert(decisions==10&&g.world.route.completed==10&&g.world.route.ending);
        for(int seat=0;seat<size;++seat){
            g.view(seat,t);
            assert(valid(t)&&t.route.ending==g.world.route.ending&&t.drops==g.world.drops);
            assert(t.skill.uses>0&&g.scores[seat].damage>0);
        }
        std::cout<<"full campaign party="<<size<<" chapters="<<decisions<<" time="<<g.world.seconds
                 <<" kills="<<g.world.kills<<" gear="<<g.world.drops<<std::endl;
    }
    std::cout<<"expedition 3 endings, 9 powers and techniques, summons, rescue, ritual, 8 designs / 5 tiers"<<std::endl;
}
