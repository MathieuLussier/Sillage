// The approach, the release and the fall share one material and one
// silhouette. Only CastGround/Channel draw the live damage perimeter.
namespace {
#include "ChapterSigns.inl"
// Distinctive direction of travel. Progress is normalized to one gesture.
static FVector motifMotion(int code,int point,const FArcInlay& mark,double progress){
    const double wing=point%2?1.:-1.,rank=point/2;
    const double u=FMath::Clamp((progress-mark.lag)/.61,0.,1.);
    const double arch=4.*u*(1.-u);
    const double rise=mark.reach*arch;
    const double reach=2.*u-1.;
    switch(code){
    case 0:return {0,0,rise};
    case 1:return {.42*arch,reach*.32,rise};
    case 2:return {reach,wing*arch*.35,rise*.77};
    case 3:return {0.,reach*(.5+.21*point),rise*.81};
    case 4:return {0,0,mark.reach*(1.-FMath::SmoothStep(.21,.49,u))};
    case 5:return {-.92*arch,wing*.37*rise,rise};
    case 6:return {2.5*reach,wing*(.47+1.02*rank)*arch,1.24*rise};
    case 7:return {0,0,mark.reach*(.61*FMath::Abs(FMath::Sin(2*UE_PI*u))+.18*arch)};
    case 8:return {(.3+.7*rank)*reach,-mark.across*arch*.71,rise};
    case 9:return {wing*reach*.74,wing*.33*arch,rise};
    case 10:return {0,-wing*.82*arch,rise};
    case 11:return {0,-2.*mark.across*u,rise};
    default:return FVector::ZeroVector;
    }
}
}
void FWindStage::Omens(const flight::Run& run,const sail::UI& ui){
    const int code=run.campaign.ruler(),landmark=run.campaign.place();
    if(!arcReady||!flight::chapterActive(code)||landmark<0||landmark>=flight::ChapterEntries)return;
    omenChapter6=run.campaign.chapter;
    const auto& map=flight::land(run.act);
    const auto& crest=CourtMotifs[code];
    const auto& light=DistrictLight[landmark];
    const auto up=FVector::UpVector;
    const auto relic=ink(crest.accent,.61f);
    const auto safe=[&](FVector position){
        if((position-listener).SizeSquared2D()<1.46*1.46)return false;
        if(ui.lobby.playing)for(int j=0;j<4;++j)if(ui.lobby.mask&(1<<j))
            if((position-pt(ui.lobby.party[j].pose.p)).SizeSquared2D()<1.46*1.46)return false;
        return true;
    };
    const auto beach=pt(map.sites[0].p)+FVector(4.36,0,.043);
    // What has already happened: no glow cycle, movement or damage lip.
    // Use the same inlay on each return instead of rolling on first sight.
    const bool localArt=AvailableLand(terrainStudy(run));
    if((beach-listener).SizeSquared2D()<33.*33.&&!inDangerSight(run,beach,3.36)){
        for(int j=0;j<6;++j){
            const auto& m=crest.points[j];
            const auto root=beach+FVector(m.along,m.across,0);
            if(!safe(root))continue;
            const auto slab=ink(light.trail,.81f);
            Piece(66,root-up*.047,FVector(.96,.79,.46),slab,black,spin(m.turn+11*landmark));
            ++tracePieces6;
            Piece(25+code,root+up*.082,FVector(.91,.91,.82),silk*.72f,black,spin(m.turn));
            if(quality&&localArt)
                Landmark(landmark,6,root+FVector(-.35,.44,-.12),FVector(.42),spin(17*landmark+23*j),silk);
        }
    }
    const float clock6=run.seconds+run.tick*flight::Dt;
    // A second sign on both possible approaches and at the last relay.
    // It is visible in silence and at minimum quality. A quiet frozen
    // pose substitutes for the long sweep with reduced motion.
    if(!(run.act.started&16))for(int site=1;site<=3;++site){
        if(!(run.act.done&(1<<site)))continue;
        const auto stage=pt(map.sites[site].p)+FVector(4.81,0,1.97);
        if((stage-listener).SizeSquared2D()>14.*14.||inDangerSight(run,stage,5.74))continue;
        const double cycle=FMath::Frac(double(clock6)*.311+site*.215);
        const double beat=viewPrefs.reducedMotion?.547:cycle;
        const double opacity6=viewPrefs.reducedMotion?.72:.28+.72*FMath::Sin(UE_PI*cycle);
        for(int j=0;j<6;++j){
            const auto& m=crest.points[j];
            const auto delta=motifMotion(code,j,m,beat);
            const auto perch=stage+FVector(m.along,m.across,0)+delta;
            if(!safe(perch+FVector(1.25,0,0)))continue;
            ++livePieces6;omenSite6=site;omenStrength6=float(opacity6);
            Piece(25+code,perch,FVector(.97*opacity6),silk,relic*.09f,FRotator(17*delta.Z,m.turn,0));
            Piece(65,FVector(perch.X,perch.Y,.04),FVector(.96,.72,.22),ink(light.abyss),black,spin(m.turn));
        }
    }
    // A third, quiet repetition on the arena rim. The group retains its
    // entire walking plane, including all direct diagonal escapes.
    if(!(run.act.started&16))return;
    const auto home=pt(map.sites[4].p);
    if((home-listener).SizeSquared2D()>26.*26.)return;
    for(int j=0;j<6;++j){
        const auto& m=crest.points[j];
        const float a=(j%2?1.f:-1.f)*(.33f+.84f*(j/2));
        const auto cairn=home+radial(a,15.32f)+up*.13;
        if(!safe(cairn)||inDangerSight(run,cairn,1.46))continue;
        Piece(25+code,cairn,FVector(1.29),silk,relic*.053f,spin(180+a*57.29578));
        if(quality&&localArt)
            Landmark(landmark,6,cairn-up*.18,FVector(.96),spin(m.turn),silk);
    }
}
void FWindStage::CourtArrival(int code,FVector base,float age6,bool change,float duration){
    if(!arcReady||code<=0||!flight::chapterActive(code))return;
    const auto& crest=CourtMotifs[code];
    const auto aura=ink(crest.accent,viewPrefs.reducedFlash?.71f:1.16f);
    const double beat=FMath::Clamp(double(age6)/FMath::Max(.1f,duration),0.,1.);
    const double rise=FMath::SmoothStep(0.,.23,beat)*(1.-FMath::SmoothStep(.68,1.,beat));
    if(rise<=.001)return;
    for(int j=0;j<6;++j){
        const auto& m=crest.points[j];
        const auto motion=motifMotion(code,j,m,viewPrefs.reducedMotion?.55:beat);
        const FVector point=change?base+FVector(.08*m.along,m.across*.53,4.48+.27*m.reach)+motion*.25:
            base+FVector(2.32+m.along,1.51*m.across,1.14+.47*m.reach)+motion;
        const double scale=(change?.57:1.31)*rise;
        Piece(25+code,point,FVector(scale),silk,aura*.18f,FRotator(17*motion.Z,m.turn,0));
        if(quality&&!viewPrefs.reducedFlash)Show(Glimmer,point,scale*1.47,aura*.21f);
    }
}

void FWindStage::Curtain(int code,FVector landing,float elapsed,bool interlude,float strength){
    if(code<0||!flight::chapterActive(code)||!arcReady)return;
    const int model=FMovingCast::Guardians+code;
    if(!castRig->models[model].batch.Mesh)return;
    const auto& crest=CourtMotifs[code];
    const float total=interlude?sail::UI::LastStandDuration:1.15f;
    const float beat=FMath::Clamp(elapsed/total,0.f,1.f);
    const float remain=1.f-FMath::SmoothStep(.58f,.97f,beat);
    const auto glow=ink(crest.accent,viewPrefs.reducedFlash?.47f:.91f);
    if(remain>.01f){
        FMovingCast::FInput lastAct;
        lastAct.death=FMath::Min(1.f,beat*1.24f);
        const auto ground=landing+FVector(interlude?.0:1.61,0,-.17);
        if(castRig->Draw(model,0xd00000000ull+code,ground,180.f,2.06f*remain,
            silk*(.73f+.27f*remain),glow*(.11f*strength),lastAct)){
            curtainRuler6=code;curtainPose6=lastAct.death;
        }
    }
    const auto up=FVector::UpVector;
    for(int j=0;j<6;++j){
        const auto& m=crest.points[j];
        const double closing=FMath::SmoothStep(m.lag,.97,double(beat));
        const double force=viewPrefs.reducedMotion?.21:1.;
        auto delta=motifMotion(code,j,m,1.-closing)*force;
        const double wing=j%2?1.:-1.;
        const double collapse=closing*force;
        switch(code){
        case 0:delta.Y-=m.across*collapse;break;
        case 1:delta+=radial(float(-3.1*collapse),float(.45*collapse));break;
        case 2:delta.Y+=wing*collapse*1.31;break;
        case 3:delta.X-=m.along*.72*collapse;break;
        case 4:delta.Y+=wing*collapse*.81;delta.Z-=1.41*collapse;break;
        case 5:delta.Y-=m.across*collapse;delta.Z+=.31*j*collapse;break;
        case 6:delta.Y+=wing*collapse*1.72;delta.Z-=j*.21*collapse;break;
        case 7:delta.Z-=2.51*collapse;break;
        case 8:delta.Y-=1.8*m.across*collapse;break;
        case 9:delta.Y+=wing*1.5*collapse;delta.Z-=1.18*collapse;break;
        case 10:delta.Z-=m.reach*1.09*collapse;break;
        case 11:delta.X-=m.along*collapse;delta.Y-=m.across*collapse;break;
        }
        const double scale=1.04*(1.-closing)*FMath::SmoothStep(.0f,.16f,beat);
        const auto stone=landing+FVector(m.along,m.across,1.67-1.31*collapse)+delta;
        Piece(25+code,stone,FVector(scale),silk,glow*.17f,FRotator(82*collapse,m.turn,23*collapse*wing));
        if(quality&&scale>.2)Piece(65,stone+up*(.39*scale),FVector(scale*.51),glow,black,spin(m.turn));
    }
    if(!code&&interlude){
        crownScale6=FMath::SmoothStep(.72f,.91f,beat);
        if(crownScale6>.001f)
            Show(Diadem,landing+up*(.24+1.91*remain),1.31*crownScale6,gold,black,spin(180));
    }
}
