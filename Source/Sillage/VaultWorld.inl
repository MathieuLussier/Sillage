// Moving elements share the same simulation counters as the objectives and the attacks.
void FWindStage::Depths(const flight::Run& r,float effects){
    const auto& v=r.vault;
    const int palette[]={0x72efab,0xff985c,0xd198ff,0x70ddff,0xff5669};
    const C hue=ink(palette[r.biome],1.65f);
    if(v.flare>0){
        float k=1.65f-v.flare;
        if(k<.55f){
            Show(Ring,pt(v.flashAt,.22f),.4+k*4,ice*(1-k));
            for(int j=0;j<7&&effects>.12f;++j)
                Show(Gem,pt(v.flashAt,.18f+k*3)+radial(j*.8976f,1+k),.76,hue);
        }
    }
    if(!v.room){
        if(!flight::guardianFloor(r))return;
        const C stone=ink(palette[r.biome],.47f)+silk*.44f;
        Show(Dais,{},1,stone);
        for(int i=0;i<16;++i){
            const float a=i*UE_PI*.125f;
            FVector p=radial(a,21.65f);
            if(i%2==0){
                int scene[]={Elder,Standard,Grave,Crystal,Spire};
                Show(scene[r.biome],p,1.16,stone,hue*.037f,spin(i*22.5f));
            }else Show(Brazier,p,1.1,silk,hue*.08f);
        }
        for(int j=0;j<4;++j){
            auto spot=flight::pillar(j);
            if(v.broken&(1<<j)){Show(Ruin,pt(spot),1,stone);continue;}
            Show(Obelisk,pt(spot),1,stone+silk*.23f);
            Show(Ring,pt(spot,.065f),1.29,hue);
            Show(Arc,pt(spot,1.94f+.35f*FMath::Sin(time*3)),1,hue,black,spin(time*80));
        }
        if(v.awakened){
            Show(Ring,FVector(0,0,.045),19.7,red);
            for(int j=0;j<6;++j)Show(Arc,FVector(0,0,.035),15.4+j*.46,red*.42f,black,spin(time*11+60*j));
        }
        return;
    }
    const C dye[]={silk,ink(0xbddfff),ink(0xe8bcff),ink(0xffb487)};
    Show(Underhall,{},1,dye[v.room]);
    const V gate=flight::vaultGate(r),chest=flight::vaultChest(r);
    Show(Archway,pt(gate)+FVector(1.58,0,0),1,silk);
    if(!v.solved)for(int j=-2;j<=2;++j)Show(Needle,pt(gate)+FVector(1.47,.41*j,1.41),FVector(.19,.14,3.),ink(0x936442));
    else{
        Show(Ring,pt(gate,.1f),1.82,ice);
        Show(Seal,pt(gate,.115f),1.6,ice,black,spin(time*35));
        Show(Arc,pt(gate,1.22f)+FVector(1.52,0,.14),1.18,ice,black,FRotator(90,0,70*time));
        for(int j=0;j<14;++j){
            float h=FMath::Fmod(j*.67f+time*1.13f,2.7f);
            Show(Gem,pt(gate,h)+FVector(1.26,.95*FMath::Sin(12*j+time),0),.36,ice);
        }
    }
    // A glint is visible at range. The reliquary materializes on approach.
    float d2=FMath::Square(r.p.x-chest.x)+FMath::Square(r.p.y-chest.y);
    if(!v.opened){
        Show(Gem,pt(chest,.45f+.24f*FMath::Sin(time*2)),1.36,gold);
        Show(Arc,pt(chest,.07f),.66,gold,black,spin(60*time));
        if(d2<25||v.search>0){
            Show(Coffer,pt(chest),1.2,silk);
            Show(Ring,pt(chest,.06f),1.88,gold);
        }
    }else Show(Ruin,pt(chest),.53,ink(0xe6af79));
    for(int i=0;i<3&&!v.cleared;++i){
        auto pin=flight::vaultTrap(r,i);
        Show(Disc,pt(pin,.003f),1.73,ink(0x262333));
        const C rim=ink(v.trap<.65f?0xff9151:0xbfa082);
        Show(Ring,pt(pin,.038f),1.68,rim);
        Show(Arc,pt(pin,.041f),1.47,rim,black,spin(i*15));
        for(int bar=-3;bar<=3;++bar){
            float a=.4f*bar,end=FMath::Sqrt(1.87f-a*a);
            Line({pin.x-end,pin.y+a},{pin.x+end,pin.y+a},.102f,.04f,ink(0x8b7781));
        }
        for(int sign:{-1,1})Line({pin.x+.55f*sign,pin.y-1.28f},{pin.x+.55f*sign,pin.y+1.28f},.12f,.045f,rim);
        if(!v.cleared&&r.waveTime>3.6f){
            float since=5.2f-.56f*v.room-v.trap-1.35f;
            if(since>=0&&since<.62f)
                Show(Spikes,pt(pin),FVector(1,1,1.65*FMath::Sin(since*UE_PI/.62f)),silk);
        }
    }
    // Frame the descent outside the playable walls, leaving silhouettes readable on low quality.
    for(int side:{-1,1})for(int j=-1;j<=1;++j){
        const FVector pos(j*6.4,side*12.2,0);
        Show(v.room==1?Grave:v.room==2?Crystal:Spire,pos,1.38,ink(0x9987bb),dye[v.room]*.055f,spin(j*45));
        Show(Brazier,pos+FVector(2.2,0,0),1,silk);
    }
    if(v.cleared){
        auto glyph=[&](V p,int sides,C color){
            for(int i=0;i<sides;++i){
                float a=i*UE_TWO_PI/sides,b=(i+1)*UE_TWO_PI/sides;
                Line({p.x+FMath::Cos(a),p.y+FMath::Sin(a)},{p.x+FMath::Cos(b),p.y+FMath::Sin(b)},.124f,.091f,color);
            }
            Show(Gem,pt(p,.22f),1.4,color);
        };
        int key=3+(flight::vaultKey(r)&1);
        Show(Disc,pt({},.052f),1.87,ink(0x15152a));
        Show(Arc,pt({},.094f),1.59,gold,black,spin(time*32));
        glyph({},key,gold);
        for(int i=0;i<4;++i){
            V pad=flight::vaultPad(i);
            bool match=flight::vaultMatch(r,i),on=(v.occupied&(1<<i))!=0;
            C color=on?(match?ice:red):match&&(v.solved||v.quiet>9)?gold:ink(0xb8d0ff);
            Show(Disc,pt(pad,.024f),1.65,ink(0x1c253e));
            Show(Ring,pt(pad,.069f),1.65,color);
            glyph(pad,match?key:7-key,color);
            if(on&&match)Show(Arc,pt(pad,.126f),1.3,ice,black,spin(time*65));
            if(v.solved&&match)Line(pad,gate,.064f,.032f,ice*.7f);
        }
    }
}
