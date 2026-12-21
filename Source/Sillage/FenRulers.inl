// Act I. All tells live in the authoritative enemy or zone stream. Aim is
// sampled once. Neither a dash nor changing the nearest hero can bend a cast.
static void corridor(Run& r,V centre,V axis,float length,float radius,float delay,int type){
    zone(r,Beam,centre-axis*length,radius,delay,type,centre+axis*length);
}
static void wardenHex(Run& r,Enemy& witch){
    const V aim=r.p,dir=witch.dir;
    if(witch.action%2){
        // Repeat the curse across the player's previous line, leaving both
        // sides open. The latter two seals teach the Lich's funeral march.
        for(int j=0;j<3;++j)
            zone(r,Mine,aim+dir*(3.45f*j),1.95f,1.08f+.35f*j,11);
    }else{
        for(int sign:{-1,1})
            zone(r,Beam,witch.p,.66f,1.26f,11,witch.p+rot(dir,sign*.27f)*17);
        zone(r,Blast,aim,2.05f,1.86f,11);
    }
    witch.clock=2.62f;
}
// Calls have no loot and a finite budget. The battle ledger of
// site four is shared with reconnecting seats. Real skeletons emerge in
// three staggered ranks with a clear corridor on the hero's side.
static void graveLegion(Run& r,const Enemy& king,bool reinforce=false){
    auto& calls=r.act.beat[4];
    const bool surge=windingFen(r.act);
    // Reserve the second levy for the transition, even on a slow first half.
    // A bit of its own prevents the early attack cycle using the whole budget.
    const bool changed=(calls&16)!=0;
    const int spent=calls&15;
    if(spent>=(surge?6:2)||(!king.phase&&spent>0)||(!reinforce&&changed))return;
    const int seats=frontSeats(r,4);
    const int cap=(surge?34:28)+2*seats;
    const int quota=spent?(surge?12:8)+2*seats:cap;
    if(reinforce&&(!spent||!king.phase))return;
    int live=0;
    for(int i=0;i<r.nEnemies;++i)
        if(!r.enemies[i].type&&r.enemies[i].phase&&r.enemies[i].hp>0)++live;
    const V centre=land(r.act).sites[4].p;
    int spawned=0;
    for(int j=0;j<60&&live<cap&&spawned<quota&&r.nEnemies<MaxEnemies-6;++j){
        // Interleave three radii. The 58-degree opening is never occupied.
        const int rank=j%3;
        const float turn=.55f+(Tau-1.1f)*((j/3)*7%20+.25f*rank)/20.f;
        const V point=centre+rot(king.dir,turn)*(6.4f+rank*2.6f);
        if(nearMarch(r,point,2.55f)||!onTrail(r.act,point,.6f)||crossesWall(r.act,centre,point,.35f))continue;
        bool free=true;
        for(int i=0;i<r.nEnemies;++i)if(len2(point-r.enemies[i].p)<sq(1.08f)){free=false;break;}
        if(!free||!enlist(r,0,0,point))continue;
        auto& bone=r.enemies[r.nEnemies-1];
        bone.phase=1;bone.clock=.86f+.11f*rank;bone.age=0;
        const bool sentinel=surge&&king.phase&&spawned<1+(seats>=3);
        if(sentinel){bone.r=.92f;bone.clock=1.77f;}
        const float rankLife=surge?(king.phase?2.25f:1.52f):1.f;
        bone.hp=bone.maxHp*=sentinel?8.6f:rankLife*(king.phase?1.18f:.92f);
        ++live;++spawned;
    }
    if(spawned){calls=(spent+1)|(king.phase?16:0);emit(r,Alarm,centre,30.f);}
}
// Raised skeletons never belong to the objective. Keep the safe lane
// between two crescents and the original roster of the encounter intact.
static void wakeGuard(Run& r,const Enemy& king){
    if(wideFen(r.act)){graveLegion(r,king);return;}
    const int seats=frontSeats(r,4);
    int live=0;
    for(int i=0;i<r.nEnemies;++i)if(!r.enemies[i].type&&r.enemies[i].phase)++live;
    const int n=5+seats*2+(king.phase?3:0);
    const V centre=land(r.act).sites[4].p;
    for(int j=0;j<n&&live<10+seats*3&&r.nEnemies<MaxEnemies-6;++j){
        const V axis=rot(king.dir,(j%2?-1.f:1.f)*(.82f+.29f*(j/2)));
        const V point=centre+axis*(j%3?8.3f:11.8f);
        if(nearMarch(r,point,3.f)||!onTrail(r.act,point,.75f)||crossesWall(r.act,centre,point,.5f))continue;
        if(!enlist(r,0,0,point))break;
        auto& bone=r.enemies[r.nEnemies-1];
        bone.phase=1;bone.clock=.95f;bone.age=0;
        bone.hp=bone.maxHp*=.81f;
        ++live;
    }
}
static void funeralMarch(Run& r,Enemy& king){
    const V target=r.p,dir=king.dir,across=side(dir);
    const bool raised=king.phase!=0;
    const bool fallen=lichRage(king);
    const int beat=(king.action-1)%4;
    king.clock=raised?2.06f:2.34f;
    if(raised&&(beat==2||beat==0)&&windingFen(r.act))graveLegion(r,king,true);
    if(beat==2&&!wideFen(r.act))wakeGuard(r,king);
    switch(beat){
    case 0:
        // The first five seals follow the frozen direction of travel. The
        // final chorus runs back through them, in the opposite order.
        for(int j=0;j<5;++j){
            const V p=target+across*((j-2)*3.35f);
            zone(r,Mine,p,2.05f,1.03f+j*.23f,20);
            if(fallen)zone(r,Mine,p,1.84f,2.46f+(4-j)*.19f,20);
        }
        if(fallen)king.clock=3.35f;
        break;
    case 1:
        // Two rails leave a lane along the centre. In the second phase an
        // aftershock evicts anyone who remains in the lane after impact.
        for(int sign:{-1,1})corridor(r,target+across*(sign*3.65f),dir,14,1.03f,FuneralSides,20);
        if(raised)corridor(r,target,dir,14,1.16f,FuneralMiddle,20);
        else zone(r,Blast,target,2.1f,1.93f,20);
        break;
    case 2:{
        // Spread the raid, with one grave per distinct occupied location.
        // Overlapping players receive one warning, not four stacked blows.
        V marked[4]{};
        int n=0;
        for(int seat=0;seat<(group?4:1);++seat){
            if(group&&!(group->connected&(1<<seat)))continue;
            const auto& h=group&&seat!=group->current?group->heroes[seat]:r;
            if(h.dead||len2(h.p-land(r.act).sites[4].p)>sq(22.f))continue;
            bool separate=true;
            for(int j=0;j<n;++j)if(len2(h.p-marked[j])<sq(4.8f))separate=false;
            if(!separate)continue;
            marked[n++]=h.p;
            // The king leaves a wound in the ground. Walking straight out
            // takes ~0.3 s, then it stays unsafe through the next cast.
            zone(r,Drain,h.p,raised?2.27f:1.92f,3.3f,20);
            if(fallen)zone(r,Beam,king.p,.82f,1.46f,20,h.p);
        }
        if(raised)zone(r,Blast,king.p,3.25f,1.44f,20);
        break;
    }
    case 3:{
        // Break the crown on the player's side. The missing tooth is an
        // exit, even when the remaining teeth ignite in the final phase.
        const V centre=king.p;
        zone(r,Blast,centre,4.2f,1.58f,20);
        for(int j=1;j<7;++j)
            zone(r,Blast,centre+rot(dir,j*Tau/7)*6.8f,2.36f,1.85f+.13f*j,20);
        king.clock=fallen?2.7f:2.98f;
        break;
    }
    }
}
static void ratCourt(Run& r,Enemy& king,int beat){
    if(!beat){
        // The pack arrives at opposite flanks. A single spawn source stays
        // bounded even if all players retreat. The final pack guards the chest.
        const auto centre=land(r.act).sites[8].p;
        int live=0;
        for(int i=0;i<r.nEnemies;++i)
            if(r.enemies[i].type==6&&len2(r.enemies[i].p-centre)<sq(19))++live;
        const int teeth=2+frontSeats(r,8);
        for(int i=0;i<teeth&&live+i<teeth+2;++i){
            if(expedition(r.act)&&r.act.live[8]>=7+3*frontSeats(r,8))break;
            const V p=centre+rot(side(king.dir),Tau*i/teeth)*8.4f;
            if(nearMarch(r,p,2.5f))continue;
            if(enlist(r,8,6,p))emit(r,BoneBurst,p,1.1f);
        }
        zone(r,Blast,king.p,5.45f,1.62f,18);
        king.clock=1.85f;
    }else if(beat==1){
        // Cross into a spent lane. The first pair is well outside the hero.
        for(int j=-2;j<=2;++j)
            corridor(r,r.p+side(king.dir)*(3.65f*j),king.dir,12,.93f,1.12f+.43f*(2-std::abs(j)),18);
        king.clock=2.13f;
    }else{
        rush(king,.78f);
        zone(r,Mine,king.p,3.1f,1.5f,18);
        king.clock=1.32f;
    }
}
// Each keeper retains its signature (charge, howl or summons). The two
// crowns change the route through the following pattern. Positions are
// sampled once so switching targets cannot drag an active warning.
static bool fenCrown(Run& r,Enemy& e,int beat){
    if(e.breed<9||!wideFen(r.act))return false;
    const V p=e.p,d=e.dir,t=r.p,across=side(d);
    const bool thorn=e.breed==9;
    if(e.type==16){
        if(!beat){
            rush(e,.97f);
            if(thorn){
                // The first gate opens on the left, the next on the right.
                for(int j=0;j<2;++j){
                    const V hinge=p+d*(4.f+j*5.f);
                    const V branch=across*(j?6.3f:-6.3f);
                    zone(r,Beam,hinge,.86f,1.7f+.49f*j,16,hinge+branch);
                }
            }else{
                // A fan shatters out from both sides of the charge.
                for(int hand:{-1,1})for(int j=1;j<=2;++j)
                    zone(r,Beam,p,.58f,1.61f+.32f*j,16,p+rot(d,.37f*j*hand)*12.f);
            }
            e.clock=1.32f;
        }else if(beat==1){
            if(thorn){
                for(int n=-2;n<=2;++n)
                    zone(r,Mine,t+across*(3.2f*n),1.86f,1.18f+.23f*(n+2),16);
            }else{
                for(int n=0;n<3;++n)corridor(r,t,rot(d,n*Tau/6),6.f,.68f,1.13f+.43f*n,16);
            }
            e.clock=2.41f;
        }else return false;
        return true;
    }
    if(e.type==17){
        if(!beat)return false; // keep the original howl
        if(thorn){
            // A clover closes in two beats. Walk through a spent petal.
            for(int j=0;j<4;++j)
                zone(r,Blast,t+rot(d,Tau*j*.25f)*3.9f,2.27f,1.12f+.28f*(j%2),17);
            zone(r,Mine,t,2.31f,2.12f,17);
            if(beat==2)spread(r,p,7,5.5f,9,17,e.age);
        }else{
            // Diverging volleys move at two speeds. The slow second row
            // and a late echo share the original direction.
            salvo(r,e,5,8.4f,.37f);
            salvo(r,e,4,5.8f,.37f);
            zone(r,Beam,p,.76f,1.49f,17,p+d*14.f);
            if(beat==2)zone(r,Blast,t,2.29f,2.06f,17);
        }
        e.clock=2.53f;
        return true;
    }
    if(e.type==18){
        if(!beat)return false; // keep the original bounded pack
        if(thorn){
            // Empty burrows collapse in the direction of the rat king.
            // Crossing the first collapse leaves a safe pocket behind it.
            for(int j=0;j<5;++j)
                zone(r,Mine,t+d*((2-j)*2.92f)+across*(j%2?1.f:-1.f),2.02f,1.08f+.28f*j,18);
        }else{
            for(int hand:{-1,1}){
                const V axis=rot(d,.72f*hand);
                corridor(r,t,axis,9.4f,.75f,1.14f,18);
                corridor(r,t+side(axis)*(hand*3.85f),axis,9.4f,.87f,1.96f,18);
            }
        }
        if(beat==2)rush(e,1.03f);
        e.clock=beat==2?1.48f:2.46f;
        return true;
    }
    return false;
}
static void fenRuler(Run& r,Enemy& e){
    const bool hard=e.phase!=0;
    const int beat=(e.action-1)%(hard?3:2);
    const V p=e.p,d=e.dir,t=r.p;
    e.clock=hard?1.92f:2.28f;
    if(fenCrown(r,e,beat))return;
    switch(e.type){
    case 15:
        if(beat==0){
            // A crossed axe combo. The second cut is locked in at cast time.
            for(int hand:{-1,1})corridor(r,t,rot(d,hand*.70f),6.7f,.91f,hand<0?1.06f:1.69f,15);
            e.clock=1.91f;
        }else if(beat==1){
            zone(r,Blast,t,2.58f,1.14f,15);
            if(hard)zone(r,Blast,p,3.58f,1.75f,15);
            if(windingFen(r.act)){
                for(int hand:{-1,1})zone(r,Mine,t+side(d)*(hand*4.3f),1.86f,2.12f,15);
            }
        }else{rush(e,.78f);e.clock=1.15f;}
        break;
    case 16:
        if(beat==0){
            rush(e,.91f);
            for(int j=1;j<=4;++j)zone(r,Blast,p+d*(j*2.6f),1.56f,1.26f+.2f*j,16);
            e.clock=1.18f;
        }else if(beat==1){
            const V anchor=t+clip(r.velocity*.26f,1.75f);
            zone(r,Blast,anchor,2.68f,1.2f,16);
            for(int hand:{-1,1})zone(r,Blast,anchor+side(d)*(hand*4.3f),2.25f,1.94f,16);
        }else{
            for(int i=0;i<5;++i)zone(r,Mine,p+d*(i*2.8f),2.26f,1.25f+i*.29f,16);
            e.clock=2.8f;
        }
        break;
    case 17:
        if(!beat){
            // Escape away from the howl, or dodge through the gathering pull.
            emit(r,Alarm,p,e.r);
            zone(r,Vortex,p,wideFen(r.act)?11.2f:9.3f,2.1f,17);
            zone(r,Blast,p,wideFen(r.act)?4.9f:4.55f,2.02f,17);
            e.clock=2.48f;
        }else if(beat==1){
            spread(r,p,hard?13:10,6.15f,10,17,e.age);
            e.clock=1.73f;
        }else{
            for(int j=-1;j<=1;++j)zone(r,Mine,t+side(d)*(j*3.35f),1.95f,1.05f+.38f*(j+1),17);
        }
        break;
    case 18:ratCourt(r,e,beat);break;
    case 20:funeralMarch(r,e);break;
    }
}
