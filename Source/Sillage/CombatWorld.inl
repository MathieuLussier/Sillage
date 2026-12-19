// All geometry below uses instanced, faceted meshes in metres. Foot locks are
// world-space presentation state, never fed back into combat or a checkpoint.
void FWindStage::Skeleton(const sail::Avatar& hero,Walker& pose,int slot,float dt)
{
    const auto& pet=hero.skill.minions[slot];
    const FVector p=pt(pet.p);
    const auto up=FVector::UpVector;
    const auto travel=p-pose.last;
    const float dist=float(travel.Size());
    const bool reset=pose.life==0||dist>1.85f;
    if(reset){
        pose={};pose.yaw=deg(pet.dir);pose.wait=pet.wait;
        pose.phase=slot%2?1.f:0.f;
        pose.idle=1.f;
    }
    // A talent can extend an existing summon. Never reset its feet just
    // because its remaining lifetime increased.
    pose.life=pet.life;pose.last=p;
    pose.yaw=FMath::UnwindDegrees(pose.yaw+FMath::FindDeltaAngleDegrees(pose.yaw,deg(pet.dir))*FMath::Min(1.f,dt*18));
    const auto face=spin(pose.yaw).Vector(),right=FVector::CrossProduct(up,face);
    const bool moving=!reset&&dt>0&&dist>.0005f;
    if(moving)pose.travel=travel.GetSafeNormal();
    pose.idle=moving?0:pose.idle+dt;
    if(moving||pose.idle>.049f){
        const float target=moving?FMath::Min(12.f,dist/dt):0.f;
        pose.speed=FMath::FInterpTo(pose.speed,target,dt,moving?21.f:16.f);
    }
    // Two contacts per cycle. The fast return to formation has a flight
    // phase instead of advancing at 24 contacts/s using a fixed 49 cm step.
    const float speed=pose.speed;
    const float stride=.446f+.149f*speed;
    const float support=FMath::Min(.98f,1.02f/stride);
    if(moving)pose.phase=FMath::Fmod(pose.phase+FMath::Min(.88f,dist/stride),2.f);
    const float drive=FMath::SmoothStep(.05f,2.7f,speed);
    const float run=FMath::SmoothStep(4.f,11.f,speed);
    const float cycle=pose.phase*UE_PI;
    const float rock=FMath::Sin(cycle)*drive;
    const float counter=FMath::Cos(cycle)*drive;
    const bool stopping=pose.idle>.072f;
    pose.impact=FMath::Max(0.f,pose.impact-9.f*dt);
    pose.strike=FMath::Max(0.f,pose.strike-4.4f*dt);
    const auto actor=sillage::probe::Minion(actingSeat,slot);
    if(pet.wait>pose.wait+.14f){pose.strike=1;if(sillage::probe::active)sillage::probe::Gesture(actor,5);}
    pose.wait=pet.wait;
    const bool teammate=viewSeat>=0&&actingSeat!=viewSeat;
    const auto sigil=teammate?ink(viewPrefs.teamColor(actingSeat),1.4f):ink(0x54ffbd,1.37f);
    const auto jade=hero.blessed>0?gold:sigil;
    const auto steel=ink(0x21404a),trim=ink(0xe0b36e);
    const auto ivory=ink(0xe0e5c3);
    // Match Reach0's authored 2.154 m crown and 0.985 m hip. The same
    // skull, teeth, ribs, hands and articulated sword read at gameplay zoom.
    constexpr float scale=.972f;
    constexpr float hip=.985f*scale;
    auto joint=[&](FVector a,FVector b,double w,C c){
        const auto axis=b-a;
        if(axis.SizeSquared()>.000001)
            Show(Bolt,(a+b)*.5,FVector(w,w,.583*axis.Size()),c,black,FRotationMatrix::MakeFromZ(axis).Rotator());
    };
    bool locked[2]{};
    for(int i=0;i<2;++i){
        const double sign=i?1:-1;
        const float t=FMath::Fmod(pose.phase+i,2.f);
        const auto rest=p+right*(sign*.196)+up*.098;
        const bool supported=t<support&&!stopping;
        const float reach=.5f*stride*support;
        if(reset){
            pose.feet[i]=rest;pose.toes[i]=face;
        }else if(dt>0&&stopping){
            // Finish the last stride without cycling on the spot.
            pose.feet[i]=FMath::VInterpTo(pose.feet[i],rest,dt,21.f);
            pose.toes[i]=face;
        }else if(dt>0&&supported){
            if(!pose.planted[i]){
                pose.feet[i]=rest+pose.travel*(reach*(1-2*t/support));
                pose.toes[i]=face;
                if(moving&&speed>.83f){
                    pose.impact=drive;
                    if(!castRig->models[FMovingCast::Foe].batch.Mesh)cueAt(82,pose.feet[i],9,1.f,mix*.91f);
                }
            }else locked[i]=true;
        }else if(dt>0){
            const float f=(t-support)/(2.f-support);
            const float arc=FMath::Sin(UE_PI*f);
            const auto goal=rest+pose.travel*(reach*(2*f*f*(3-2*f)-1))+up*(arc*(.18+.21*run)*drive);
            pose.feet[i]=FMath::VInterpTo(pose.feet[i],goal,dt,32.f);
            pose.toes[i]=face;
        }
        if(dt>0||reset)pose.planted[i]=supported;
    }
    const float wind=pet.wait>0?FMath::Clamp(1-pet.wait/.24f,0.f,1.f):0;
    const float slash=pose.strike*pose.strike;
    const float bob=.056f*FMath::Abs(rock)+.082f*run*rock*rock-.095f*pose.impact+.012f*FMath::Sin(time*3+slot);
    const auto spine=FRotator(-6*drive-6*run+7*wind-13*slash,
        pose.yaw+7*counter+14*wind-22*slash,5*rock).Quaternion();
    const auto hinge=up*hip;
    const auto pelvis=p+hinge+up*bob+right*(rock*.048);
    const auto origin=pelvis-spine.RotateVector(hinge);
    auto socket=[&](FVector point){return origin+spine.RotateVector(point*scale);};
    const auto dye=teammate?ink(0xbcd8e3,.65f+.45f*viewPrefs.allyGain()):ink(0xc3ffe9,1.21f);
    const auto shade=teammate?sigil*.08f:ink(0x051811);
    const auto eye=Camera*.01-pt(viewHero);
    pose.occluded=teammate&&!closeup&&sail::Readability::coversPlayer(
        pet.p.x-viewHero.x,pet.p.y-viewHero.y,float(eye.X),float(eye.Y),float(eye.Z),pose.occluded);
    Show(Disc,p+up*.021,FVector(.58,.4,1),ink(0x162228),black,spin(pose.yaw));
    Show(Ring,p+up*.08,.61,sigil*.69f);
    if(teammate)Show(Arc,p+up*.096,.56,sigil*.78f,black,spin(90*actingSeat));
    FMovingCast::FInput act;
    act.attack=pose.strike;act.prepare=wind;act.reset=reset;
    act.poseOnly=pose.occluded;
    const bool animated=castRig->Draw(FMovingCast::Foe,actor,p,pose.yaw,scale,dye,shade,act);
    if(pose.occluded){
        // A ground sigil reveals the owner's position without hiding the viewer.
        Show(WardenMask,p+up*.21,.3,sigil,black,spin(pose.yaw));
        if(hero.blessed>0)Show(Arc,p+up*.102,.74,gold);
        return;
    }
    if(animated){
        if(castRig->pose.landed&&speed>.83f)cueAt(82,p,9,1.f,mix*.91f);
        const FQuat root=spin(pose.yaw).Quaternion();
        auto socketAt=[&](FName name,FVector point){
            return p+root.RotateVector(FVector(castRig->pose.joint(name).TransformPosition(FVector3f(point))))*scale;
        };
        const auto cuirass=(root*FQuat(castRig->pose.joint(TEXT("chest")).GetRotation())).Rotator();
        const auto skull=(root*FQuat(castRig->pose.joint(TEXT("head")).GetRotation())).Rotator();
        const auto chest=socketAt(TEXT("chest"),{-.113,0,1.481});
        Show(Bolt,chest,FVector(.29,.46,.221),steel,black,cuirass);
        Show(Bolt,socketAt(TEXT("chest"),{-.274,0,1.486}),FVector(.132,.142,.186),trim,black,cuirass);
        Show(Bolt,socketAt(TEXT("chest"),{-.337,0,1.506}),FVector(.112,.096,.147),jade,black,cuirass);
        for(int side:{-1,1}){
            Show(Bolt,socketAt(TEXT("head"),{.466,side*.171,1.846}),FVector(.084,.077,.087),jade,black,skull);
            joint(socketAt(TEXT("chest"),{-.23,side*.109,1.43}),socketAt(TEXT("chest"),{-.37-.28*drive,side*(.18+.049*rock),.87+.15*drive}),.145,ink(0x238b73));
        }
        if(hero.blessed>0)Show(Ring,socketAt(TEXT("head"),{.15,0,2.24}),.39,gold);
        const auto guard=socketAt(TEXT("hand.L"),{.493,-.573,1.106});
        const auto normal=(root*FQuat(castRig->pose.joint(TEXT("hand.L")).GetRotation())).RotateVector(FVector(.82,-.45,.34).GetSafeNormal());
        const auto disk=FRotationMatrix::MakeFromZ(normal).Rotator();
        Show(Disc,guard,.356,trim,black,disk);
        Show(Disc,guard+normal*.017,.308,steel,black,disk);
        Show(Disc,guard-normal*.017,.308,steel,black,disk);
        Show(Bolt,guard,FVector(.147,.186,.19),jade,black,disk);
        return;
    }
    Show(Reach0_0,origin,scale,dye,shade,spine.Rotator());
    // A cold mantle and matching targe stay visible from behind. The warm
    // bronze rim and emerald eyes distinguish allies from the red patrol.
    Show(Bolt,socket(FVector(-.113,0,1.481)),FVector(.29,.46,.221),steel,black,spine.Rotator());
    Show(Bolt,socket(FVector(-.274,0,1.486)),FVector(.132,.142,.186),trim,black,spine.Rotator());
    Show(Bolt,socket(FVector(-.337,0,1.506)),FVector(.112,.096,.147),jade,black,spine.Rotator());
    for(int side:{-1,1}){
        Show(Bolt,socket(FVector(.466,side*.171,1.846)),FVector(.084,.077,.087),jade,black,spine.Rotator());
        joint(socket(FVector(-.23,side*.109,1.43)),
              socket(FVector(-.37-.28*drive,side*(.18+.049*rock),.87+.15*drive)),.145,ink(0x238b73));
    }
    if(hero.blessed>0)Show(Ring,socket(FVector(.15,0,2.24)),.39,gold);
    for(int i=0;i<2;++i){
        const double sign=i?1:-1;
        const auto foot=pose.feet[i],toe=pose.toes[i];
        const auto hipSocket=socket(FVector(0,sign*.194,.919));
        auto bend=FVector::VectorPlaneProject(face,(hipSocket-foot).GetSafeNormal()).GetSafeNormal();
        auto knee=(hipSocket+foot)*.5+bend*FMath::Sqrt(FMath::Max(.003,.236-.25*(hipSocket-foot).SizeSquared()));
        joint(hipSocket,knee,.099,ivory);joint(knee,foot,.088,ivory);
        Show(Bolt,knee,FVector(.111,.108,.13),trim);
        auto tip=foot+toe*.238;
        joint(foot-toe*.105,tip,.127,steel);
        if(sillage::probe::active)sillage::probe::Foot(actor,i,foot-toe*.105-up*.098,tip-up*.098,pose.planted[i]||stopping);
        if(measure){
            if(!reset&&locked[i])allied.sample(pose.contact[i],tip,dt);
            pose.contact[i]=tip;
        }
        const FVector pivot(0,.281392*sign,1.568762);
        auto arm=FRotator(-sign*24*counter+(i?48*wind-59*slash:12*slash),
            i?31*wind-38*slash:-9*wind,sign*5*rock).Quaternion();
        const auto rot=spine*arm;
        const auto start=socket(pivot)-rot.RotateVector(pivot*scale);
        Show(Reach0_1+i,start,scale,dye,shade,rot.Rotator());
        if(i)continue;
        const auto guard=start+rot.RotateVector(FVector(.493,-.573,1.106)*scale);
        const auto normal=rot.RotateVector(FVector(.82,-.45,.34).GetSafeNormal());
        const auto disk=FRotationMatrix::MakeFromZ(normal).Rotator();
        Show(Disc,guard,.356,trim,black,disk);
        Show(Disc,guard+normal*.017,.308,steel,black,disk);
        Show(Disc,guard-normal*.017,.308,steel,black,disk);
        Show(Bolt,guard,FVector(.147,.186,.19),jade,black,disk);
    }
}

// The simulation has already removed this enemy. Its last facing and the
// force of the hit belong to this short-lived effect, never to a new actor.
void FWindStage::Fall(const FWavelet& wave,float effects)
{
    const auto& f=wave.fx;
    const int type=int(f.c.x)-1;
    const int element=int(f.c.y)%4;
    const bool frozen=element==1,burning=element==2;
    const uint64 key=0xb00000000ull+wave.serial;
    if(type>=25&&type<33){
        // These creatures are assembled, never index a legacy rig by death ID.
        constexpr int hues[]={0xd5b68b,0x4aafa8,0xefe891,0x989982,0xd48cf9,0xeac99b,0x9fd34e,0x63ced2};
        const int breed=type-25;
        const float u=FMath::Clamp(wave.t/wave.life,0.f,1.f),tail=1-u;
        const auto dye=ink(frozen?0x9eefff:burning?0xff842e:hues[breed]);
        const auto root=pt(f.p,.06f)+pt(f.b)*(.49*u);
        const bool airy=breed==2||breed==4;
        FMovingCast::FInput fall;fall.death=u;fall.cycle=u*2;
        if(tail>.01f)castRig->Draw(FMovingCast::Breed+breed,key,root,wave.facing,tail,silk,dye*.18f,fall);
        const int pieces=effects>.65f?8:4;
        const float radius=FMath::Clamp(f.value,.34f,1.24f);
        for(int j=0;j<pieces;++j){
            const float angle=360.f*j/pieces+(airy?171.f:26.f)*u+breed*23;
            const auto axis=spin(angle).Vector();
            const double lift=airy?1.26*u:(2.7+j%3*.5)*u*tail;
            const auto p=root+axis*(radius*(.27+1.44*u))+FVector::UpVector*(.43*tail+lift);
            const float width=(breed==3?.25f:breed==2?.072f:.14f)*tail;
            Show(Bolt,p,FVector(width,width,width*(breed==0||frozen?3.2:1.6)),dye*.69f,dye*(.43f*tail),FRotator(75+173*u,angle,j*39));
        }
        return;
    }
    const bool beast=type==4||type==6||type==18;
    const bool spirit=type==8||type==11||type==13||type==14||type==17||type==19;
    const bool heavy=type==5||type==12||type==15||type==16;
    const bool bone=type<=2;
    const int rig=MarchRig::index(type);
    const float size=foeScale(type,FMath::Clamp(f.value,.22f,2.5f));
    const float hip=rig<0?.66f:MarchRig::rigs[rig].hip;
    const float x=wave.t/wave.life,y=1-x;
    const float slide=x*(2-x),arc=4*x*y;
    // Use the event itself, not the receiver's effect-queue position, so
    // both clients roll the body to the same side under packet loss.
    const int seed=FMath::FloorToInt(f.p.x*7+f.p.y*13)+type;
    const float side=seed%2?-1.f:1.f;
    const float vanish=frozen?.36f:spirit?.67f:.89f;
    const float fade=1-FMath::SmoothStep(vanish*.34f,vanish,x);
    const auto at=pt(f.p,.04f);
    const auto up=FVector::UpVector;
    const auto force=pt(f.b).IsNearlyZero()?spin(wave.facing+180).Vector():pt(f.b).GetSafeNormal();
    const auto across=FVector::CrossProduct(up,force);
    const auto push=force*size*slide*(frozen?.16:heavy?.27:beast?1.47:.77);
    const auto tone=frozen?ink(0x74dfff):burning?ink(0xff7121):spirit?ink(0x67edbe):
        bone?ink(0xffe4b3):heavy?ink(0xffb155):ink(0xda7547);
    if(fade>.001f){
        // Pivot near the pelvis. Heavy bodies tip late, animals skid and roll,
        // and the shroud of a caster unwinds upwards.
        const float topple=FMath::SmoothStep(0.f,heavy?.63f:.54f,x);
        const auto q=FQuat(across,spirit?-.36f*slide:(heavy?1.47f:beast?.64f:1.93f)*topple)
            *FQuat(force,side*(beast?2.42f:.43f)*slide)
            *spin(wave.facing+(spirit?158:heavy?12:38)*side*slide).Quaternion();
        const double rise=spirit?1.14*slide:(.26-hip)*topple+(heavy?.04:beast?.23:.34)*arc;
        const auto center=at+push+up*((hip+rise)*size);
        const auto origin=center-q.RotateVector(up*(hip*size*fade));
        const auto tint=(frozen?tone:silk)*(.44f+.55f*fade);
        const auto glow=tone*((frozen?.82f:burning?.65f:.31f)*effects*y);
        const int parts=armSocket(type);
        FMovingCast::FInput fall;fall.death=FMath::Min(1.f,x*1.45f);
        const int model=wave.model>=0?wave.model:type==20?FMovingCast::Regent:FMovingCast::Foe+type;
        if(castRig->Draw(model,key,at+push,wave.facing,(model==FMovingCast::Iron?1.f:size)*fade,tint,glow,fall)){
            // Keep the elemental fragments on the original clock below.
        }else if(parts<0){
            Show(Foe+type,origin,size*fade,tint,glow,q.Rotator());
        }else{
            Show(parts,origin,size*fade,tint,glow,q.Rotator());
            for(int j=0;j<2;++j){
                const double sign=j?1.:-1.;
                const auto shoulder=FVector(0,type==9?0.:sign*.286,1.592)*(hip*size*fade);
                const auto arm=FQuat(FVector::ForwardVector,(type==9?1.:sign)*(bone?2.1:.69)*slide);
                const auto offset=bone?(across*sign*.49+up*.26)*(size*arc):FVector::ZeroVector;
                Show(parts+1+j,origin+offset+q.RotateVector(shoulder-arm.RotateVector(shoulder)),
                    size*fade,tint,glow,(q*arm).Rotator());
                const auto leg=q*FQuat(FVector::RightVector,sign*(bone?1.42:.34)*slide);
                const auto knee=center-offset*.61-leg.RotateVector(up*(hip*size*fade));
                Show(Runner+3*rig+1+j,knee,size*fade,tint,glow,leg.Rotator());
            }
        }
    }
    if(effects<=.01f)return;
    if(spirit&&!frozen){
        const auto soul=at+up*(size*(1.11+1.64*slide));
        Show(WardenMask,soul,.51*size*y,tone,tone*(effects*.4f),spin(wave.facing+side*97*slide));
        Show(Glimmer,soul,2.3*size*y,tone*(y*.82f*effects));
    }
    // Small fragments use a gravity arc. Frozen pieces burst outwards,
    // sparks rise through burning enemies and spirits spiral inwards.
    const int n=FMath::Min(12,FMath::CeilToInt(effects*(type>=15?12:frozen?10:7)));
    for(int i=0;i<n;++i){
        const float a=i*2.4f+float(seed%67);
        const auto outward=radial(a,1);
        const auto orbit=spirit&&!frozen?radial(a+side*5*slide,.81f*y):outward*(slide*(.56+.21*(i%5)));
        const double height=burning||(!frozen&&spirit)?.32+slide*(1.21+.43*(i%5)):
            hip*y+(heavy?.34:.65)*arc*(.55+.29*(i%4));
        const auto pos=at+push*.62+(orbit+up*height)*size;
        const double k=size*y*(frozen?.14:heavy?.115:.082);
        const auto rot=FRotator(37*i+side*235*x,FMath::RadiansToDegrees(a),53*i+174*x);
        Show(Bolt,pos,FVector(k,k,k*(frozen?3.:bone?2.4:1.4)),i%3?tone:silk,tone*(effects*y),rot);
    }
}
bool FWindStage::Signature(const FWavelet& piece,float effects)
{
    using namespace flight;
    const auto& f=piece.fx;
    const float t=piece.t,x=t/piece.life,y=1-x;
    const float glow=.58f+.53f*effects;
    const FVector p=pt(f.p,.135f);
    const auto up=FVector::UpVector;
    if(f.kind==SteamBurst||f.kind==StarPrison||f.kind==SoulFire){
        // All three are instantaneous. Trace the host's actual footprint
        // immediately, then let only the fragments and vapour travel.
        const float outer=FMath::Clamp(f.value,.1f,6.f);
        const float heading=FMath::Atan2(f.c.y,f.c.x);
        const float spinDeg=FMath::RadiansToDegrees(heading);
        const float front=1-y*y*y,rise=FMath::Min(1.f,.42f+6*x)*FMath::Min(1.f,2.5f*y);
        const int detail=quality==0||effects<.19f?0:quality==2&&effects>.57f?2:1;
        const auto frost=ink(0x70fff1,1.88f)*glow;
        const auto violet=ink(0xc063ff,2.12f)*glow;
        const auto amber=ink(0xffa739,2.15f)*glow;
        const auto rim=f.kind==SteamBurst?frost:f.kind==StarPrison?violet:amber;
        Show(Edge,p,outer,rim*(y*y*.87f));
        const int field=f.kind==SteamBurst?Vapour:f.kind==StarPrison?Rime:Cinder;
        Show(field,p+up*.06,outer*(.76f+.24f*front),rim*(rise*y*.92f),black,spin(spinDeg+x*(field==Rime?3.f:47.f)));
        if(f.kind==SteamBurst){
            // Fracture the cold outer shell while hot embers rise through it.
            Show(Arc,p+up*.055,outer*.89*front,amber*y,black,spin(spinDeg+82*x));
            const int count=3+detail*2;
            for(int j=0;j<count;++j){
                const float a=heading+UE_TWO_PI*j/count;
                const auto ray=radial(a,outer);
                const auto splinter=p+ray*(front*(.69+.11*(j%3)))+up*(.15+x*y*(3+j%3));
                Show(RimeSpire,splinter,FVector(.143,.151,.67)*y,silk*glow,black,FRotator(-36-172*x,a*57.296,11*j));
                if(effects>.08f){
                    const auto spark=p+ray*(.31*front)+up*(.22+front*(1.3+.38*(j%4)));
                    Show(Bolt,spark,FVector(.077,.077,.21)*y,amber,black,FRotator(-14,a*57.296,0));
                }
                if(detail&&!(j%2)){
                    const auto vapour=p+ray*(.21+.34*x)+up*(.32+1.64*x+.18*(j%3));
                    Show(Vapour,vapour,outer*(.2+.46*x),ink(0xc4f8ff,.84f*y*effects),black,FRotator(28,180+59*x,0));
                }
            }
        }else if(f.kind==StarPrison){
            // Two offset squares close into an eight-pointed ice lattice.
            // The ice tips lean inward, clear of the player at the centre.
            for(int j=0;j<8;++j){
                const float a=heading+j*UE_PI*.25f;
                const auto foot=p+radial(a,outer*.92f);
                const auto next=p+radial(a+UE_PI*.5f,outer*.92f);
                const auto chord=next-foot;
                Show(Ray,(foot+next)*.5,FVector(chord.Size(),.052*y,1),j%2?frost*y:violet*y,black,chord.Rotation());
                if(!detail&&j%2)continue;
                const float height=rise*(j%2?.72f:1.07f);
                const auto tip=foot+up*(height*.76);
                Show(RimeSpire,foot,FVector(.23*rise,.23*rise,1.68*height),silk*glow,black,FRotator(18,a*57.296,0));
                if(detail==2){
                    Show(Bolt,foot+up*(height*.48),FVector(.24*rise,.22*rise,height*.64),violet,black,FRotator(-15,a*57.296,0));
                    Show(Needle,foot,FVector(outer*.23,.102,1)*rise,silk*y,black,spin(a*57.296f));
                }
            }
        }else{
            // Opposite-coloured flames coil around a rising spectral heart.
            const auto heart=p+up*(.41+1.63*front);
            Show(Bolt,heart,FVector(.31,.32,.66)*rise,amber,black,FRotator(13,spinDeg+226*x,0));
            if(detail)Show(Glimmer,heart,1.81*rise,violet*(effects*y*.68f));
            for(int branch=0;branch<2;++branch){
                const auto tone=branch?amber:violet;
                const float a=heading+branch*UE_PI+5.6f*x;
                Show(Arc,p+up*(.1+branch*.08),outer*(.47+.43*y),tone*y,black,spin(a*57.296f));
                for(int j=0;j<2+detail*2;++j){
                    const float tail=j*.13f;
                    const auto pos=p+radial(a-tail*1.74f,outer*(.18f+.46f*y+.26f*tail))
                        +up*(.16+front*(1.89-1.6*tail));
                    const double k=rise*(1-tail);
                    Show(Bolt,pos,FVector(.175,.14,.49)*k,tone,black,FRotator(13,a*57.296,32));
                }
            }
        }
        return true;
    }
    if(f.kind==FrostBreak){
        // Scatter along the recorded incoming heading. No persistent hazard ring.
        const bool shatter=f.c.y<0;
        if(!shatter&&(f.b.x||f.b.y)){
            // A volley has one break event per projectile, without a UID.
            // Keep a small sliver per heading; the damage cue owns the flash.
            if(effects>.08f&&x<.58f){
                const float fade=1-x/.58f;
                const float travel=viewPrefs.reducedMotion?.34f:.3f+.72f*(1-fade*fade);
                const float a=FMath::Atan2(f.b.y,f.b.x);
                const auto tip=p+radial(a,travel)+up*(.84+.36*fade);
                Show(RimeSpire,tip,FVector(.085,.084,.34)*fade,silk*glow,black,FRotator(-54,a*57.296,0));
            }
            return true;
        }
        const float scale=shatter?(.67f+.73f*f.value):.83f;
        // Flash at contact, then split the core. Motion along the incoming
        // ray belongs to flying fragments only, never the target itself.
        if(quality&&shatter)Show(Rime,p+up*.08,1.56f*(1-y*y),ice*(y*.54f));
        if(shatter&&x<.39f)Show(RimeSpire,p,FVector(.32,.36,1.69)*(scale*(1-x/.39f)),silk*glow,black,spin(x*130));
        if(x<.24f)Show(Glimmer,p+up*.84,1.48*scale*(1-x/.24f),silk*(.45f+effects));
        const float heading=FMath::Atan2(f.b.y,f.b.x);
        for(int j=0;j<(effects>.35f&&quality?(shatter?9:6):3);++j){
            const float a=heading+((j*5)%9-4)*.34f;
            const float reach=(1-y*y)*(.49f+.26f*(j%4))*scale;
            const float high=FMath::Max(0.f,.69f+x*(1.95f+.67f*(j%3))*scale-x*x*6.48f);
            if(high>0)Show(RimeSpire,p+radial(a,reach)+up*high,FVector(.118,.125,.46)*(y*scale),
                j%2?silk:silk*1.58f,black,FRotator(367*x+j*53,a*57.3,18));
            if(j<4&&effects>.1f)Show(Needle,p+radial(a,reach*1.27f),FVector(.39,.115,1)*y,
                ink(0xaad9f1,.77f)*y,black,spin(a*57.3f));
        }
        return true;
    }
    if(f.kind==Chain&&f.value>0){
        // Preserve the actual ordered hit list. A new head leaves the last
        // impact as the previous ribbon fades. Never find a new visual target.
        const float age=t-.083f*FMath::Clamp(f.c.x,0.f,11.f);
        if(age<0)return true;
        const float reach=FMath::Clamp(age/.083f,0.f,1.f);
        const float fade=glow*FMath::Min(1.f,(.29f-age)*6);
        auto light=ink(0xa050ff,3.2f)*fade;
        auto spark=ink(0xfffbab,2.4f)*fade;
        float dx=f.b.x-f.p.x,dy=f.b.y-f.p.y;
        float k=FMath::Min(.075f,.4f/FMath::Max(.1f,FMath::Sqrt(dx*dx+dy*dy)));
        V last=f.p;
        Show(Bolt,pt(f.p,.83f),.21*fade,spark);
        for(int i=1;i<=6;++i){
            float a=i/6.f;
            float offset=i==6?0:(i%2?1:-1)*k*(.7f+.3f*FMath::Sin(i+f.p.x));
            V end{f.p.x+dx*a-dy*offset,f.p.y+dy*a+dx*offset};
            float h=FMath::Clamp(reach*6+1-i,0.f,1.f);
            V tip{last.x+(end.x-last.x)*h,last.y+(end.y-last.y)*h};
            Line(last,tip,.19f,.85f,light);Line(last,tip,.065f,.88f,spark);
            last=tip;
            if(h<1)break;
        }
        Show(Bolt,pt(last,.92f),FVector(.30,.30,.52),spark);
        if(reach>=1)for(int j=0;j<4;++j){
            float a=.39f+j*UE_PI*.5f;
            Show(Needle,pt(f.b,.86f)+radial(a,age*3),FVector(.46*fade,.11,1),spark,black,spin(a*57.296f));
        }
        return true;
    }
    if(f.kind==PetStrike){
        // Motion belongs to the pet. The separate Impact supplies the UID.
        const float sweep=viewPrefs.reducedMotion?0.f:92*x-38;
        if(effects>.08f)Show(Slash,pt(f.p,.53f),1.12,ink(0x88ffb9)*effects*y,black,
            spin(deg({f.b.x-f.p.x,f.b.y-f.p.y})+sweep));
        return true;
    }
    if(f.kind==BoneBurst&&f.c.y>0){
        // Each detonation retains its own centre, radius and colour. Leave
        // room above the ground for the victim and the melee warning.
        const auto tone=ink(f.c.x==1?0xc883ff:0x41ffa8)*glow;
        const auto rim=pt(f.p,.048f);
        // A dashed, two-pixel rim at gameplay zoom survives reduced flash.
        Show(Seal,rim,f.value,tone*y);
        if(quality&&effects>.12f)for(int j=0;j<6;++j){
            const float a=j*UE_PI/3+.19f;
            Show(Needle,rim+radial(a,f.value*.91f),FVector(.086*f.value,.076*y,1),
                tone*y,black,spin(a*57.296f));
        }
        if(effects>.12f)for(int j=0;j<3;++j){
            const float a=j*UE_TWO_PI/3+piece.number;
            const float spread=viewPrefs.reducedMotion?.34f:.18f+.61f*(1-y*y);
            Show(Bolt,p+radial(a,spread)+up*(.2+.45*y),FVector(.099,.12,.34)*y,
                j?tone*y:silk*y,black,FRotator(-36,a*57.296,0));
        }
        return true;
    }
    if(f.kind==PetEnd||f.kind==BoneBurst||f.kind==EmberPulse||f.kind==Detonate){
        bool bones=f.kind==PetEnd||f.kind==BoneBurst;
        bool crumble=f.kind==PetEnd;
        const C tint=(bones?(f.c.x==1?ink(0xc883ff,2.15f):ink(0x41ffa8,2.35f)):ink(0xff5718,2.65f))*glow;
        const float outer=crumble?.48f:f.value;
        float d=outer*(1-y*y*y*y);
        if(!crumble){
            if(bones){
                const C rotGreen=ink(0x7aba48,1.37f);
                for(int j=0;j<(quality?7:3);++j){
                    float a=j*2.4f+piece.number;
                    auto mouth=p+radial(a,d*(.25+.09*(j%5)));
                    Show(Vapour,mouth+up*(.14+.61*x),FVector(.42+.6*x,.34+.32*x,.27+.57*x),rotGreen*(.62f*y),black,spin(a*57));
                    Show(RimeSpire,mouth,FVector(.1,.14,.71*y+.1),silk*y,black,FRotator(31,a*57,15));
                }
            }else if(quality)Show(Cinder,p+up*.06,outer,tint*(y*.68f),black,spin(x*33));
            Show(Edge,p,outer,tint*y);
            if(!bones)Show(Arc,p,d,tint*y*.48f);
            if(!bones)Show(Arc,p+up*.11,d*.86,tint*y,black,spin(-90*x));
            if(bones){
                // The rune sits at the actual blast limit, distinct from a minion fading out.
                Show(Ring,p+up*.08,outer,tint*y*.83f);
                if(quality>0)for(int j=0;j<6;++j){
                    float a=j*UE_PI/3+.19f;
                    Show(Needle,p+up*.15+radial(a,outer*.84),FVector(outer*.32,.19*y,1),tint*y,black,spin(a*57.296f));
                }
                const auto skull=p+up*(1.1+x*1.7);
                Show(Bolt,skull,FVector(.77*y,.9*y,.96*y),ink(0xe2ffed)*y);
                Show(Bolt,skull-up*(.23*y)+FVector(-.35*y,0,0),FVector(.24*y,.37*y,.34*y),tint*y);
                for(int side:{-1,1})Show(Bolt,skull+FVector(.46*y,side*.30*y,.18*y),.222*y,ash,tint*.076f);
            }else Show(Bolt,p+up*(.48*y),FVector(.88*y,.88*y,1.8*y),tint*y);
        }
        for(int j=0;j<(crumble?7:bones?12+4*quality:8);++j){
            float a=j*2.4f+.5f*piece.number;
            auto at=p+radial(a,d*(.42+.16*(j%4)));
            float height=crumble?1.24f*(1-x*x):x*y*(j%2?5.f:2.8f);
            Show(Bolt,at+up*height,FVector(.104*y,.101*y,.56*y),j%2?tint:(bones?silk:gold),black,FRotator(bones?460*x:16,a*57,0));
            if(!crumble&&j%2==0)Show(Needle,p+radial(a,d*.59),FVector(d*.39,.12*y,1),tint*y,black,spin(a*57.296f));
        }
        return true;
    }
    if(f.kind!=PowerWave)return false;
    int source=int(f.c.x)-1;
    float radius=f.value;
    // Friendly heat stays amber. Saturated red belongs to enemy damage.
    const auto accent=(source==0?ice:source==1?ink(0xffa45c,1.7f):source==3?ink(0xcaa4ff,1.6f):
        source==4?gold:source==5?ink(0xff9035,2.1f):source==6?ink(0x91dcff,1.8f):
        source==7?ink(0xba6eff,2.2f):ink(0x6bffbb,2))*glow;
    // The full-size outline is the simulation footprint. Only interior accents move.
    if(radius>0&&source>=0&&quality&&(source!=6||f.c.y<0)){
        const int sigil=source==6||source==3?Rime:source==5||source==1?Cinder:Oath;
        const float fill=radius>6||source==4?.12f:.30f;
        Show(sigil,p+up*.062,radius,accent*(y*fill*effects),black,spin(sigil==Rime?0.f:x*24));
    }
    if(radius>0)Show(Edge,p,radius,accent*(.22f+.78f*y));
    if(f.c.y<0){
        // Shift, never the sustained right-click blizzard. Shards at actual
        // contact positions arrive as separate FrostBreak events from the host.
        auto tone=(source==6?ice:source==1?gold:accent)*glow;
        if(radius>0){
            float front=radius*(1-y*y*y*y);
            for(int j=0;j<8;++j){
                const float a=j*UE_PI*.25f;
                auto at=p+radial(a,front*.91f)+up*(.06f+x*y*.38f);
                Show(Needle,at,FVector(radius*.14f,.105f*y,1),tone*y,black,spin(57.296f*a));
                if(source==6){
                    const float rise=y*FMath::Min(1.f,.6f+x*9);
                    const auto foot=p+radial(a,front*.65f);
                    Show(RimeSpire,foot,FVector(.33,.24,1.58)*rise,silk*glow,black,FRotator(-29,a*57.296,0));
                    Show(RimeSpire,at,FVector(.19,.15,.93)*rise,silk*glow,black,FRotator(-53,a*57.296,0));
                    if(quality)Show(Glimmer,at,2.1*rise,tone*(.3f*y));
                }
                if(source==1||source==7){
                    // Draw toward the caster for the pull or a reaping cut.
                    const auto sweep=p+radial(a,radius*y*.84f)+up*(.23+x*y*1.8);
                    Show(source==7?SoulRibbon:Plume,sweep,FVector(1.08,.66,1.39)*y,tone,black,
                        FRotator(source==7?18:74,a*57.296+180,27));
                }
                if(source==4&&j%2==0){
                    Show(Plume,at+up*(1.2*x),FVector(.86,1.19,1.57)*y,gold,black,FRotator(-24,a*57.296,8));
                }
            }
        }
        Show(Arc,p+up*(.48+x),.94f*y,tone*y,black,spin(230*x));
        return true;
    }
    if(source==6){
        // Fractured floor, crown of crystal, snap and falling slivers.
        // Leave the central target and its wind-up readable during each beat.
        const float bearing=FMath::Atan2(f.p.y-f.b.y,f.p.x-f.b.x);
        const int facets=effects>.5f&&quality?7:4;
        if(effects>.08f)Show(Rime,p+up*.016,radius,accent*(.25f*effects*y),black,spin(bearing*57.296f));
        for(int i=0;i<facets;++i){
            const float a=i*UE_TWO_PI/facets+bearing;
            const float age=FMath::Clamp((x-.023f*(i%4))*1.12f,0.f,1.f);
            if(age<=0||age>=1)continue;
            const float rise=FMath::SmoothStep(0.f,.24f,age)*(1-FMath::SmoothStep(.39f,.64f,age));
            const float split=FMath::Clamp((age-.34f)/.66f,0.f,1.f);
            const auto root=p+radial(a,radius*(.70f+.052f*(i%4)));
            if(rise>.001f){
                float h=rise*(1.22f+.45f*(i%3))*(.26f+.58f*effects);
                float w=h*.233f;
                Show(RimeSpire,root,FVector(w,w,h),silk*glow,black,FRotator(-18,a*57.296,0));
                if(effects>.5f){
                    Show(RimeSpire,root+radial(a+.72f,w*.69f),FVector(w*.8,w*.7,h*.73),silk,black,
                        FRotator(-39,a*57.296+26,0));
                    Show(Vapour,root+up*.29,1.51*rise,accent*(.46f*effects*y),black,spin(a*57.296f));
                }
            }
            if(split>0&&effects>.12f&&!viewPrefs.reducedMotion){
                for(int j=0;j<(effects>.34f?3:1);++j){
                    const auto spray=root+radial(a+(j-1)*1.27f,split*(.82f+.22f*j));
                    float z=.86f+split*(1.99f+.88f*j)-5.f*split*split;
                    if(z>.05f)Show(RimeSpire,spray+up*z,FVector(.161,.16,.63)*(1-split),silk*glow,black,
                        FRotator(276*split+76*j,a*57.296,33*j));
                }
            }
        }
        return true;
    }
    if(source==5||source==7){
        for(float j:{-1.f,1.f}){
            const float reach=radius*(source==7?y:.53f+.47f*x);
            // During a nearby warning these arcs pass *under* the damage
            // outline. Never scale the blade's depth by the spell radius.
            const bool edgeOnly=effects<.46f||(source==7&&x>.38f);
            const auto centre=edgeOnly?p-up*.038:p+up*(.31+j*.17);
            Show(source==7&&!edgeOnly?Glaive:Slash,centre,FVector(reach,reach,edgeOnly?.1:1.),
                accent*y*(source==7?.68f:1.f),black,spin(j*(35+260*x)));
        }
        if(source==7&&effects>.46f){
            Show(WardenMask,p+up*(.28+.61*x),.78*y,ash,accent*.14f,spin(180+32*y));
            for(int j=0;j<3;++j){
                const float a=UE_TWO_PI*j/3+3*x;
                Show(SoulRibbon,p+radial(a,.61f*radius*y)+up*(.15+.61*x),FVector(.76,.63,.62)*y,silk,black,
                    FRotator(21,a*57.296+141,28));
            }
        }
        return true;
    }
    if(source==0||source==4||source==8){
        const int count=source==8?5:source==4&&effects<.46f?4:8;
        // The persistent aura already carries a seal for the paladin.
        if(source!=4)Show(Seal,p,radius,accent*y,black,spin(70*x));
        for(int i=0;i<count;++i){
            float a=i*2*UE_PI/count;
            auto at=p+radial(a,radius*(source==4?.67+.12*x:.7+.3*x));
            if(source==4)Show(Needle,at,FVector(.19*radius,.071*y,1),accent*y,black,spin(a*57.296));
            else Show(Bolt,at+up*(x*y*3),FVector(.12,.29,1.4*y),accent*y,black,spin(a*57.296));
        }
        return true;
    }
    return false;
}
