// Driven by replicated attack clocks and pose counters. These silhouettes
// never predict hits or turn a visual target into a gameplay target.
void FWindStage::Command(const flight::Enemy& foe,FVector origin,FQuat torso,float size,
    FLinearColor tint,FLinearColor bias,float draw,float strike,float effects,bool animated)
{
    const int type=foe.type;
    const int first=type==11?Cast11_0:type==15?Cast15_0:type==16?Cast16_0:type==17?Cast17_0:Regent;
    // World-space articulation after body rotation. Coordinates come from
    // normalized Fleet vertices, so the same joint follows every scale.
    const FVector shoulder=type==11?FVector(0,.33153,1.81513):type==15?FVector(0,.26197,.94938):
        type==16?FVector(.017,.44256,1.33):type==17?FVector(.02218,.21473,1.39132):FVector(0,.23960,1.34353);
    const FVector grip=type==11?FVector(.44,.54,1.31):type==15?FVector(.25,.34,.71):
        type==16?FVector(.25,.65,.73):type==17?FVector(.4,.57,1.4):FVector(.32,.54,1.08);
    const float beat=foe.age*3+foe.uid*.13f;
    const float focus=foe.warn>0?1.f:foe.rush>0?0.f:draw;
    const bool lich=type==20,queen=type==17;
    const float fury=foe.phase?1.f:0.f;
    const C flare=type==16?ink(0xff9239,2):queen?ink(0x91fff0,2):type==11?ink(0xe496ff,2):
        lich?(flight::lichRage(foe)?ink(0xffac55,2):ink(0x67ffdb,2)):ink(0xff745a,2);
    if(type==15){
        // A scarlet half-mantle and ivory tusks turn with the captain's
        // shoulder frame. The missing pauldron leaves the axe hand readable.
        auto joint=[&](double x,double y,double z){return origin+torso.RotateVector(FVector(x,y,z))*size;};
        tint*=ink(0xffb198);
        for(int k=0;k<3;++k){
            const auto at=joint(-.13,-.34-.075*k,.94-.043*k);
            Show(SoulRibbon,at,FVector(.65+.19*k,.56,.51)*size,ink(0xd22429),black,
                (torso*FRotator(-57+6*FMath::Sin(beat+k),169-9*k,28).Quaternion()).Rotator());
            Show(Bolt,at,FVector(.075,.065,.20)*size,ink(0xffd598),black,(torso*FRotator(-16,0,24+k*9).Quaternion()).Rotator());
        }
        if(fury)Show(Glimmer,joint(.27,0,1.13),1.1*size,flare*.22f*effects);
    }
    if(lich){bias*=.39f;tint*=ink(0xb9c1dc);}
    if(!animated)Show(first,origin,size,tint,bias,torso.Rotator());
    for(int side:{-1,1}){
        auto socket=shoulder,hand=grip;
        socket.Y*=side;hand.Y*=side;
        const float sway=FMath::Sin(beat+side*.87f);
        FRotator angle(0,0,0);
        if(type==16)angle=FRotator(77*focus-17*strike+6*sway,side*12*focus,side*17*focus);
        if(type==15){
            const float chop=((foe.action&1)?side:-side)>0?1.f:.36f;
            angle=FRotator((86*focus-35*strike)*chop+11*sway,side*(22*focus-44*strike)*chop,side*15*focus);
        }
        if(type==11)angle=FRotator((side>0?42:81)*focus-22*strike+8*sway,side*(23*focus-27*strike),-side*16*focus);
        if(queen)angle=FRotator(14*sway+47*focus-30*strike,side*(23*focus-39*strike),side*28*focus);
        if(lich)angle=FRotator(8*sway+(side>0?51:85)*focus-24*strike,side*(31*focus-34*strike),side*(10+18*focus));
        const FQuat arm=angle.Quaternion();
        const FVector pivot=origin+torso.RotateVector(socket-arm.RotateVector(socket))*size;
        const FQuat rot=torso*arm;
        if(!animated)Show(first+(side>0?2:1),pivot,size,tint,bias+flare*(.14f*focus),rot.Rotator());
        if(lich&&side>0)hand=FVector(.36,.54,2.14);
        if(type==11&&side>0)hand=FVector(.60,.54,2.74);
        FVector flame=pivot+rot.RotateVector(hand)*size;
        if(animated){
            const auto& pose=castRig->pose;
            auto at=pose.joint(side>0?TEXT("hand.R"):TEXT("hand.L")).TransformPosition(FVector3f(hand));
            flame=origin+torso.RotateVector(FVector(pose.joint(TEXT("chest")).InverseTransformPosition(at)))*size;
        }
        if(focus>.04f||strike>.04f){
            const float charge=(focus+.51f*strike)*size;
            Show(Glimmer,flame,1.83*charge,flare*(.36f+.42f*effects));
            if(type!=16&&type!=15)
                Show(Reliquary,flame,.51*charge,silk,flare*.62f,spin(187*foe.age));
            if(effects>.2f&&quality)
                Show(Arc,flame,.60*charge,flare,black,FRotator(38,side*209*foe.age,0));
        }
        if(lich||queen){
            // The queen's shroud pours downwards and fans open on the cry.
            // The king's mantle rises like a pair of funeral standards.
            const auto back=origin+torso.RotateVector(FVector(-.19,.36*side,1.44))*size;
            for(int j=0;j<2+quality;++j){
                float spread=18*j+26*focus;
                auto silkRot=FRotator(queen?52-11*j:-9+13*j-34*focus,
                    -side*(29+spread+7*sway),side*(14+38*sway));
                Show(SoulRibbon,back,FVector(1.29+.12*j+.4*focus,.77,.73)*size,
                    queen?ink(0x94b4ff):ink(0x811841),flare*(.037f+.029f*fury),(torso*silkRot.Quaternion()).Rotator());
            }
        }
    }
    if(flight::lichRage(foe)&&!animated)for(int side:{-1,1})
        Show(Bolt,origin+torso.RotateVector(FVector(.313,.094*side,1.65))*size,FVector(.048,.093,.033)*size,ink(0xff0905,4),black,torso.Rotator());
    if(lich&&foe.age>=flight::Entrance){
        const FVector crown=origin+torso.RotateVector(FVector(-.35,0,2.06))*size;
        const auto scale=(.62+.18*fury+.19*focus)*size;
        Show(Arc,crown,scale,flare*.36f,black,FRotator(70,180,foe.age*52));
        if(quality)Show(Glimmer,crown,scale*2.75,flare*.19f*effects);
    }
}

void FWindStage::Mantle(const sail::Avatar& hero,Motion& pose,float dt,float effects,bool remote)
{
    auto& trail=pose.balance;
    const int id=hero.pilot;
    const float now=trail.breath;
    const auto pos=pt(hero.p);
    const float action=FMath::Max(pose.gesture,pose.shift);
    const float cast=FMath::Sin(UE_PI*action);
    const float weight=pose.swing*pose.swing;
    const auto rot=spin(pose.yaw+pose.turn);
    const auto up=FVector::UpVector;
    const float gain=remote?.62f:1.f;
    const int detail=(quality>0&&effects>.11f?1:0)+(quality==2&&effects>.56f?1:0);
    const float rise=FMath::Sin(now*2.48f)*.09f;
    auto local=[&](double x,double y,double z){return pos+rot.RotateVector(FVector(x,y,z));};
    if(id==7){
        // A staggered wake sampled every 24 cm follows real turns instead
        // of extrapolating from the current velocity. Replant on correction.
        const auto previous=trail.wake[0];
        const auto delta=pos-previous;
        const float length=float(delta.Size());
        if(!trail.samples||length>2.8f){
            trail.samples=1;trail.remainder=trail.fade=0;
        }else if(dt>0){
            if(length>.005f){
                constexpr float spacing=.24f;
                for(float d=spacing-trail.remainder;d<=length;d+=spacing){
                    trail.samples=FMath::Min(9,trail.samples+1);
                    for(int j=trail.samples-1;j>1;--j)trail.wake[j]=trail.wake[j-1];
                    trail.wake[1]=previous+delta*(d/length);
                }
                trail.remainder=FMath::Fmod(length+trail.remainder,spacing);
                trail.fade=FMath::Min(1.f,trail.fade+length*1.7f);
            }else{
                trail.fade=FMath::Max(0.f,trail.fade-dt*2.6f);
                if(trail.fade<=0)trail.samples=1;
            }
        }
        trail.wake[0]=pos;
        for(int j=1;j<trail.samples&&detail>0&&trail.fade>.01f;++j){
            float k=(1-.105f*j)*trail.fade*gain;
            const auto shadow=trail.wake[j]+up*(.28+.13*j+.17*FMath::Sin(now*7+j*2));
            Show(Bolt,shadow,FVector(.18,.17,.29)*k,ink(0x110823),black,FRotator(51*j,now*185,49*j));
            if(detail==2)Show(Glimmer,shadow,1.04*k,ink(0x7831ba,.49f*k));
        }
        if(weight>.035f){
            // Echo follows the existing swing. It has no extra damage window.
            const float turn=viewPrefs.reducedMotion?0.f:83-165*weight;
            const auto centre=pos+up*(.85+.48*weight);
            Show(Glaive,centre,FVector(1.81,1.68,1)*(.86+.17*weight),
                ink(0xcd71ff,1.37f*gain),black,FRotator(-13,pose.yaw+turn,12));
            if(detail==2&&!viewPrefs.reducedMotion&&!reaperWarning&&(!remote||viewPrefs.allyFX)){
                for(int j=0;j<3;++j){
                    const float r=1.66f-.078f*j;
                    Show(Arc,centre+up*(.082*j),FVector(r,r,1),
                        ink(j==2?0xff93f1:0x9d3bff,gain*weight),black,FRotator(-13,pose.yaw+turn-105-6*j,12));
                }
            }
        }
    }
    if(id==3||id==6){
        // A tilted orrery for lightning, hovering shards for the oracle.
        const int n=id==6?3:2;
        for(int j=0;j<n;++j){
            float a=now*(id==3?2.39f:.84f)+j*UE_TWO_PI/n;
            auto gem=pos+radial(a,.82f+.39f*cast)+up*(1.23+.29*FMath::Sin(a*2+now)+.47*cast);
            if(id==6)Show(RimeSpire,gem,FVector(.13,.11,.53)*(.82+.31*weight),silk*gain,
                ice*.03f,FRotator(22,a*57.296,0));
            else Show(Reliquary,gem,.43,ink(0xa782ff,gain),ink(0xc09aff,.41f),FRotator(45,a*57.296,0));
            if(detail)Show(Glimmer,gem,.83,ink(id==3?0xb681ff:0x82d8ff,.44f*effects));
        }
        if(id==3&&detail)Show(Arc,pos+up*1.32,.94,ink(0xd6adff,.91f*gain),black,FRotator(29,125*now,6));
    }
    if(id==4&&detail&&cast>.04f){
        // The nine rays and their ring are part of body4, rigidly weighted to head.
        FVector3f centre(-.161f,0,1.954f);
        if(castRig.IsValid()&&castRig->pose.model==&castRig->models[4])
            centre=castRig->pose.joint(TEXT("head")).TransformPosition(centre);
        Show(Glimmer,local(centre.X,centre.Y,centre.Z),1.65,gold*(.32f*cast*effects));
    }
    if(id==8){
        // Leave daylight between the follower and the skull held in the left palm.
        const auto ghost=local(-.54,-1.02-.17*cast,1.68+rise+.19*cast);
        const float glance=178+19*FMath::Sin(now*2);
        if(!castRig.IsValid()||!castRig->Draw(FMovingCast::Wisp,0xa00000000ull+actingSeat,ghost,glance,.52f,ink(0xbfffd2,gain),ink(0x42ffad,.23f),{}))
            Show(WardenMask,ghost,.52,ink(0xbfffd2,gain),ink(0x42ffad,.23f),spin(glance));
        if(detail)Show(Glimmer,ghost,1.18,ink(0x77ffe1,.35f*effects));
        Show(SoulRibbon,ghost,FVector(.65,.54,.33),ink(0x85ffec),ink(0x5dffba,.15f),FRotator(74+rise*90,pose.yaw,0));
    }
    if(id==0||id==1||id==5){
        if(weight>.016f&&id!=1){
            const int side=id==5&&!flight::returningBeat(trail.weaponMotion.beat)?-1:1;
            auto tone=id==0?ink(0x81eaff,1.6f):ink(0xffaf52,1.6f);
            Show(Arc,pos+up*(.78+.28*weight),1.37+.33*weight,tone*gain*weight,black,
                FRotator(-9,pose.yaw+side*(79-136*weight),side*22));
        }
        if(id!=0&&detail){
            for(int j=0;j<2+detail;++j){
                float t=FMath::Frac(now*(id==5?1.42f:.87f)+j*.29f);
                auto at=local(-.21-.38*t,(j%2?1:-1)*(.48+.27*t),.73+1.26*t);
                Show(Bolt,at,FVector(.055,.057,.16)*(1-t),j%2?gold:ink(0xff802a,2.2f));
            }
        }
    }
    if(id==2&&detail){
        for(int j=0;j<2+detail;++j){
            const float t=FMath::Frac(now*.91f+.254f*j);
            auto leaf=local(-.13-t*(.68+pose.stride),(j%2?-1:1)*(.48+.25*FMath::Sin(t*7)),1.47-t*1.28);
            Show(Plume,leaf,.44*(1-t),ink(0xb5ff91,gain),black,FRotator(180*t,pose.yaw+217*t,359*t));
        }
    }
}
