// Attach the equipment to the same articulated pivots used by the hero mesh.
    auto fitting=[&](int slot,int mesh,FVector point,double size,FRotator orientation){
        uint16 item=heirlooms.pieces[slot];
        if(!item)return;
        constexpr int palette[]={0,0xff7043,0x67ebdb,0xa790ff};
        C hue=ink(palette[flight::family(flight::design(item))]);
        C glow=hue*(.04f+flight::grade(item)*.076f);
        if(rigged){
            auto t=castRig->pose.joint(slot==1?TEXT("head"):slot==2?(point.Y<0?TEXT("clavicle.L"):TEXT("clavicle.R")):
                slot==3?(point.Y<0?TEXT("foot.L"):TEXT("foot.R")):slot==4?TEXT("upper_arm.L"):TEXT("chest"));
            if(slot==3){point=FVector(0,point.Y,.18*h);orientation=FRotator::ZeroRotator;}
            point=FVector(t.TransformPosition(FVector3f(point)));
            orientation=(FQuat(t.GetRotation())*orientation.Quaternion()).Rotator();
        }else if(slot!=3){point=jointAt(point);orientation=(spine*orientation.Quaternion()).Rotator();}
        if(!rigged)point.Z+=bob;
        Show(mesh,pos+root.RotateVector(point)*scale,size*scale,hue*.69f+silk*.29f,light+glow,(root*orientation.Quaternion()).Rotator());
    };
    fitting(1,CrestHelm,{0,0,1.78*h},w,FRotator::ZeroRotator);
    for(int side:{-1,1}){
        fitting(2,Pauldrons,{0,side*.39*w,1.31*h},.87*w,FRotator(0,0,side*8.f));
        const auto& leg=legs[side>0];
        fitting(3,Sabatons,FVector(0,side*.18*w,.84*h+raises[side>0]-bob)+leg.RotateVector({0,0,-.66*h}),w,leg.Rotator());
    }
    // Slot 0 modifies combat. Each class already carries its own weapon in hand.
    fitting(4,Gem,{.08,-.50*w,1.16*h},.92,FRotator::ZeroRotator);
    fitting(5,Gem,{.32,0,1.36*h},1.33,FRotator::ZeroRotator);

    // Class silhouettes, anchored to the animated shoulder line even in the
    // camp and equipment preview. Preserve clear space in front of the hands.
    auto insignia=[&](int model,FVector socket,FVector dims,C hue,FRotator attitude){
        if(rigged){
            auto t=castRig->pose.joint(id==0?TEXT("head"):(id==1||id==2||id==5||id==8)?
                (socket.Y<0?TEXT("clavicle.L"):TEXT("clavicle.R")):TEXT("chest"));
            Show(model,pos+root.RotateVector(FVector(t.TransformPosition(FVector3f(socket))))*scale,dims*scale,hue,light*.58f,
                (root*FQuat(t.GetRotation())*attitude.Quaternion()).Rotator());
            return;
        }
        const auto anchor=jointAt(socket)+FVector(0,0,bob);
        Show(model,pos+root.RotateVector(anchor)*scale,dims*scale,hue,light*.58f,
             (root*spine*attitude.Quaternion()).Rotator());
    };
    const float flutter=FMath::Sin(cycle+foot)*6+12*foot+22*drive;
    if(id==0){
        for(int j=-1;j<=1;++j)
            insignia(Plume,{-.12,j*.048,2.12},FVector(.74,.77,.79-.12*FMath::Abs(j)),
                ink(j?0xbf2940:0xff6746),FRotator(46+flutter,-17*j,11*j));
    }
    for(int side:{-1,1}){
        if(id==1){
            // Forged shoulder ridges with a molten inner seam.
            auto socket=FVector(-.16,.41*side,1.2);
            insignia(Plume,socket,FVector(1.43,1.95,.66),ink(0xb07b55),FRotator(18,0,side*47));
            insignia(Reliquary,socket+FVector(-.06,.16*side,.14),FVector(.41,.42,.55),ink(0xff9631,1.48f),
                FRotator(18,0,side*47));
        }
        if(id==2){
            for(int j=0;j<2;++j)
                insignia(Plume,{-.21,.31*side,1.28},FVector(1.,.84,1.21-j*.28),
                    ink(j?0xc0db73:0x458b66),FRotator(94+flutter+24*j,-side*(22+8*j),36*side));
        }
        if(id==3){
            insignia(SoulRibbon,{-.15,.29*side,1.46},FVector(.97,.52,.62),
                ink(0xc691ff),FRotator(42-flutter,-side*(25+flourish*19),27*side));
        }
        if(id==4){
            for(int j=0;j<3;++j){
                const auto angle=FRotator(19+flutter+15*j,0,side*(39+16*j-28*flourish));
                insignia(Plume,{-.29,side*.24,1.28},FVector(1.42,.86,.94-.12*j),
                    j==1?ink(0xffcd70):silk,angle);
            }
        }
        if(id==5){
            insignia(Plume,{-.18,.38*side,1.37},FVector(.88,1.55,.89),ink(0x91313c),
                FRotator(104+flutter,-side*29,side*18));
        }
        if(id==6){
            for(int j=0;j<2;++j){
                insignia(RimeSpire,{-.16,.28*side,1.34},FVector(.113,.11,.86-.21*j),silk,
                    FRotator(17+12*j,0,side*(27+j*27+16*flourish)));
            }
        }
        if(id==7){
            for(int j=0;j<2;++j){
                auto angle=FRotator(19+12*j-flutter,-side*(17+14*j+cut*21),side*(14+11*j+flutter));
                insignia(SoulRibbon,{-.17,.26*side,1.4-j*.31},FVector(1.44+stride*.54-j*.28,1.28,.88),
                    j?ink(0xa083ff):silk,angle);
            }
        }
        if(id==8){
            insignia(WardenMask,{-.07,.42*side,1.52},FVector(.43),ink(0xc7efcf),
                FRotator(8,side*58,-11*side));
        }
    }
