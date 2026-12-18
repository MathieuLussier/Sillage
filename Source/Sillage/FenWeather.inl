// Sectors share the same moving front. The sparse grid is anchored to
// world space. Every detail level gets the same wind direction and pulse.
if(amount<.018f||outdoors<.01f)return;
const int x0=FMath::FloorToInt(r.p.x/5),y0=FMath::FloorToInt(r.p.y/5);
const float coverage=(quality==0?.38f:1.f)*amount;
for(int i=x0-3;i<=x0+3;++i)for(int j=y0-5;j<=y0+5;++j){
    FRandomStream air(r.seed^(uint32(i)*0x953cbbdu)^(uint32(j)*0x914f61bu));
    const auto origin=FVector(5*i,5*j,0);
    const auto p=origin+FVector(5*air.FRand(),5*air.FRand(),0);
    const auto distance=(listener-p).SizeSquared();
    if(distance>23*23||inMarshHall(r.act,map,float(p.X),float(p.Y)))continue;
    const float phase=air.FRand()*UE_TWO_PI;
    const float turn=FMath::Sin(.64f*time+phase);
    const float crest=.53f+.47f*turn;
    const bool deep=!onTrail(r.act,{float(p.X),float(p.Y)},-.67f);
    const float z=deep?-.499f:.031f;
    const auto ground=p+up*z;
    if(deep){
        // Narrow strokes, not white circles. A little sky colour between
        // leaves makes water read even when post-processing is disabled.
        const auto hue=ink(moon>.23f?0xb69273:0x9b9e57);
        const float strength=(.41f+.39f*crest+.16f*rain)*coverage;
        for(int k=0;k<(quality?3:1);++k){
            const auto line=ground+FVector(.21*k+.21*turn,.23*k+.54*turn,.013*k);
            Show(Needle,line,FVector(.04,.17+.44*crest+.13*k,1),hue*strength,black,spin(5*turn));
        }
        if(quality&&rain>.07f){
            const float age=FMath::Frac(time*.92f+phase);
            Show(Edge,ground+up*.024,FVector(.48,.79,1)*age,hue*(rain*(1-age)));
        }
    }
    // Low banks of vapour hug the water. Keep the central combat area
    // clear. Pool insects in the sheltered cells rather than over weapons.
    const float pool=FMath::Sin(.72f*i+.33f*j)+FMath::Cos(.41f*i-.93f*j);
    if(deep&&pool>-.85f){
        const auto pale=ink(0xa9b580);
        const float density=(.12f+.10f*crest+.084f*mist)*coverage;
        const auto ribbon=ground+FVector(.69*turn,.84*FMath::Sin(time*.32f+j),.58+.17*crest);
        Show(Glimmer,ribbon,FVector(2.7,5.1,1),pale*density,black,spin(19+7*turn));
        if(quality&&distance<18*18)Show(Vapour,ribbon+up*.175,FVector(1.95,4.37,1),
            pale*(density*.84f),black,spin(21+14*turn));
    }
    if((deep||pool>.86f)&&distance>13&&distance<19*19&&phase<3.39f){
        const int count=quality>1?4:quality==1?2:1;
        for(int bug=0;bug<count;++bug){
            const float id=phase+bug*2.44f;
            const float f=time*(.94f+.09f*bug)+id;
            const float flash=.5f+.5f*FMath::Sin(2.31f*f+id);
            const float light=(.16f+.84f*flash*flash)*amount;
            const auto at=ground+FVector(.63*FMath::Sin(f)+.24*bug,.84*FMath::Cos(.67*f)+.38*bug,.61+.34*FMath::Sin(f*1.2));
            const auto spark=ink(bug%2?0xe2f66a:0xffc94e);
            Show(Bolt,at,FVector(.041,.038,.057)*(.49+.64*light),spark*(1.14f+1.7f*light));
            if(light>.17f)Show(Glimmer,at,.56+.47*light,spark*(.59f*light));
        }
    }
    if(mist>.01f||moon>.01f){
        const auto shade=ink(0xc0bf8b,mist)+ink(0xad748a,moon);
        const auto q=ground+FVector(.21*turn,2.94*turn,.42+.17*crest);
        const float strength=coverage*(deep?.22f:distance<25?.043f:.118f)*(.79f+.21f*turn);
        Show(Glimmer,q,FVector(3.43,7.29,1),shade*strength,black,spin(12));
    }
    if(sun>.01f&&air.FRand()>.67f){
        const auto q=ground+FVector(.28*turn,1.16*turn,0);
        const auto light=ink(0xffcc76,coverage*sun*(.084f+.092f*crest));
        Show(Glimmer,q,FVector(1.79,6.29,1),light,black,spin(35));
        if(quality>1)Show(Glimmer,q+FVector(1.7,-1.71,1.41),FVector(.53,7.31,1),
            light*.42f,black,FRotator(0,35,28));
    }
    if(rain>.012f){
        for(int k=0;k<(quality==0?2:quality==1?3:5);++k){
            const float age=FMath::Frac(time*air.FRandRange(1.42f,1.88f)+air.FRand());
            const float strength=rain*amount*FMath::Sin(UE_PI*age);
            if(strength<.07f)continue;
            auto drop=origin+FVector(5*air.FRand(),5*air.FRand(),0);
            const auto slant=FVector(.44,-1.44-storm*1.22,5.7);
            const auto top=drop+slant*(1-age);
            rib(top,top-slant*(.061+.029*storm),.028*strength,ink(0xa6d1e1,.67f+.28f*strength));
            if(quality&&k==0&&age>.76f)
                Show(Needle,ground+up*.01,FVector(.035,.18*strength,1),ink(0xa1c3ca,.49f));
        }
    }
}
