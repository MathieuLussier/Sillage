// Local accents only. A front is tied to the replicated expedition clock,
// while a reed, a frog and a footprint never write back to gameplay.
void FWindStage::ApplyFenSky(FPostProcessSettings& settings)const{
    settings.bOverride_ColorGain=true;
    settings.ColorGain=skyGain;
}

void FWindStage::LivingFen(const flight::Run& r,float dt,float effects){
    using namespace flight;
    const auto& map=land(r.act);
    const FVector up=FVector::UpVector;
    const auto here=sampleMarsh(map,r.p.x,r.p.y);
    const int biome=sectorOf(here.site);
    const int weather=fenWeather(r);
    const int last=fenWeather(r.seed,FMath::Max(0,r.seconds-FrontSeconds));
    const float transition=FMath::SmoothStep(0.f,7.f,float(r.seconds%FrontSeconds)+r.tick*Dt);
    const bool jumped=(listener-lastPrint).SizeSquared()>100.;
    const bool roof=inMarshHall(r.act,map,r.p.x,r.p.y);
    if(jumped)outdoors=roof?0.f:1.f;
    else outdoors=FMath::FInterpConstantTo(outdoors,roof?0.f:1.f,dt,.71f);
    auto weight=[&](int kind){
        return outdoors*((last==kind?1-transition:0)+(weather==kind?transition:0));
    };
    const float storm=weight(Tempest),rain=weight(Drizzle)*.47f+storm;
    const float mist=weight(Veil),moon=weight(RedMoon),sun=weight(Gloaming);
    const float rumbling=fenThunder(r)*storm*effects;
    const float gusting=.42f+.48f*rain+.26f*FMath::Sin(.9f*time)+.13f*FMath::Sin(.36f*time);
    const float amount=FMath::Clamp(effects*(quality==0?3.f:quality==1?1.46f:1.f),0.f,1.f);
    const float breeze=amount*(1+rain*1.4f);
    // Never lower exposure for a storm. Keep dark silhouettes, weak hits and
    // the colour of hostile telegraphs readable through every transition.
    skyGain=FVector4(1+.072*sun-.082*rain+.11*moon+.049*rumbling,
                     1+.042*mist-.071*moon-.014*rain+.085*rumbling,
                     1+.083*rain+.052*mist+.03*moon-.04*sun+.114*rumbling,1);
    // Wash each landmark towards its own sky, fading along the paths. Keep
    // a neutral strip between landmarks so the nearest-site switch is invisible.
    constexpr float skies[RegionCount][3]={{-.01f,.04f,.08f},{0,.084f,-.02f},{.08f,.02f,-.04f},
        {.10f,.04f,-.026f},{.064f,-.013f,.12f},{.13f,-.036f,-.028f}};
    const auto focal=pt(map.sites[FMath::Clamp(int(here.site),0,SiteCount-1)].p);
    const float gradient=1-FMath::SmoothStep(7.f,27.f,float((pt(r.p)-focal).Size()));
    const int localSky=terrainStudy(r);
    for(int ch=0;ch<3;++ch){
        if(localSky>=3)skyGain[ch]+=DistrictLight[localSky].gain[ch]+.29*skies[biome][ch]*gradient;
        else skyGain[ch]+=skies[biome][ch]*gradient;
    }
    auto rib=[&](FVector a,FVector b,double width,C hue){
        const auto d=b-a;
        if(d.SizeSquared()>.0001)Show(Bolt,(a+b)*.5,FVector(width,width,d.Size()*.56),
            hue,black,FRotationMatrix::MakeFromZ(d).Rotator());
    };

    // Budget the strongest impulses. Event age is advanced later in Combat,
    // so ingest each visible hit on its first active frame only.
    if(jumped){wetPrints.Reset();lastPrint=listener;}
    const int limit=quality==0?7:quality==1?15:26;
    if(dt>0&&amount>.03f){
        for(const auto& part:streaks){
            if(part.t!=0)continue;
            const auto& fx=part.fx;
            if(fx.kind!=FrostBreak&&fx.kind!=Detonate&&fx.kind!=SteamBurst&&fx.kind!=SoulFire&&
               fx.kind!=Chain&&fx.kind!=BoneBurst&&fx.kind!=EmberPulse&&fx.kind!=PowerWave&&
               fx.kind!=Major&&fx.kind!=Kill&&fx.kind!=Dash)continue;
            const auto xy=pt(fx.kind==Chain?fx.b:fx.p);
            if((xy-listener).SizeSquared()>23*23)continue;
            if(wetPrints.Num()>=limit){
                if(fx.kind==Kill)continue;
                wetPrints.RemoveAt(0,1,EAllowShrinking::No);
            }
            wetPrints.Add({xy,0,fx.kind});
        }
        const auto travel=listener-lastPrint;
        if(travel.SizeSquared()>.63*.63){
            if(wetPrints.Num()<limit&&travel.SizeSquared()<4.&&quality&&
                (rain>.1f||here.shore<2.9f||biome==Peat)){
                const auto across=FVector(-travel.Y,travel.X,0).GetSafeNormal();
                wetPrints.Add({listener+across*(leftFoot?.17:-.17),0,-1});
                leftFoot=!leftFoot;
            }
            lastPrint=listener;
        }
    }
    for(int j=wetPrints.Num()-1;j>=0;--j){
        auto& mark=wetPrints[j];
        mark.life+=dt;
        const float t=mark.life;
        const int kind=mark.kind;
        const bool shoe=kind<0,fire=kind==Detonate||kind==SoulFire||kind==EmberPulse;
        const bool cold=kind==FrostBreak||kind==SteamBurst,shock=kind==Chain;
        const float span=shoe?.84f:cold||fire?2.52f:shock?1.2f:.61f;
        if(t>=span){wetPrints.RemoveAtSwap(j,1,EAllowShrinking::No);continue;}
        const float decay=(1-t/span)*amount;
        const auto p=mark.p+up*.008;
        if(shoe){
            Show(Disc,p,FVector(.183,.091,1)*decay,ink(0x292a36));
            if(rain>.08f)Show(Edge,p+up*.002,FVector(.31,.23,1)*(.26+t),ink(0x6c8e97,decay));
            continue;
        }
        const auto hue=ink(kind==SoulFire?0x68d49c:fire?0xff9541:cold?0x93dcef:shock?0x77e0ee:0xd2aa70);
        if(fire||cold||shock){
            Show(Glimmer,p,FVector(1.74,1.56,1),hue*(.38f*decay));
            for(int k=0;k<(quality?6:3);++k){
                const float angle=k*2.38f+mark.p.X*.13f;
                const auto chip=p+radial(angle,decay*(.39f+.09f*k));
                Show(Needle,chip,FVector(.54,.057,1)*decay,hue*(.61f*decay),
                    black,spin(angle*57.3f+(k%2?15:-16)));
            }
        }
        if(t<.52f&&quality){
            for(int k=0;k<4;++k){
                const float angle=k*4.65f+.24f*mark.p.Y;
                const auto leaf=p+radial(angle,t*(1.72f+.45f*k))+up*(t*(.52-t)*6.8);
                Show(Needle,leaf,FVector(.14,.054,1)*decay,fire||cold?hue:ink(0x9d904e),
                    black,FRotator(540*t,angle*57.3f,56));
            }
        }
    }

    // Cell anchors are fixed once in Wetlands. Only update nearby motion.
    for(auto& detail:bankLife){
        const auto p=detail.p;
        const auto d=p-listener;
        const auto d2=d.SizeSquared();
        if(d2>33*33){detail.startled=-1;continue;}
        const float yaw=detail.yaw,s=detail.scale;
        const float theta=.68f*p.X+.48f*p.Y;
        const float wind=FMath::Sin(2.37f*time+theta)+.31f*FMath::Sin(4.1f*time-.79f*theta);
        const float wave=FMath::Sin(time*1.67f+theta);
        const float sway=(wind+gusting)*breeze;
        const float tremor=FMath::Sin(time*7.6f+.7f*theta)+.47f*FMath::Sin(11.7f*time+theta);
        float impulse=0;
        if(detail.model==Reed||detail.model==Pad||detail.model==Crow||detail.model==Toad){
            impulse=FMath::Clamp(1.f-float(d2)*.36f,0.f,1.f)*amount;
            for(const auto& mark:wetPrints)if(mark.kind>=0&&mark.life<.83f){
                const float radius=mark.kind==Kill?2.07f:4.52f;
                const float nearHit=1.f-float((p-mark.p).SizeSquared())/(radius*radius);
                impulse=FMath::Max(impulse,nearHit*(1-mark.life/.83f)*amount);
            }
        }
        switch(detail.model){
        case Reed:
            Show(MarshRush,p,FVector(1,1,1-.48*impulse)*s,silk,black,
                FRotator(4*sway+impulse*36,yaw,6*sway));
            break;
        case Pad:{
            const auto lily=p+up*(.035*wave*breeze+.061*impulse);
            Show(Lily,lily,s,ink(0xcbbb72),black,FRotator(.8*sway,yaw+2*sway,.91*sway));
            if(quality&&d2<18*18&&impulse>.12f)
                Show(Edge,lily+up*.06,FVector(1.2,.89,1)*(.72+1-impulse),ink(0x95a55b,impulse));
            break;
        }
        case Candle:
            Show(Glimmer,p,s*(1.94+.16*tremor*amount),ink(0xffb058,.59f+.096f*tremor*amount));
            break;
        case Branch:{
            // Rooted trailing fronds with small luminous tips.
            auto tail=p+FVector(0,sway*.115,-1.12)*s;
            rib(p,tail,.096,ink(0x3a7859));
            rib(tail,tail+FVector(.082,.09*sway,-.32),.075,ink(0x8faf63));
            if(yaw>0||s>.99f)Show(Glimmer,tail,.75,ink(0xadff8e,.29f+.106f*wave));
            break;
        }
        case Vane:{
            // Drive the sail tips in a plane normal to the wooden axle.
            const float angle=time*.32f+.17f*FMath::Sin(.91f*time);
            for(int k=0;k<4;++k){
                const float turn=angle+k*UE_PI*.5f;
                const FVector dir(0,FMath::Cos(turn),FMath::Sin(turn)),edge(0,-dir.Z,dir.Y);
                rib(p,p+dir*3.24,.129,ink(0x553441));
                rib(p+dir*1.12+edge*.67,p+dir*3.13+edge*.67,.081,ink(0x75533f));
                for(int j=0;j<8;++j){
                    if((j+3*k)%13==0)continue;
                    const auto mid=p+dir*(1.18+j*.269);
                    rib(mid,mid+edge*.76,.176,ink(j%2?0xcb9d6b:0xe3b676));
                }
            }
            Show(Bolt,p,FVector(.36,.34,.34),ink(0xffc262));
            break;
        }
        case Blight:{
            const float glow=.43f+.24f*FMath::Sin(time*1.61f+theta)+.13f*wave;
            Show(Glimmer,p,s*1.86,ink(0xbdc63d,glow*amount));
            if(quality&&d2<19*19){
                const auto vapor=p+FVector(.11,.35*wind,.36+.27*wave);
                Show(Vapour,vapor,FVector(1.34,1.73,1)*s,ink(0xafa648,.19f*glow*amount),black,spin(yaw+14*wave));
            }
            break;
        }
        case Chimes:
            Show(Glimmer,p,2.24,ink(0xb464ed,.27f+.13f*wave));
            break;
        case ChainLamp:{
            const auto tip=p+FVector(0,.043*sway,-s);
            rib(p,tip,.038,ink(0x936d55));
            Show(Bolt,tip,FVector(.17,.17,.28),ink(0xffcc61,1.68f));
            Show(Glimmer,tip,1.89,ink(0xff9648,.54f+.065f*tremor));
            break;
        }
        case Crow:
        case Toad:{
            const bool frog=detail.model==Toad;
            if(detail.startled<0&&(d2<(frog?21.:49.)||impulse>.12f)&&amount>.08f)detail.startled=0;
            if(detail.startled>=0)detail.startled+=dt;
            const float t=FMath::Max(0.f,detail.startled);
            if(t>(frog?.62f:2.85f)){
                if(t>9&&d2>14*14)detail.startled=-1;
                break;
            }
            if(frog){
                const float u=t/.62f;
                const auto jump=FMath::Sin(UE_PI*u);
                const auto landing=radial(yaw*.0174533f,1.19f*u);
                const auto body=p+landing+up*(.053+.55*jump-.09*u);
                const double size=s*(1-u*u);
                FMovingCast::FInput frogPose;frogPose.dodge=u;frogPose.flying=true;
                if(!castRig->Draw(FMovingCast::Toad,0x700000000ull+(&detail-bankLife.GetData()),body,yaw,size,silk,black,frogPose)){
                Show(Bolt,body,FVector(.19,.17,.138)*size,ink(0x77a24e));
                for(int k:{-1,1}){
                    const auto eye=body+FVector(-.074,.086*k,.082)*size;
                    Show(Bolt,eye,.059*size,ink(0xffda56));
                    Show(Bolt,eye-FVector(.029,0,0)*size,.037*size,ink(0x191428));
                    Show(Bolt,body+FVector(.11,.121*k,-.061)*size,
                        FVector(.13,.074,.081)*size,ink(0x4c7246));
                }
                }
                if(u>.62f)Show(Edge,p+landing-up*.055,FVector(.82,1.26,1)*(u-.53),ink(0x87ccc5)*(1-u));
            }else{
                const float turn=yaw*.0174533f+.12f*t;
                const auto bird=p+radial(turn,5.18f*t)+up*(.14+2.31*t+.62*FMath::Sin(.97f*t));
                const float size=s*(1-FMath::SmoothStep(1.79f,2.85f,t));
                FMovingCast::FInput birdPose;birdPose.flying=t>0;birdPose.cycle=(17*t+theta)/UE_TWO_PI;
                if(castRig->Draw(FMovingCast::Crow,0x700000000ull+(&detail-bankLife.GetData()),bird,turn*57.3f,size,silk,black,birdPose))break;
                const auto beak=radial(turn,size);
                Show(Bolt,bird,FVector(.33,.148,.19)*size,ink(0x465978),black,spin(turn*57.3f));
                Show(Bolt,bird+beak*.21+up*.109*size,.15*size,ink(0x263852));
                Show(Bolt,bird+beak*.356+up*.096*size,FVector(.109,.062,.055)*size,ink(0xd79e52),black,spin(turn*57.3f));
                Show(Bolt,bird-beak*.29,FVector(.23,.12,.055)*size,ink(0x263854),black,spin(turn*57.3f));
                if(t>0){
                    for(int side:{-1,1})Show(RookWing,bird,FVector(1,side,1)*size,silk,ink(0x293956),
                        FRotator(7,turn*57.3f,side*51*FMath::Sin(17*t+theta)));
                }else for(int side:{-1,1})Show(Bolt,bird-beak*.08+radial(turn+side*1.57f,.112f*size),
                    FVector(.32,.074,.124)*size,ink(0x526886),black,spin(turn*57.3f));
            }
            break;
        }
        case Wisp:
        case Spore:
        case Steam:{
            if(amount<.05f||d2>22*22)break;
            const bool hot=detail.model==Steam;
            const auto hue=ink(hot?0xff993c:detail.model==Spore?0x78ffbe:0xffe883);
            if(hot)Show(Glimmer,p,2.25*s,hue*(.27f+.056f*wave));
            for(int k=0;k<(quality?4:1);++k){
                const float t=FMath::Frac(.24f*time+.26f*k+.61f*wave+90.f);
                const float size=FMath::Sin(t*UE_PI)*amount*s;
                const auto mote=p+radial(k*2.29f+wave,.48f+k*.13f)+FVector(.32*sway,.17*wind,(hot?.06:.41)+t*1.39);
                if(hot)Show(Glimmer,mote,FVector(.54,1.16,1)*size,ink(0xe6ac87,.19f*size));
                else if(detail.model==Wisp&&k==0){
                    FMovingCast::FInput wing;wing.cycle=(28*time+theta)/UE_TWO_PI;
                    if(castRig->Draw(FMovingCast::Moth,0x800000000ull+(&detail-bankLife.GetData()),mote,wind*42,.71f*size,silk,black,wing))continue;
                    for(int hand:{-1,1})Show(FenMoth,mote,FVector(1,hand,1)*(.71*size),silk,black,
                        FRotator(7,wind*42,hand*(51*FMath::Sin(28*time+theta)-15)));
                }else Show(Bolt,mote,FVector(.043,.039,.092)*size,hue*1.67f);
            }
            break;
        }
        }
    }
    #include "FenWeather.inl"
}
