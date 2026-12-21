// Real pieces from the Blender workshop. Damage and collision limits remain
// in Flight.cpp. No mesh in these batches can block a step, pet or shot.
void FWindStage::InitChapters(AActor* scene){
    auto mount=[&](FSilk& layer,const FString& code,bool fixed){
        const FString name=TEXT("P_")+code;
        auto* asset=LoadObject<UStaticMesh>(nullptr,*(sillage::workshop::fleet(name)+name+TEXT(".")+name));
        if(!asset)return false;
        auto* item=NewObject<UInstancedStaticMeshComponent>(scene);
        item->SetMobility(EComponentMobility::Movable);
        item->SetStaticMesh(asset);
        item->SetCanEverAffectNavigation(false);
        item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        item->SetCastShadow(false);
        item->SetNumCustomDataFloats(6);
        if(fixed)item->SetCullDistances(0,7200);
        scene->AddInstanceComponent(item);
        item->RegisterComponent();
        layer.Mesh=item;
        return true;
    };
    for(int n=0;n<Glyphs;++n)if(flight::arcStoneActive(n)){
        ++arcExpected;
        if(mount(arcMeshBatches[n],FString::Printf(TEXT("arcF%02d"),n),false))++arcLoaded;
    }
    int terrainCount=0;
    for(int index=0;index<flight::ChapterEntries;++index)if(flight::chapterActive(index)){
        for(int k=0;k<LandPieces;++k){
            ++terrainCount;
            if(mount(district[index*LandPieces+k],FString::Printf(TEXT("arcD%02d%c"),index+1,'A'+k),true))++landLoaded;
        }
    }
    arcReady=arcLoaded==arcExpected;
    UE_LOG(LogTemp,Display,TEXT("ChapterArt signs=%d/%d landmarks=%d/%d"),arcLoaded,arcExpected,landLoaded,terrainCount);
}
void FWindStage::Piece(int number,FVector at,FVector scale,C colour,C bias,FRotator rotation){
    if(number<0||number>=Glyphs||!arcMeshBatches[number].Mesh||scale.GetMin()<=.0001)return;
    auto& layer=arcMeshBatches[number];
    layer.Poses.Emplace(rotation,at*100,scale);
    layer.Dye.Append({colour.R,colour.G,colour.B,bias.R,bias.G,bias.B});
}
namespace {
bool frozenMark6(int glyph){
    return glyph==23||glyph==31||glyph==33||glyph==57||glyph==58;
}
bool graveMark6(int glyph){
    return glyph==0||glyph==20||glyph==25||glyph==42||glyph==50;
}
struct FStrikeDye {
    C earth,edge,bone,glint;
    // The actual boundary is a chipped stone seam, never a second,
    // approximate range. The accessibility option keeps the bright rails.
    C seam(const sail::Readability& prefs,int glyph,float remaining)const{
        if(prefs.hazardContrast||prefs.palette)return edge;
        const C material=frozenMark6(glyph)?ink(0x86dbdf):graveMark6(glyph)?ink(0xcd9e79):ink(0xe18955);
        const float beat=remaining<=.23f?.59f:.21f;
        return material*(prefs.reducedFlash?.46f:.58f)+edge*beat;
    }
    explicit FStrikeDye(const sail::Readability& prefs,float remaining,bool active=false,bool pull=false){
        const bool closing=remaining<=.23f;
        const float level=prefs.reducedFlash?.81f:1.f;
        const C warm=prefs.palette?ink(prefs.warningColor()):ink(0xffa54a);
        const C danger=prefs.palette?ink(prefs.dangerColor()):ink(0xf54032);
        const C amber=pull?ink(0xbe98f9):active?danger:closing?warm:danger;
        earth=ink(0x22172a,.52f);
        edge=amber*((prefs.hazardContrast?1.92f:1.46f)*level);
        glint=ink(prefs.hazardContrast?0xffffff:0xffedba,level*(closing?1.18f:.81f));
        bone=(active?danger*.56f+silk*.56f:silk*.91f+amber*.39f)*level;
    }
};
}
// Flatten the projection of tall relief near every player. The damage
// footprint and the last movement cue below their feet are left intact.
double FWindStage::ReliefRoom(FVector foot)const{
    double d2=8.;
    for(int k=0;k<courtCount6;++k)
        d2=FMath::Min(d2,(foot+FVector(.43,0,0)-courtFeet6[k]).SizeSquared2D());
    return .265+.735*FMath::SmoothStep(.36,3.57,d2);
}
void FWindStage::Circular(V at,float radius,float remaining,float duration,int glyph,int kind,float strength){
    using namespace flight;
    const bool pull=kind==Vortex,well=kind==Drain;
    const bool active=well&&remaining<=0;
    const FStrikeDye hue(viewPrefs,remaining,active,pull);
    const bool reduced=viewPrefs.reducedMotion!=0;
    const float progress=FMath::Clamp(1-remaining/FMath::Max(.016f,duration),0.f,1.f);
    const float guard=FMath::Clamp(radius,.43f,2.7f);
    const float cue=FMath::SmoothStep(0.f,.91f,progress);
    const float lift=.19f+.81f*cue;
    const float z=pull?.047f:.133f;
    const auto pivot=pt(at,z);
    // The lip never grows outwards. The teeth stand up in place. A spent
    // stroke has no lip, including during its impact animation.
    const auto rim6=hue.seam(viewPrefs,glyph,remaining);
    const bool relief6=!viewPrefs.hazardContrast&&!viewPrefs.palette;
    const float ridge6=relief6?(pull?.36f:remaining<=.23f?.73f:.47f):1.f;
    Piece(61,pivot,FVector(radius,radius,pull?.42f:.84f),rim6*ridge6,black,spin(glyph*17));
    if(relief6&&!pull&&radius>.9f){
        // The ground breaks towards the interior. A rock is bounded by
        // half its scale on either axis, so it cannot widen the live rim.
        const int breaks6=quality?7:4;
        for(int k=0;k<breaks6;++k){
            const float angle6=glyph*.43f+(k+.22f*FMath::Sin(k*4.1f))*UE_TWO_PI/breaks6;
            const double size6=guard*(.18+.082*FMath::Cos(k*3.4+glyph));
            const auto lip6=pivot+radial(angle6,radius-float(size6*.58));
            const double height6=(.16+lift*.83)*ReliefRoom(lip6);
            Piece(65,lip6,FVector(size6*.83,size6,size6*height6),rim6,black,spin(angle6*57.29578f));
        }
    }
    if(viewPrefs.hazardContrast){
        Show(Edge,pivot+FVector(0,0,.088),radius,hue.glint);
        Show(Ring,pivot+FVector(0,0,.083),radius*.956,hue.earth);
    }
    if(pull){
        const int n=quality?8:5;
        const float travel=reduced?.62f:FMath::Frac(remaining*1.214f);
        for(int k=0;k<n;++k){
            const float a=k*UE_TWO_PI/n;
            const auto v=radial(a,radius*(.18f+.68f*travel));
            const float s=FMath::Min(1.38f,.263f*radius);
            Piece(64,pivot+v,FVector(s,s*.79,.44),hue.edge,black,spin(a*57.29578f+180));
            if(quality)Piece(glyph,pivot+radial(a,radius*.843f),FVector(.59,.59,.31),hue.bone,black,spin(a*57.29578f));
        }
        return;
    }
    const bool tomb=graveMark6(glyph);
    const bool iceBloom=frozenMark6(glyph);
    const C material6=iceBloom?ink(0x9fe9ff,1.15f):hue.bone;
    // Chosen study at its authored proportions. Only the height reacts
    // to the countdown. Cap the diameter on very large effects, retaining
    // the exact simulation radius for the seam.
    const int model6=glyph>=0&&glyph<61?chapter_art::Arrangement[glyph]:-1;
    const int layout6=model6<0?0:model6;
    const bool crown6=layout6==2;
    const int n=crown6?6:layout6==1?2:4;
    const float turn6=crown6?.272f:layout6==1?.829f:0.f;
    const float reach6=(crown6?1.017f:layout6==1?.679f:.893f)/1.417f;
    const float twist6=crown6?90.f:layout6==1?0.f:180.f;
    const float s=FMath::Min(1.4f,FMath::Min(radius,guard)*(crown6?.568f:layout6==1?1.13f:.76f)/1.417f);
    for(int j=0;j<n;++j){
        const float a=j*UE_TWO_PI/n+turn6;
        const auto q=radial(a,radius*reach6);
        const float yaw=a*57.29578f+twist6;
        const float stagger=.82f+.18f*FMath::Sin(j*3.74f);
        const float uncurl=(iceBloom||tomb)?.15f+.85f*FMath::SmoothStep(.32f,.94f,progress):lift;
        const float rise=active?.77f:(reduced?.72f:uncurl)*stagger;
        const double space6=ReliefRoom(pivot+q);
        if(tomb||iceBloom){
            const float crust=reduced?.89f:.42f+.58f*FMath::SmoothStep(0.f,.48f,progress);
            const int bed6=tomb?66:68;
            Piece(bed6,pivot+q-FVector(0,0,.029),FVector(s*crust,s*.83,s*(tomb?.49:.19)*space6),
                tomb?hue.bone:material6,black,spin(yaw+13*j));
        }
        Piece(glyph,pivot+q,FVector(s,s,s*rise*space6*1.49),material6,active?hue.edge*.14f:black,FRotator(-9+9*rise,yaw,0));
        if(quality&&strength>.14f&&radius>1.57f){
            Piece(65,pivot+radial(a+.24f,.79f*radius),FVector(s*.44,s*.36,s*rise*.63),hue.bone,black,spin(yaw+32.f));
        }
    }
    if(crown6){
        const double core6=FMath::Min(double(radius),double(guard))*.76/1.417;
        Piece(glyph,pivot,FVector(core6,core6,core6*(active?.72:lift)*ReliefRoom(pivot)),
            material6,black,spin(-42.0));
    }
    if(tomb||well||kind==Mine){
        const float u=FMath::Min(guard*.57f,1.22f);
        const int stone=tomb?66:well?glyph:65;
        Piece(stone,pivot,FVector(u,u,u*(.086+lift*.91)*ReliefRoom(pivot)),hue.bone,hue.edge*.052f,FRotator(reduced?0:11*cue,23*glyph,0));
    }
    // The last common beat is a distinct shape even in greyscale.
    if(remaining<=.23f&&!active){
        const int beats=4;
        const float span6=FMath::Min(guard,radius)*.71f/1.36f;
        for(int k=0;k<beats;++k){
            const float a=k*UE_HALF_PI;
            Piece(72,pivot+radial(a,radius*.7f/1.36f)+FVector(0,0,.052),
                FVector(span6,span6,span6*.59*ReliefRoom(pivot)),hue.glint,black,spin(57.29578f*a));
        }
        if(!crown6){
            const double chip6=FMath::Min(radius,guard)*1.28/1.36;
            Piece(65,pivot,FVector(chip6,chip6,chip6*.64*ReliefRoom(pivot)),hue.bone,black,spin(0));
        }
    }
}
void FWindStage::Channel(V a,V b,float radius,float remaining,float duration,int glyph,bool charge){
    const auto span=pt(b)-pt(a);
    const float distance=float(span.Size());
    if(distance<.016f){
        Circular(a,radius,remaining,duration,glyph,flight::Beam,1);
        return;
    }
    const auto aim=span/distance;
    const auto across=FVector(-aim.Y,aim.X,0);
    const auto heading=aim.Rotation();
    const auto heel=pt(a,.142f);
    const bool close=remaining<=.23f,reduced=viewPrefs.reducedMotion!=0;
    const FStrikeDye hue(viewPrefs,remaining);
    const bool followUp6=!charge&&flight::delayedMiddle(glyph,duration);
    const bool waiting6=followUp6&&remaining>flight::FuneralDelay;
    const float interval6=followUp6?flight::FuneralDelay:duration;
    const float progress=FMath::Clamp(1.f-remaining/FMath::Max(.01f,interval6),0.f,1.f);
    const C boundary6=hue.seam(viewPrefs,glyph,remaining);
    const bool iceBloom=frozenMark6(glyph),tomb=graveMark6(glyph);
    const C material6=iceBloom?ink(0xb8ebff,1.3f):hue.bone;
    const bool accent6=viewPrefs.hazardContrast||viewPrefs.palette;
    const C end6=accent6?boundary6:boundary6*(close?.57f:.32f);
    if(accent6){
        Piece(63,heel+span*.5,FVector(distance,radius,.67),boundary6,black,heading);
    }else{
        // Only the raised, separated tips catch light at full radius.
        // Keep a dark footprint beneath them, so a long attack is legible
        // on snow as well as on peat. The sweep climbs inside the limit.
        const int tiles6=FMath::Clamp(FMath::CeilToInt(distance/1.72f),1,quality?17:9);
        double from6=0;
        for(int k=0;k<tiles6;++k){
            const double shift6=.193*FMath::Sin(k*2.47+glyph);
            const double endAt6=k+1==tiles6?1.:(k+1+shift6)/tiles6;
            const double base6=(from6+endAt6)*.5;
            const double length6=distance*(endAt6-from6);
            const double crest6=waiting6?0.:reduced?.63:1.-FMath::SmoothStep(.02,.23,FMath::Abs(base6-progress));
            const auto root6=heel+span*base6;
            const double wedge6=length6*(.268+.57*shift6+.156*crest6);
            const C cut6=hue.earth+boundary6*(close?.072f:.031f);
            Piece(63,root6,FVector(length6,radius,.27),cut6,black,heading);
            const double pulse6=.446+.226*crest6+(close?.21:0.);
            Piece(63,root6+aim*(length6*shift6)+FVector(0,0,.019),
                FVector(wedge6,radius,.86+crest6),boundary6*float(pulse6),black,heading);
            if(waiting6){from6=endAt6;continue;}
            for(int side6:{-1,1}){
                const bool high6=(side6==1)==bool((glyph+k)&1);
                if(!high6&&!quality)continue;
                const double size6=FMath::Min(double(radius)*.77,length6*(high6?.68:.44));
                const auto rock6=root6+across*(side6*(radius-.53*size6))+aim*(side6*length6*.15);
                const double depth6=(high6?.57+crest6*1.43:.37+crest6*.58)*ReliefRoom(rock6);
                Piece(65,rock6,FVector(size6,size6*.81,size6*depth6),
                    (iceBloom?material6:boundary6)*(high6?1.f:.61f),black,spin(heading.Yaw+side6*41.));
            }
            from6=endAt6;
        }
    }
    Piece(62,heel,FVector(radius,radius,.81),end6,black,spin(heading.Yaw+180));
    Piece(62,heel+span,FVector(radius,radius,.81),end6,black,heading);
    if(viewPrefs.hazardContrast){
        for(int hand:{-1,1}){
            const auto offset=across*(hand*FMath::Max(0.f,radius-.066f));
            Piece(65,heel+offset,FVector(.174,.174,.41),hue.glint,black,heading);
            Show(Ray,heel+span*.5+offset+FVector(0,0,.089),FVector(distance,.113,1),hue.glint,black,heading);
        }
    }
    const float width=FMath::Min(radius,1.25f);
    const int steps=FMath::Clamp(FMath::CeilToInt(distance/(charge?1.21f:1.54f)),1,quality?18:9);
    for(int j=0;j<steps;++j){
        const float u=(j+.5f)/steps;
        const float l=FMath::Min(distance/steps,1.61f);
        const auto centre=heel+span*u;
        if(waiting6){
            // Closed, separated stones instead of hands. Leave both
            // edges and the exact end caps visible, also in low mode.
            if(!quality||j%2==0)
                Piece(66,centre+FVector(0,0,.036),FVector(.74*l,.81*width,.17),material6,black,heading);
            continue;
        }
        const float local6=reduced?.67f:FMath::SmoothStep(.0f,.48f,progress-.46f*u);
        const bool primed=reduced||u<progress;
        const auto tone=primed?hue.glint:material6;
        if(charge){
            Piece(67,centre,FVector(l,width,primed?1.36:.49),tone,black,heading);
            const auto track6=centre+across*(width*(j%2?.51:-.51));
            Piece(glyph,track6,FVector(.79*l,.69*width,width*(.28+.77*local6)*ReliefRoom(track6)),
                material6,black,FRotator(-18*local6,heading.Yaw,0));
            if(quality&&!reduced&&primed){
                const float age=FMath::Clamp(progress-u,0.f,.36f);
                const auto bank=across*((j%2?-1.f:1.f)*radius*.63f);
                Piece(71,centre+bank+FVector(0,0,.46*FMath::Sin(age*8)),FVector(.34,.33,.41),silk,black,heading);
            }
        }else{
            // Slabs emerge in pairs inside the actual flanks, leaving the
            // central gap traversable until its own time runs out.
            const float raised=.22f+.78f*local6;
            const int count=quality&&radius>.72f&&(tomb||iceBloom||radius>1.51f)?2:1;
            // The earth breaks once along the cast, then the hands or
            // spines emerge from it, near end first. Both use the beam axis.
            if(tomb||iceBloom){
                const float crust=reduced?.94f:.38f+.62f*FMath::SmoothStep(0.f,.31f,progress-.24f*u);
                Piece(tomb?66:68,centre-FVector(0,0,.037),FVector(1.02*l,1.73*width*crust,
                    width*(tomb?.61:.25)*crust*ReliefRoom(centre)),material6,black,heading);
            }
            for(int k=0;k<count;++k){
                const float side=count==2?(k?-1.f:1.f):.59f*FMath::Sin(2.39f*j+glyph);
                const auto along=across*(width*.436*side);
                const float stagger6=(j+k)%2?.83f:1.11f;
                const float body6=FMath::Min(l*1.03f,width*(count==2?1.03f:1.42f));
                const float bend6=FMath::Cos(2.47f*j+glyph);
                const float growth6=reduced?.75f:.3f+.7f*FMath::SmoothStep(.05f,.81f,local6);
                const double high6=width*raised*stagger6*ReliefRoom(centre+along)*(iceBloom?1.77:1.39);
                const float pitch6=iceBloom?12.f:reduced?3.f:(1-growth6)*-38.f+5.f*bend6;
                Piece(glyph,centre+along,FVector(body6,body6*growth6,high6),material6,black,
                    FRotator(pitch6,heading.Yaw+side*(tomb?45.f:36.f),reduced?0:side*24*(1-raised)));
            }
        }
        if((close&&(accent6||j%2==0))||(accent6&&j%3==0&&!charge)){
            Piece(64,centre+FVector(0,0,.164),FVector(.58*l,.58*width,.46),close?hue.glint:boundary6,black,heading);
        }
    }
    if(!waiting6){
        const auto signal6=FVector(.783,.783,.783)*FMath::Min(1.,double(width)/.697);
        for(int side6:{-1,1}){
            const double phase6=.5+side6*.397/1.926;
            Piece(69,heel+span*phase6+FVector(0,0,.29),signal6,
                reduced||phase6<progress?hue.glint:material6,black,heading);
        }
    }
}

bool FWindStage::CastGround(const flight::Run& r,const flight::Zone& z,float strength){
    using namespace flight;
    if(!arcReady||!r.campaign.chapter||z.kind==Shrine||z.kind==Sanctuary)return false;
    const int id=chapterGlyph(r.campaign,z.source,z.source<0?0:z.arcRole);
    const float radius=dangerRadius(z);
    if(z.kind==Beam)Channel(z.a,z.b,radius,z.time,z.total,id);
    else Circular(z.a,radius,z.kind==Drain?drainDelay(z):z.time,z.kind==Drain?.75f:z.total,id,z.kind,strength);
    return true;
}
bool FWindStage::CastAhead(const flight::Run& r,int index){
    using namespace flight;
    const auto& e=r.enemies[index];
    if(!arcReady||!r.campaign.chapter||(e.warn<=0&&e.rush<=0))return false;
    const int fixture[]={0,3,4,13,7,14,0,10,6};
    const int glyph=e.breed&&e.breed<=8?fixture[e.breed]:chapterGlyph(r.campaign,e.type,e.arcRole);
    const auto heading=spin(deg(e.dir));
    if(e.warn>0&&windingFen(r.act)&&e.type==5&&e.elite<0&&!e.arcRole){
        if(e.chill<=0&&e.burn<=0){
            const float yaw=FMath::DegreesToRadians(float(heading.Yaw));
            for(int k=-3;k<=3;++k){
                const float a=yaw+k*.371f;
                Piece(5,pt(e.p,.175f)+radial(a,e.r+.43f),FVector(.29,.49,.74),ink(0x95eeff,1.52f),black,spin(a*57.29578f));
            }
        }
        return true;
    }
    if(const int rays=drawnBows(r.act,e)){
        for(int i=0;i<rays;++i){
            const auto path=arrowPath(r.act,e,i);
            if(path.distance>.35f)Channel(e.p,path.end,ArrowReach+.18f,e.warn,e.type==2?.72f:.94f,e.type?e.type:2);
        }
        return true;
    }
    const V goal{e.p.x+e.clock*e.dir.x,e.p.y+e.clock*e.dir.y};
    if(e.breed==1){Channel(e.p,goal,TrapCord,e.warn,1.04f,glyph);return true;}
    if(e.breed==3||e.breed==7){
        // A leap is harmless in flight. Its pool starts after its own
        // three-quarter second fuse, drawn by CastGround on landing.
        if(e.warn>0)Circular(goal,e.breed==3?TrapFall:2.25f,e.warn+(e.breed==7?.75f:0.f),
            e.breed==3?.94f:1.79f,glyph,e.breed==3?Blast:Drain,1.f);
        return true;
    }
    if(e.rush>0){
        const float duration=e.breed==8?.8f:e.breed==2?.97f:e.type==1?.57f:e.type==12?.68f:1.03f;
        const V end=chargeEnd(r,index);
        Channel(e.p,end,e.r+BodyReach,e.warn,duration,glyph,true);
        if(e.warn<=0&&quality&&!viewPrefs.reducedMotion){
            const auto tail=heading.Vector();
            for(int i=0;i<3;++i){
                const auto along=pt(e.p,.06f)-tail*(e.r+.315*i);
                Piece(65,along+FVector(0,0,.079*i),FVector(.229,.219,.31),silk,black,heading);
                Piece(71,along,FVector(.43,.419,.59),silk,black,heading);
            }
        }
        return true;
    }
    if(e.breed==5||e.breed==6||e.breed==4||e.elite==3){
        // Protection and relocation are not damaging lanes.
        const bool moving=e.elite==3;
        const auto base=pt(moving?goal:e.p,.092f);
        for(int k=0;k<3;++k){
            const float a=k*UE_TWO_PI/3;
            Piece(moving?72:glyph,base+radial(a,e.r*.92f),FVector(.51,.51,.63),ice*.73f,black,spin(a*57.29578f));
        }
        return true;
    }
    return true;
}
bool FWindStage::ReleaseShot(const flight::Run& r,const flight::Shot& shot){
    using namespace flight;
    if(!arcReady||!r.campaign.chapter)return false;
    const float radius=ArrowReach+shot.r;
    const int glyph=chapterGlyph(r.campaign,shot.source,shotRole(shot));
    const auto heading=spin(deg(shot.vel));
    const auto p=pt(shot.p,.58f);
    const FStrikeDye hue(viewPrefs,0);
    Piece(61,pt(shot.p,.142f),FVector(radius,radius,.41),hue.seam(viewPrefs,glyph,0),black,heading);
    Piece(69,p,FVector(1.3,1.11,1.09)*radius,hue.edge,black,heading);
    if(viewPrefs.hazardContrast)Show(Edge,pt(shot.p,.211f),radius,hue.glint);
    const bool bolt=shot.source==2||shot.source==9;
    Piece(glyph,p-FVector(0,0,bolt?.116:.163)-heading.Vector()*.191,
        FVector(1.49,1.06,1.24)*radius,hue.bone,black,heading);
    if(quality&&!viewPrefs.reducedMotion){
        const auto back6=heading.Vector();
        const double tail6=FMath::Min(1.0,double(radius)*1.31);
        for(int k=0;k<4;++k){
            const double chip6=tail6*(.7-.067*k);
            Piece(65,p-back6*((.49+.266*k)*tail6)-FVector(0,0,.172-.028*k),
                FVector(chip6),hue.bone,black,heading);
        }
    }
    return true;
}
bool FWindStage::Shatter(const flight::Run& r,const FWavelet& w,float strength){
    using namespace flight;
    if(!arcReady||!r.campaign.chapter||w.fx.attack>4)return false;
    const auto& f=w.fx;
    const int id=chapterGlyph(r.campaign,int(f.c.x),int(f.attack)-1);
    const bool reduced=viewPrefs.reducedMotion!=0,beam=f.c.y==float(Beam);
    const auto axis=beam?pt(f.b)-pt(f.p):FVector::ZeroVector;
    const auto heading=axis.Rotation();
    const float progress=FMath::Clamp(w.t/w.life,0.f,1.f);
    const float weight=1-progress;
    const float crest=reduced?.56f:4.f*progress*weight;
    const int count=beam?FMath::Clamp(int(axis.Size()/1.47),2,quality?16:5):quality?7:4;
    const float radius=FMath::Min(1.47f,f.value);
    const C light=ink(0xffdec8,viewPrefs.reducedFlash?.67f:1.06f);
    // Only chips and ash after contact. Never recreate the live boundary.
    for(int k=0;k<count;++k){
        const float a=(k+.41f)*UE_TWO_PI/count;
        const auto ray=beam?axis*((k+.5)/count):radial(a,f.value*(.34f+(reduced?0:.54f*progress)));
        const auto q=pt(f.p,.114f)+ray;
        const auto yaw=beam?heading:spin(a*57.29578f);
        const auto size=FVector(.61,.61,1.31*crest+.085)*(weight*radius);
        if(progress<.72f)Piece(id,q,size,light,black,yaw);
        if(quality&&strength>.13f){
            const auto toss=FVector(0,0,crest*(.34+.137*(k%4)))+radial(a,reduced?0:.519f*progress);
            const auto roll=reduced?yaw:FRotator(progress*144,yaw.Yaw,k*67);
            Piece(65,q+toss,FVector(.63,.53,.82)*weight,light,black,roll);
        }
    }
    return true;
}
