// Village floor, buildings and modular fittings use the same instanced material as the arena.
void FWindStage::Village(const sail::UI& ui,float dt,float aspect){
    const auto& c=ui.lobby;
    const bool room=ui.page==sail::Page::Lobby;
    const int local=room?c.seat:0;
    const auto& me=c.walkers[local];
    float distance=21.f;
    float height=15.6f*FMath::Max(1.f,1.7f/aspect);
    Pitch=FRotator(-43,0,0);
    FVector focal(me.p.x*.58,me.p.y*.58,.72);
    if(ui.practice){
        // See both silhouettes side by side, regardless of the approach path.
        const auto straw=haven::sites[haven::Dummy];
        height=8.4f*FMath::Max(1.f,1.7f/aspect);
        distance=11.f;
        Pitch=FRotator(-35,FMath::RadiansToDegrees(FMath::Atan2(straw.y-me.p.y,straw.x-me.p.x))-90.f,0);
        focal=FVector((me.p.x+straw.x)*.5,(me.p.y+straw.y)*.5,.28);
    }
    Fov=FMath::RadiansToDegrees(2.f*FMath::Atan(height*aspect*.5f/distance));
    Camera=(focal-Pitch.Vector()*distance)*100;
    quality=ui.quality;
    BuildDecor=LastBiome!=-3||LastSeed!=ui.collection.rack.buildings;
    LastBiome=-3;LastSeed=ui.collection.rack.buildings;
    Show(Haven,{},1,silk);
    for(int i=0;i<3;++i)Show(Smithy+i,pt(haven::sites[i]),1,silk);
    Show(Bazaar,pt(haven::sites[haven::Vendor]),1,silk);
    Show(WarTable,pt(haven::sites[haven::Map]),1,silk);
    // A small orrery above the war table remembers this profile's victories.
    if(ui.collection.endings&0x3eu){
        const auto heart=pt(haven::sites[haven::Map],1.72f);
        const int hues[]={0xffc359,0xba90ff,0x84d6ff,0x5effd3,0xff626c};
        Show(Ring,heart,.92,gold*.8f);
        for(int i=0;i<5;++i)if(ui.collection.endings&(2u<<i)){
            auto hue=ink(hues[i],1.72f);
            auto gem=heart+radial(i*1.25663706f+time*.45f,.92f);
            gem.Z+=.09*FMath::Sin(time*2+i);
            Show(Bolt,gem,FVector(.118,.118,.244),hue,black,spin(time*90));
        }
    }
    Show(Straw,pt(haven::sites[haven::Dummy]),1,silk,ui.practice&&ui.practice->enemies[0].flash>0?red*.45f:black);
    if(BuildDecor){
        FRandomStream r(417);
        for(int sign:{-1,1}){
            for(int j=0;j<23;++j){
                FVector tree(-10+j*1.3,sign*r.FRandRange(12.2f,15.8f),-.2);
                Show(j%4?Pine:Elder,tree,r.FRandRange(.86f,1.65f),ink(0x588f93),black,spin(r.FRandRange(0,360)));
            }
            for(float x:{-4.7f,2.9f})Show(Brazier,{x,sign*5.1,0},.87,silk);
            for(float x:{-6.8f,3.5f})Show(Standard,{x,sign*9.65,0},.95,silk);
            for(int j=0;j<6;++j)Show(Rampart,{10.6,sign*(1.1+j*2.35),-.15},.92,ink(0x978999));
            for(int j=0;j<9;++j)Show(Pine,{r.FRandRange(10,14),sign*1.8*j,-.12},r.FRandRange(1.f,2.1f),ink(0x568d99));
            for(int j=0;j<12;++j)Show(Moss,{r.FRandRange(-6,4),sign*r.FRandRange(9.55,10.86),0},r.FRandRange(.55,.97),ink(0x9abb82));
        }
        Show(Brazier,{-.8,-6.9,0},1.45,silk);
        Show(Standard,{-.8,-8.4,0},1.22,silk);
        if(LastSeed&1)Show(Spire,{-.6,-10.05,0},1.08,silk);
        if(LastSeed&2)Show(Keep,{13.5,0,-.8},1.34,silk);
    }
    if(LastSeed&1)Show(Outfit,{-.6,-10.15,0},.75,ink(0xa2afdf),black,spin(-90));
    if(LastSeed&2)Show(Hall,{3,10.45,0},.64,ink(0xe6b775),black,spin(90));
    for(int i=0;i<haven::Total;++i){
        const bool near=i==haven::nearby(me.p);
        const auto h=pt(haven::sites[i],.038f);
        Show(Ring,h,near?1.42:1.23,near?ice:gold*.74f);
        if(near)Show(Arc,h,1.57,ice,black,spin(40*time));
    }
    for(int k=0;k<(quality==0?4:30);++k){
        const float a=k*2.398f,h=FMath::Fmod(time*1.26f+k*.75f,3.f);
        const auto origin=k%2?FVector(-.8,-6.9,1.14):FVector(6.5,-8,5.8);
        Show(Bolt,origin+FVector(0,0,h)+radial(a+h*.5,.17+h*.15),FVector(.025,.025,.076),gold*(3-h));
    }
    for(int i=0;i<4;++i)if((room?c.mask:1)&(1<<i)){
        const auto& walker=c.walkers[i];
        sail::Avatar actor=i==local?sail::Avatar{}:c.party[i].pose;
        actor.p=walker.p;actor.velocity=walker.v;actor.dir=walker.dir;actor.hp=actor.max=100;
        actor.pilot=i==local?(c.resume?c.savedPilot:c.pilot):c.party[i].pilot;
        actor.gear=i==local?(c.resume?c.savedGear:ui.collection.rack.kit(c.pilot)):c.party[i].pose.gear;
        if(i==local&&ui.practice){
            const auto& target=*ui.practice;
            actor=sail::Avatar::read(target,walker.practice.swings,target.casts);
            auto inCamp=[&](flight::V point){
                return flight::V{walker.p.x+(point.x-target.p.x),walker.p.y+(point.y-target.p.y)};
            };
            actor.p=walker.p;
            actor.focus=inCamp(actor.focus);
            for(auto& pet:actor.skill.minions)if(pet.life>0)pet.p=inCamp(pet.p);
            for(int k=0;k<target.nShots;++k)Show(Bolt,pt(inCamp(target.shots[k].p),.8f),.16,gold);
        }
        const bool newCut=actor.pilot==7&&party[i].balance.hero==7&&actor.skill.uses>party[i].shifts;
        Animate(actor,party[i],dt,quality?.75f:.32f,i!=local);
        // Practice has no combat wave queue. Its caster stands at the dummy station.
        auto& cut=party[i].balance.practiceCut;
        if(i==local&&ui.practice&&actor.pilot==7){
            if(newCut)cut=0;
            if(cut<42.f){
                ReaperScythes(pt(actor.p,.085f),flight::shiftRadius(*ui.practice),cut,true,quality?.75f:.32f);
                cut+=dt*60.f;
            }
        }else cut=42.f;
    }
    streaks.Reset();
    for(int m=0;m<Count;++m)if(m<Court||m>Sky||BuildDecor)batch[m].Flush();
}
