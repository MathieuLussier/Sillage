// All dimensions are in game metres. These are instances of the ten
// authored Blender modules. Navigation still reads the simulation footprints.
namespace {
struct FDistrictLight {int abyss,edge,bed,ridge,trail,trim;float gain[3];};
constexpr FDistrictLight DistrictLight[]={
    {0x142730,0x2c605b,0x274538,0x507438,0x96754a,0xa3ffcf,{.00f,.04f,.01f}},
    {0x14243b,0x245b67,0x265248,0x577650,0x927449,0x7ddaf4,{.00f,.03f,.06f}},
    {0x201f33,0x415065,0x4c3b30,0x796141,0xa98152,0xeed88b,{.05f,.02f,.01f}},
    {0x211629,0x644039,0x4d352c,0x915031,0xb58a52,0xf5bd58,{.10f,.04f,-.02f}},
    {0x101e2c,0x3b4456,0x354051,0x635654,0x9b7d60,0xdb9d63,{.03f,.01f,.08f}},
    {0x19162b,0x423454,0x464159,0x675570,0x908778,0x8cffe4,{.07f,-.01f,.09f}},
    {0x102743,0x376883,0x536a86,0x92afbe,0xbdbcb2,0x91fafa,{-.03f,.06f,.12f}},
    {0x231926,0x5b3234,0x3d3d4c,0x78513d,0xab7544,0xffc767,{.09f,.02f,-.01f}},
    {0x181731,0x493465,0x392c58,0x6c5081,0x8c7892,0x86fcf0,{.03f,.02f,.12f}},
    {0x381d27,0x913729,0x39303b,0x67423c,0x98624b,0xef8744,{.12f,-.01f,.00f}},
    {0x22192a,0x6f3333,0x393345,0x64444b,0x8b705b,0xd6a363,{.08f,-.02f,.04f}},
    {0x101529,0x333059,0x343258,0x5a4e7e,0x7e7ba2,0xbd9ce5,{-.01f,.03f,.12f}}
};
static_assert(UE_ARRAY_COUNT(DistrictLight)==flight::ChapterEntries);
static int terrainStudy(const flight::Run& run){
    const int code=run.campaign.place();
    return flight::chapterActive(code)&&flight::province(run.act)==code?code:-1;
}
static bool inDangerSight(const flight::Run& run,FVector foot,double span){
    // Conservative envelope of the foreground seen from our isometric eye.
    // Only near-camera decorations enter this loop. Ignore friendly trails.
    if((foot-pt(run.p)).SizeSquared2D()>34.*34.)return false;
    const FVector sample=foot+FVector(2.1,0,0);
    for(int k=0;k<run.nZones;++k){
        const auto& z=run.zones[k];
        if(z.kind==flight::Sanctuary||z.kind==flight::Shrine)continue;
        const FVector a=pt(z.a),b=z.kind==flight::Beam?pt(z.b):a;
        const FVector delta=b-a;
        const double u=FMath::Clamp(FVector::DotProduct(sample-a,delta)/FMath::Max(.001,delta.SizeSquared2D()),0.,1.);
        if((sample-a-u*delta).SizeSquared2D()<FMath::Square(span+flight::dangerRadius(z)+1.35))return true;
    }
    for(int k=0;k<run.nShots;++k){
        const auto& s=run.shots[k];
        if(s.hostile&&(sample-pt(s.p)).SizeSquared2D()<FMath::Square(span+s.r+2.27))return true;
    }
    return false;
}
}
bool FWindStage::AvailableLand(int index)const{
    if(!flight::chapterActive(index))return false;
    for(int i=0;i<LandPieces;++i)if(!district[index*LandPieces+i].Mesh)return false;
    return true;
}
void FWindStage::Landmark(int index,int piece,FVector position,FVector scale,FRotator rotation,C tint){
    if(!flight::chapterActive(index)||piece<0||piece>=LandPieces||scale.GetMin()<=.0001)return;
    auto& layer=district[index*LandPieces+piece];
    if(!layer.Mesh)return;
    layer.Poses.Emplace(rotation,position*100,scale);
    layer.Dye.Append({tint.R,tint.G,tint.B,0.f,0.f,0.f});
}
void FWindStage::Facade(int index,FVector foot,FVector outside,double scale){
    const FVector toward=-outside;
    const auto yaw=toward.Rotation();
    Landmark(index,3,foot,FVector(scale),yaw,silk);
    constexpr double hub[]={4.43,4.43,4.43,5.71,4.91,2.37,4.43,4.91,5.31,4.11,5.96,5.18};
    const bool onRoof=index<3||index==6;
    const auto spindle=foot+(FVector(0,0,hub[index])+toward*(onRoof?2.11:2.67))*scale;
    const double roll=index==3?-38.96-(viewPrefs.reducedMotion?0.:time*19.):0.;
    Landmark(index,7,spindle,FVector(scale*(index==3?1.:.72)),FRotator(onRoof?41.883:0.,yaw.Yaw,roll),silk);
}
void FWindStage::Landmarks(const flight::Run& run,const sail::UI& ui,int index){
    const auto& map=flight::land(run.act);
    const auto up=FVector::UpVector;
    const auto nearby=[&](FVector root,double reach){
        if((root-listener).SizeSquared2D()<reach*reach)return true;
        if(ui.lobby.playing)for(int j=0;j<4;++j)if(ui.lobby.mask&(1<<j))
            if((root-pt(ui.lobby.party[j].pose.p)).SizeSquared2D()<reach*reach)return true;
        return false;
    };
    // The vista sits on a separate shelf beyond the far edge of the
    // last clearing. The column's local axes face back toward the road.
    const auto shelf6=pt(map.sites[4].p)+FVector(map.sites[4].radius+6.45,0,-.44);
    if((shelf6-listener).SizeSquared2D()<43.*43.&&flight::chapterStageOf(index)<=chapter_art::Stage){
        const double unit6=.56;
        Landmark(index,8,shelf6-up*.11,FVector(2.64,3.14,1.09),spin(180),ink(DistrictLight[index].bed));
        for(const auto& mod6:chapter_art::Vista){
            if(mod6.site!=index||(!quality&&mod6.part==6))continue;
            const auto point6=shelf6+FVector(-mod6.x,-mod6.y,mod6.z)*unit6;
            const auto orientation6=FRotator(mod6.pitch,mod6.yaw+180.,mod6.roll);
            Landmark(index,mod6.part,point6,FVector(mod6.sx,mod6.sy,mod6.sz)*unit6,orientation6,silk);
        }
    }
    if(index>=3){
        const auto glow6=ink(DistrictLight[index].trim);
        const auto gate6=pt(flight::Portcullis);
        // Keep the playable gap exact even when the gate obstructs the
        // camera. Each regional wall segment spans four metres along Y.
        if((gate6-listener).SizeSquared2D()<42.*42.){
            for(int s:{-1,1}){
                for(int j=0;j<3;++j){
                    const auto root6=gate6+FVector(0,s*(flight::GateHalfWidth+2.+4.*j),-.08);
                    const bool trim6=nearby(root6+FVector(1.6,0,0),4.7)||inDangerSight(run,root6,2.53);
                    Landmark(index,5,root6,FVector(flight::WallDepth/.55,4./5.4,trim6?.31:1.13),spin(180),silk);
                }
                const auto buttress6=gate6+FVector(0,s*13.68,-.19);
                const bool trim6=nearby(buttress6+FVector(2.6,0,0),4.12)||inDangerSight(run,buttress6,1.3);
                Landmark(index,2,buttress6,FVector(1.,1.,trim6?.16:1.36),spin(180),silk);
            }
        }
        // Keep upper scenery clear of the walking plane and the view of
        // moving hazards. The two resident models alternate along the bank.
        for(const auto& plant6:outerBank6){
            const auto root6=plant6.root;
            if((root6-listener).SizeSquared2D()>42.*42.)continue;
            const bool tall6=plant6.piece<2;
            if(tall6&&(nearby(root6+FVector(3.15,0,0),5.54)||inDangerSight(run,root6,3.28)))continue;
            if(plant6.piece==6&&!quality)continue;
            Landmark(index,plant6.piece,root6,FVector(plant6.size),spin(plant6.yaw),silk);
        }
        for(int j=0;j<flight::supplyCount(run.act);++j){
            const auto base6=pt(flight::supplyAt(run.act,j));
            if((base6-listener).SizeSquared2D()>30.*30.)continue;
            for(int k=0;k<3;++k)
                Landmark(index,6,base6+radial(.93f+2.11f*k,1.04f)-up*.13,FVector(.72),spin(77*k),silk);
        }
        const auto throne6=pt(map.sites[4].p);
        if((throne6-listener).SizeSquared2D()<49.*49.){
            // Sightline behind the guardian. Rotate each profile towards
            // the centre and leave all side exits, including the gate, free.
            const bool city6=index==4||index==5||index==7||index==10;
            for(int j=-8;j<=8;++j){
                if(FMath::Abs(j)<=1&&flight::chapterStageOf(index)<=chapter_art::Stage)continue;
                const float bearing6=j*.273f;
                const auto axis6=radial(bearing6,1.f);
                const bool house6=j==0||(city6&&FMath::Abs(j)==4);
                const double margin6=house6?4.91:2.51;
                const double reach6=map.sites[4].radius+margin6;
                const auto root6=throne6+axis6*reach6-up*.58;
                const flight::V pos6{float(root6.X),float(root6.Y)};
                if(flight::crossingDepth(run.act,pos6)>-margin6+.12||
                   (root6-gate6).SizeSquared2D()<103.||nearby(root6+FVector(2.6,0,0),5.7)||
                   inDangerSight(run,root6,2.36))continue;
                if(house6)Facade(index,root6,axis6,j==0?1.25:.96);
                else{
                    const int shape6=city6?(j%2?2:1):(j%3?0:1);
                    const double scale6=(j%2?.89:1.03)+.13*FMath::Cos(j*1.71);
                    Landmark(index,shape6,root6,FVector(scale6),spin(180+bearing6*57.29578f),silk);
                }
            }
            // Inset stones and low, steady local light replace the borrowed
            // red fissure. They never mark a damage or trigger radius.
            for(int j=-7;j<=7;++j){
                const float bearing6=j*.31f;
                const auto root6=throne6+radial(bearing6,map.sites[4].radius-.43f)-up*.14;
                if(inDangerSight(run,root6,.96)||nearby(root6,1.7))continue;
                Landmark(index,6,root6,FVector(1.27),spin(33*j),silk);
                if(quality&&j%2)Show(Glimmer,root6+up*.19,2.1,glow6*.25f);
            }
        }
    }
    // Every jamb belongs to a real solid. A lowered section keeps both
    // footprint and orientation visible through the cut, including in co-op.
    for(int j=index>=3?1:3;j<map.solidCount;++j){
        const auto& pole=map.solids[j];
        const FVector base=pt(pole.p);
        if((base-listener).SizeSquared2D()>45.*45.)continue;
        const bool low=nearby(base+FVector(2.3,0,0),3.86)||inDangerSight(run,base,1.1);
        const double factor=pole.half.x/.68;
        Landmark(index,2,base-up*.11,FVector(factor,factor,low?.24:factor),pt(pole.axis).Rotation(),silk);
    }
    // Optional encounters have no solid centre. Remove the upper sign
    // before walking in, leave the flat stone below combat effects.
    for(int site:{5,8}){
        const auto base=pt(map.sites[site].p);
        if((base-listener).SizeSquared2D()>40.*40.)continue;
        Landmark(index,8,base-up*.049,FVector(site==8?1.:1.31),spin(11*index),silk);
        if(site==8&&!(run.act.started&(1<<site))&&!nearby(base,3.71)&&!inDangerSight(run,base,1.85))
            Landmark(index,9,base+up*.031,FVector(1.),spin(17*index),silk);
    }
    if(flight::secretHall(run.act,7)&&flight::hallStep(run.act,7)==2){
        const auto hiding=pt(flight::hiddenRoom(run.act,7));
        if((hiding-listener).SizeSquared2D()<13.*13.){
            Landmark(index,8,hiding-up*.041,FVector(.86),spin(30*index),silk);
            if(!(run.act.beat[0]&flight::chamberFlag(7))&&!nearby(hiding,1.73))
                Landmark(index,9,hiding,FVector(.74),spin(30*index),silk);
        }
    }
}
