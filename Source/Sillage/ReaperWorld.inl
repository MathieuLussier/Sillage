// Both approved A studies. Units are metres and 60 Hz simulation steps.
// The curved blades use the existing unit ribbons, with faceted 3D sockets.
void FWindStage::ReaperScythes(FVector origin,float radius,float tick,bool sentence,float effects)
{
    if(radius<=0||tick<0)return;
    const bool still=viewPrefs.reducedMotion!=0;
    const bool fine=quality>0&&effects>.46f&&!reaperWarning;
    const float strength=FMath::Clamp(effects,0.f,1.f);
    const float gain=.23f+.92f*strength;
    const auto moon=ink(0xffa0fa,1.52f*gain);
    const auto violet=ink(0xad58ff,1.36f*gain);
    const auto brass=ink(0xffbd60,1.17f*gain);
    const FVector up=FVector::UpVector;
    const float beat=flight::Powers[7].ticks*.25f;
    const float phase=FMath::Fmod(tick,beat);
    const float pulse=sentence?FMath::Exp(-tick/5.f):
        FMath::Max(FMath::Exp(-phase/6.f),tick<2*beat?FMath::SmoothStep(beat-6,beat,phase):0.f);
    const float finish=3*beat;
    const float fade=sentence?1-FMath::SmoothStep(17.f,42.f,tick):
        1-FMath::SmoothStep(finish+2,finish+beat,tick);
    if(fade<.002f)return;
    const float remaining=1-FMath::Clamp(tick/38.f,0.f,1.f);
    const float cut=1-remaining*remaining*remaining;
    const int marks=sentence?24:14;
    for(int j=0;j<marks;j+=fine?1:2){
        const float a=UE_TWO_PI*j/marks;
        const float length=(.18f+.39f*pulse)*fade;
        Show(Needle,origin+radial(a,radius-length),FVector(length,.12*fade,1),
            (j%2?moon:violet)*fade,black,spin(FMath::RadiansToDegrees(a)));
        if(fine&&!still){
            const float pos=sentence?.4f+.45f*cut:.91f-.78f*FMath::Frac(tick/38.f+j*.74f);
            Show(Needle,origin+radial(a,radius*pos)+up*.23,FVector((.14+.38*pulse)*fade,.049*fade,1),
                moon*fade,black,spin(FMath::RadiansToDegrees(a)));
        }
    }
    // R3 accretion disk stays inside the actual strike, below the blades.
    // Yield the floor completely to danger indicators.
    if(!sentence&&!reaperWarning&&tick<finish){
        const float closing=1-FMath::SmoothStep(finish-11,finish,tick);
        const float well=radius/5.7f*closing*(still?1.f:.84f+.16f*FMath::SmoothStep(0.f,6.f,tick)+.055f*pulse);
        if(well>.015f){
            Show(Disc,origin-up*.022,3.43*well,ink(0x1e0b2a));
            Show(Disc,origin-up*.014,2.25*well,ink(0x310e49));
            Show(Disc,origin-up*.006,1.76*well,ink(0x601599));
            Show(Disc,origin+up*.006,1.38*well,ink(0x03010a));
            Show(Ring,origin+up*.014,1.43*well,moon*(viewPrefs.reducedFlash?.44f:.9f));
            if(fine)for(int lane=0;lane<2;++lane){
                const float angle=still?0.f:tick*(lane?.049f:.091f);
                for(int j=0;j<4;++j){
                    const float a=angle+1.7f*lane+2.4f*j;
                    auto current=[&](float t){
                        const float r=1.46f+.075f*lane+(1.14f+j*.19f)*t*t;
                        return origin+radial(a+t*(2.04f+.53f*j),r*well)+up*(.024+.007*lane+.001*j);
                    };
                    auto prev=current(0);
                    for(int step=1;step<=12;++step){
                        const float t=step/12.f;
                        const auto q=current(t),d=q-prev;
                        const float w=(.018f+.066f*FMath::Sin(UE_PI*t))*well;
                        Show(Ray,(q+prev)*.5,FVector(d.Size()+.012*well,w,1),
                            (j==2&&!lane?moon:violet)*(.8f-.46f*t),black,d.Rotation());
                        prev=q;
                    }
                }
            }
        }
    }
    // The fourth beat implodes. No new sweep or delayed hit.
    if(!sentence&&tick>=finish){
        const float size=fade*radius/5.7f;
        for(int j=0;j<10;++j){
            const float a=UE_TWO_PI*j/10;
            Show(Bolt,origin+radial(a,1.05f*size)+up*.21,FVector(.14,.14,1.21)*size,
                (j%2?moon:violet)*fade,black,FRotator(68,FMath::RadiansToDegrees(a),0));
        }
        Show(Bolt,origin+up*(1.47*size),FVector(.51,.51,1.47)*size,moon*fade);
        return;
    }
    const float fold=sentence?1.f:1-FMath::SmoothStep(finish-11,finish,tick);
    if(fold<.012f)return;
    const float scale=fold*radius/(sentence?7.f:5.7f);
    const float width=scale*fade*(fine?1.f:.68f);
    const float turn=sentence?.1f+2.65f*cut:.046f*tick+.22f*FMath::Sin(UE_TWO_PI*tick/beat);
    const float height=reaperWarning?.075f:(sentence?.79f:.92f+.5f*pulse);
    const int count=sentence?2:3;
    const float reach=sentence?6.18f:4.12f-.65f*pulse;
    const int steps=fine?(sentence?16:10):(sentence?9:6);
    auto ribbon=[&](FVector a,FVector b,float thickness,C colour){
        const auto delta=b-a;
        Show(Ray,(a+b)*.5,FVector(delta.Size()+thickness*.19,thickness,1),colour,black,delta.Rotation());
    };
    for(int i=0;i<count;++i){
        const float a=UE_TWO_PI*i/count+(still?.36f:turn);
        const auto d=radial(a,1),side=radial(a+UE_HALF_PI,1);
        const auto socket=origin+(d*reach+up*height)*scale;
        const auto base=origin+(d*(sentence?1.2f:0.f)+up*(sentence?height:.17f))*scale;
        ribbon(base,socket,.155f*width,violet*fade);
        if(fine){
            const auto shaft=socket-base;
            Show(Bolt,base+shaft*.5,FVector(.103*width,.103*width,shaft.Size()*.5),
                violet*fade,black,FRotator(shaft.Rotation().Pitch-90,shaft.Rotation().Yaw,0));
        }
        ribbon(base+(socket-base)*.63,socket+up*.013,.128f*width,brass*fade);
        Show(Bolt,socket,FVector(.255,.255,.46)*width,brass*fade);
        auto blade=[&](float f){
            if(sentence)return origin+(radial(a+2.47f*f,6.18f-3.91f*f*f)+
                up*(height+(reaperWarning?0.f:.62f)*FMath::Sin(UE_PI*f)))*scale;
            return socket+(side*(4*f-1.14f*f*f)-d*(2.95f*f*f)+
                up*(reaperWarning?0.f:.7f*FMath::Sin(UE_PI*f)-.45f*f))*scale;
        };
        auto prev=socket;
        for(int j=1;j<=steps;++j){
            const float f=float(j)/steps;
            const auto next=blade(f);
            const float broad=width*(sentence?1.12f:.81f)*(1-FMath::Square((j-.5f)/steps));
            ribbon(prev,next,broad,moon*(fade*.78f));
            if(fine){
                const auto bevel=FVector::CrossProduct(up,next-prev).GetSafeNormal()*(.31*broad)+up*.018;
                ribbon(prev+bevel,next+bevel,.29f*broad,silk*(fade*gain*1.85f));
            }
            prev=next;
        }
        if(fine&&!still){
            for(int lane=0;lane<3;++lane){
                auto trail=socket;
                for(int j=1;j<=8;++j){
                    const float f=j/8.f;
                    const auto point=origin+(radial(a-f*(sentence?1.82f:1.36f),reach-.31f*lane-.62f*f)
                        +up*(height+.13f*lane))*scale;
                    ribbon(trail,point,(1.1f-f)*.115f*width,(lane? violet:moon)*fade);
                    trail=point;
                }
            }
        }
    }
}
