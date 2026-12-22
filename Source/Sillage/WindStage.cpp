#include "WindStage.h"
#include "ChapterWorkshop.h"
#include "BestiaryAudio.h"
#include "MotionSkin.h"
#include "MotionProbe.h"
#include "FenShore.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "GameFramework/Actor.h"

namespace
{
using V=flight::V;
using C=FLinearColor;
C ink(int c,float power=1.f){return C::FromSRGBColor(FColor(c>>16,c>>8,c))*power;}
const C silk=C::White,black=C::Black,ice=ink(0x43ffeb,2),red=ink(0xff354b,2.4f),gold=ink(0xffc856,1.95f),ash=ink(0x140f26);
FVector pt(V p,float z=0){return FVector(p.x,p.y,z<0?.11f+z*.2f:z);}
FVector radial(float theta,float r){return FVector(FMath::Cos(theta)*r,FMath::Sin(theta)*r,0);}
float deg(V v){return FMath::RadiansToDegrees(FMath::Atan2(v.y,v.x));}
FRotator spin(float y){return FRotator(0,y,0);}
int armSocket(int type){
    constexpr int sockets[]={FWindStage::Reach0_0,FWindStage::Reach1_0,FWindStage::Reach2_0,-1,-1,
        FWindStage::Reach5_0,-1,FWindStage::Reach7_0,-1,FWindStage::Reach9_0,FWindStage::Reach10_0};
    return type>=0&&type<11?sockets[type]:-1;
}
float foeScale(int type,float radius){
    return radius*((type==4||type==6)?1.55f:type==23||type==24||type==18?1.36f:type>=15?1.12f:1.26f);
}
// Animation timing only. Contact still happens on the simulation tick.
// Breathing cadence, relaxed weapon and guard, step height, dash pitch,
// lift, sweep of the trailing arm and recovery speed, in pilot order.
struct Bearing{ float tempo,weapon,guard,step,dip,lift,sweep,recover; };
constexpr Bearing bearings[]={
    {2.4f,  4,  3,.047f,24,.105f,-25,5.3f},  // Knight
    {2.1f,  6, -5,.037f,30,.054f, -9,4.5f},  // Ironbreaker
    {3.1f, -6,  4,.064f,27,.189f,-42,7.4f},  // Ranger
    {1.9f,  8,  7,.036f,15,.212f, 32,5.9f},  // Arcanist
    {2.2f,  5,  9,.042f,20,.081f, 14,4.9f},  // Paladin
    {3.5f, -8, -9,.068f,33,.130f,-53,4.7f},  // Berserker
    {1.8f,  7, -4,.029f,12,.185f, 43,5.8f},  // Frost Oracle
    {2.9f, -9,  5,.057f,29,.148f,-64,5.2f},  // Void Reaper
    {2.0f, -4, 10,.032f,18,.163f, 55,5.5f}  // Necromancer
};
static_assert(UE_ARRAY_COUNT(bearings)==flight::NPilots);
// Projected into the armory alcove. Keep the moving silhouette between
// the equipped slots, including the sword tip and the full scythe blade.
struct StudioPose {float yaw,size,offset;};
constexpr StudioPose studioPoses[]={
    {149.f,.97f,-.08f},
    {195.f,1.08f,.13f},
    {166.f,1.f,-.12f},
    {160.f,.99f,.02f},
    {185.f,.97f,.06f},
    {198.f,1.f,.08f},
    {169.f,.99f,.015f},
    {130.f,.94f,.135f},
    {165.f,1.f,.15f},
};
static_assert(UE_ARRAY_COUNT(studioPoses)==flight::NPilots);
}
// A narrow violet silhouette. Copy only the instance transform and reuse
// the live palette row, including weapons. No second animation or light.
void FSilk::Outline(FVector camera,float boneRow)
{
    const FTransform body=Poses.Last();
    const FVector sight=(body.GetLocation()+FVector(0,0,80)-camera).GetSafeNormal();
    FVector right,up;
    sight.FindBestAxisVectors(right,up);
    const C hue=ink(0xb879da,boneRow<0?1.f:.5f); // M_Motion applies a 2x glaze.
    for(const FVector& axis:{right,-right,up,-up}){
        FTransform edge=body;
        edge.AddToTranslation(sight*21.+axis*4.1);
        Poses.Add(edge);
        Dye.Append({0.f,0.f,0.f,hue.R,hue.G,hue.B});
        if(boneRow>=0)Dye.Append({boneRow,hue.R,hue.G,hue.B});
    }
}
void FSilk::Flush()
{
    if(!Mesh) return;
    const int have=Mesh->GetInstanceCount(), count=Poses.Num();
    if(count==0 && have==0) return;
    if(have<count)
    {
        TArray<FTransform> extra;
        extra.Append(Poses.GetData()+have,count-have);
        Mesh->AddInstances(extra,false,false,false);
    }
    if(have>count)
    {
        if(!count) Mesh->ClearInstances();
        else
        {
            TArray<int32,TInlineAllocator<16>> unused;
            for(int i=have;i>count;--i) unused.Add(i-1);
            Mesh->RemoveInstances(TArray<int32>(unused),true);
        }
    }
    if(count)
    {
        Mesh->BatchUpdateInstancesTransforms(0,Poses,false,false,true);
        const int stride=Dye.Num()/count;
        for(int i=0;i<count;++i) Mesh->SetCustomData(i,MakeArrayView(Dye.GetData()+i*stride,stride),false);
        Mesh->MarkRenderStateDirty();
    }
    Poses.Reset(); Dye.Reset();
}
void FWindStage::Init(UWorld* world)
{
    static const TCHAR* names[]={TEXT("Court"),TEXT("Moss"),TEXT("Grave"),TEXT("Pine"),TEXT("Elder"),TEXT("Crystal"),TEXT("Spire"),TEXT("Rampart"),TEXT("Keep"),TEXT("Standard"),TEXT("Brazier"),TEXT("Ridge"),TEXT("Bastion"),TEXT("Crypt"),TEXT("Winter"),TEXT("Rift"),TEXT("fxSky"),TEXT("fxSlash"),TEXT("fxRing"),TEXT("fxArc"),TEXT("fxDisc"),TEXT("fxEdge"),TEXT("fxSeal"),TEXT("fxBolt"),TEXT("fxRay"),TEXT("fxHaze"),TEXT("fxNeedle"),TEXT("Haven"),TEXT("Smithy"),TEXT("Hall"),TEXT("Outfit"),TEXT("Bazaar"),TEXT("WarTable"),TEXT("Straw"),TEXT("CrestHelm"),TEXT("Pauldrons"),TEXT("Sabatons"),TEXT("Gem"),TEXT("GreatBlade"),TEXT("Underhall"),TEXT("Archway"),TEXT("Coffer"),TEXT("Spikes"),TEXT("Obelisk"),TEXT("Ruin"),TEXT("Diadem"),TEXT("Dais"),TEXT("WatchTower"),TEXT("CurfewBell"),TEXT("IronGate"),TEXT("Briar"),TEXT("RookWing"),TEXT("Willow"),TEXT("Snag"),TEXT("Sedge"),TEXT("Lily"),TEXT("FenGrave"),TEXT("FenWater"),TEXT("Mire"),TEXT("fxGlimmer"),TEXT("WardenMask"),TEXT("Cairn"),TEXT("Reach0_0"),TEXT("Reach0_1"),TEXT("Reach0_2"),TEXT("Reach1_0"),TEXT("Reach1_1"),TEXT("Reach1_2"),TEXT("Reach2_0"),TEXT("Reach2_1"),TEXT("Reach2_2"),TEXT("Reach5_0"),TEXT("Reach5_1"),TEXT("Reach5_2"),TEXT("Reach7_0"),TEXT("Reach7_1"),TEXT("Reach7_2"),TEXT("Reach9_0"),TEXT("Reach9_1"),TEXT("Reach9_2"),TEXT("Reach10_0"),TEXT("Reach10_1"),TEXT("Reach10_2"),TEXT("FenStalk"),TEXT("FenMoth"),TEXT("FenBell"),TEXT("FenReef"),TEXT("MarshCedar"),TEXT("MarshRoot"),TEXT("MarshOrchid"),TEXT("MarshLantern"),TEXT("MarshLodge"),TEXT("MarshCap"),TEXT("MarshRush"),TEXT("MarshGate"),TEXT("fxVeilMist"),TEXT("fxVeilRime"),TEXT("fxVeilCinder"),TEXT("fxVeilOath"),TEXT("fxVeilWarning"),TEXT("fxVeilSpire"),TEXT("fxReliquary"),TEXT("fxPlume"),TEXT("fxSoulRibbon"),TEXT("fxGlaive"),TEXT("Cast11_0"),TEXT("Cast11_1"),TEXT("Cast11_2"),TEXT("Cast15_0"),TEXT("Cast15_1"),TEXT("Cast15_2"),TEXT("Cast16_0"),TEXT("Cast16_1"),TEXT("Cast16_2"),TEXT("Cast17_0"),TEXT("Cast17_1"),TEXT("Cast17_2"),TEXT("Cast20_0"),TEXT("Cast20_1"),TEXT("Cast20_2"),TEXT("CacheWood"),TEXT("CacheLeaf"),TEXT("CacheTide"),TEXT("CacheNight"),TEXT("CacheSun"),TEXT("Regent"),TEXT("RegentLeft"),TEXT("RegentRight"),TEXT("FlightAxe"),TEXT("FlightQuarrel"),TEXT("HollowEyes"),TEXT("fxRawAmber"),TEXT("fxEmberPool")};
    static const TCHAR* parts[]={TEXT("body"),TEXT("left"),TEXT("right"),TEXT("sword"),TEXT("guard")};
    static_assert(UE_ARRAY_COUNT(names)==Runner-Court);
    AActor* scene=world->SpawnActor<AActor>();
    castRig=MakeShared<FMovingCast>();
    castRig->Init(scene,this);
    loam=NewObject<UProceduralMeshComponent>(scene);
    loam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    loam->SetCanEverAffectNavigation(false);
    loam->SetCastShadow(false);
    auto* bed6=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Fleet/M_Tidelands.M_Tidelands"));
    loam->SetMaterial(0,bed6);
    scene->AddInstanceComponent(loam);
    // A procedural component advertises one material per section. Wait
    // until Wetlands has submitted the real section before registration.
    for(int i=0;i<Count;++i)
    {
        FString name=i<Foe?FString::Printf(TEXT("%s%d"),parts[i/9],i%9):i<Court?FString::Printf(TEXT("foe%d"),i-Foe):
            i<Runner?FString(names[i-Court]):FString::Printf(TEXT("Stride%d_%d"),MarchRig::rigs[(i-Runner)/3].foe,(i-Runner)%3);
        auto* asset=LoadObject<UStaticMesh>(nullptr,*(TEXT("/Game/Fleet/")+name+TEXT(".")+name));
        if(!asset) continue;
        auto instance=[&](){
            auto* m=NewObject<UInstancedStaticMeshComponent>(scene);
            m->SetMobility(EComponentMobility::Movable);
            m->SetStaticMesh(asset);
            m->SetCastShadow(false);
            m->SetCanEverAffectNavigation(false);
            m->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            m->SetNumCustomDataFloats(6);
            scene->AddInstanceComponent(m);
            m->RegisterComponent();
            return m;
        };
        batch[i].Mesh=instance();
        if(i==Sky){
            if(auto* wall=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Fleet/fxSanctuary.fxSanctuary"))){
                sanctuary.Mesh=instance();
                sanctuary.Mesh->SetStaticMesh(wall);
            }
        }
        if(i>Sky&&i<RawAmber){
            auto* prop=instance();
            prop->SetCullDistances(0,7200);
            terrain[i-Sky-1].Mesh=prop;
        }
        ++loaded;
    }
    amberReady=batch[RawAmber].Mesh&&batch[EmberPool].Mesh;
    InitChapters(scene);
    // The menu already exercises Enamel and Motion. It has no draw of
    // the riverbed or additive lights. Resolve these two material paths
    // at startup, independently of the first gameplay tick or camera.
    auto& glow6=batch[Glimmer];
    auto* tile6=batch[Ray].Mesh?batch[Ray].Mesh->GetStaticMesh().Get():nullptr;
    auto* mist6=glow6.Mesh?glow6.Mesh->GetMaterial(0):nullptr;
    if(world->Scene&&FApp::CanEverRender()&&tile6&&bed6&&mist6){
#if WITH_EDITOR
        const double began6=FPlatformTime::Seconds();
        const bool groundReady6=bed6->IsComplete(),glowReady6=mist6->IsComplete();
        bed6->EnsureIsComplete();
        mist6->EnsureIsComplete();
#endif
        // Reuse the existing horizontal patch and the very same instanced
        // glow. Restrict this one offscreen pass to these two components.
        // No viewport, world seed, waiting frame or gameplay capture.
        auto* patch6=NewObject<UStaticMeshComponent>(scene);
        patch6->SetMobility(EComponentMobility::Movable);
        patch6->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        patch6->SetCanEverAffectNavigation(false);
        patch6->SetCastShadow(false);
        patch6->SetStaticMesh(tile6);
        patch6->SetMaterial(0,bed6);
        patch6->SetWorldScale3D(FVector(3.,3.,1.));
        patch6->RegisterComponent();
        Show(Glimmer,FVector(0,0,.04),.85,silk);
        glow6.Flush();
        auto* target6=NewObject<UTextureRenderTarget2D>(scene);
        target6->RenderTargetFormat=RTF_RGBA16f;
        target6->InitAutoFormat(32,32);
        target6->UpdateResourceImmediate(true);
        auto* pass6=NewObject<USceneCaptureComponent2D>(scene);
        pass6->bCaptureEveryFrame=false;
        pass6->bCaptureOnMovement=false;
        pass6->SetWorldLocationAndRotation(FVector(0,0,150),FRotator(-90,0,0));
        pass6->FOVAngle=65.f;
        pass6->TextureTarget=target6;
        pass6->CaptureSource=SCS_SceneColorHDR;
        pass6->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
        pass6->ShowOnlyComponent(patch6);
        pass6->ShowOnlyComponent(glow6.Mesh);
        pass6->RegisterComponent();
        pass6->CaptureScene();
        pass6->DestroyComponent();
        patch6->DestroyComponent();
        glow6.Flush();
#if WITH_EDITOR
        UE_LOG(LogTemp,Display,TEXT("SurfaceStartup ground=%d/%d lights=%d/%d submit=%.3fms"),
            int(groundReady6),int(bed6->IsComplete()),int(glowReady6),int(mist6->IsComplete()),
            (FPlatformTime::Seconds()-began6)*1000.);
#endif
    }
}
#include "ChapterArrangement.h"
static_assert(chapter_art::Stage==flight::PublishedChapterStage);
#include "ChapterWorld.inl"
#include "ChapterLens.inl"
#include "ChapterLands.inl"
#include "ChapterProcession.inl"
void FWindStage::Show(int i,FVector p,FVector s,C dye,C bias,FRotator rot)
{
    if(i>=Court && i<=Sky && !BuildDecor) return;
    auto& b=buildingTerrain&&i>Sky?terrain[i-Sky-1]:batch[i];
    if(!b.Mesh) return;
    b.Poses.Emplace(rot,p*100,s);
    b.Dye.Append({dye.R,dye.G,dye.B,bias.R,bias.G,bias.B});
    if(outliningFoe&&((i>=Foe&&i<Court)||(i>=Reach0_0&&i<=Reach10_2)||
        (i>=Cast11_0&&i<=Cast20_2)||(i>=Regent&&i<=RegentRight)||i>=Runner||i==Coffer))
        b.Outline(Camera);
}
void FWindStage::Line(V a,V b,float width,float h,C c)
{
    FVector d=pt(b)-pt(a);
    if(d.SizeSquared()<.0001) return;
    Show(Ray,(pt(a)+pt(b))*.5+FVector(0,0,h<0?.11f+h*.2f:h),FVector(d.Size(),width,1),c,black,d.Rotation());
}
void FWindStage::View(FMinimalViewInfo& v)
{
    v.Location=Camera; v.Rotation=Pitch; v.FOV=Fov; v.PerspectiveNearClipPlane=tableauNear; v.bConstrainAspectRatio=false;
    v.ProjectionMode=ECameraProjectionMode::Perspective;
    v.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
    v.PostProcessBlendWeight=1;
    auto& pp=v.PostProcessSettings;
    pp.bOverride_MotionBlurAmount=true;pp.MotionBlurAmount=0;
    pp.bOverride_AutoExposureMinBrightness=pp.bOverride_AutoExposureMaxBrightness=true;
    pp.AutoExposureMinBrightness=pp.AutoExposureMaxBrightness=1;
    pp.bOverride_AutoExposureBias=true; pp.AutoExposureBias=-.58f; pp.bOverride_BloomIntensity=true; pp.BloomIntensity=.36f;
    const bool fen=LastBiome==MarchesSector;
    pp.bOverride_VignetteIntensity=true; pp.VignetteIntensity=fen?.47f:.33f;
    if(fen){
        pp.BloomIntensity=quality==0?.19f:.49f;
        pp.bOverride_BloomThreshold=true;pp.BloomThreshold=.86f;
        pp.bOverride_ColorContrast=true;pp.ColorContrast=FVector4(1.03,1.03,1.01,1);
        pp.bOverride_ColorSaturation=true;pp.ColorSaturation=FVector4(.96,1.,1.04,1);
        ApplyFenSky(pp);
    }
    if(viewPrefs.reducedFlash)pp.BloomIntensity*=.16f;
}
#include "CampWorld.inl"
#include "VaultWorld.inl"
#include "Marches.inl"
// Share the camera cut with the effect pass. A cut must discard the previous
// scene before its first Burst, never the first impact of the new scene.
static FVector2D ActFocus(const flight::Run& r,float approach){
    FVector2D target(r.p.x+.65,r.p.y);
    for(int i=0;i<r.nEnemies;++i)if(r.enemies[i].type>=20){
        const auto& boss=r.enemies[i].p;
        const FVector2D delta(boss.x-r.p.x,boss.y-r.p.y);
        const double weight=1.-FMath::SmoothStep(14.,20.,delta.Size());
        target+=delta*((.22+.13*approach)*weight);
        break;
    }
    return target;
}
static float GuardianApproach(const flight::Run& r,const flight::Enemy& guardian){
    return FMath::SmoothStep(4.f,10.f,guardian.p.x-r.p.x)*(1-FMath::SmoothStep(16.f,21.f,guardian.p.x-r.p.x));
}
void FWindStage::ResetEffects(){
    if(castRig)for(const auto& pair:tracks)castRig->tracks.Remove(sillage::probe::Foe(pair.Key));
    tracks.Reset();streaks.Reset();effectBatch=0;
}
FWindStage::StepPair& FWindStage::Track(const flight::Enemy& e,uint32 previous,bool crossedLife){
    auto& pose=tracks.FindOrAdd(e.uid);
    // A gap also breaks continuity when a victim dies and the ID reappears
    // between renders. A mark for an already removed body has no live batch.
    if(pose.batch!=previous||pose.response.observe(e,crossedLife)){
        pose={};
        pose.response.observe(e);
        if(castRig)castRig->tracks.Remove(sillage::probe::Foe(e.uid));
    }
    pose.batch=effectBatch;
    return pose;
}
void FWindStage::BeginEffects(const sail::UI& ui,const flight::Run& r,const sillage::contact::GuestContacts* breaks){
    // Even a quiet simulation step can separate two occupants of one ID.
    if(!r.nFx&&!effectBatch&&tracks.IsEmpty())return;
    if(!effectBatch){
        const bool act=r.act.active&&!ui.inCamp();
        const int sector=act?MarchesSector:r.vault.room?-4:flight::guardianFloor(r)?-5:r.biome;
        float approach=0;
        if(act)for(int j=0;j<r.nEnemies;++j)if(r.enemies[j].type==20){
            approach=GuardianApproach(r,r.enemies[j]);
        }
        if(LastBiome!=sector||(act&&(LastSeed!=r.seed||(Focus-ActFocus(r,approach)).SizeSquared()>100))){
            ResetEffects();
        }
    }
    viewPrefs=ui.access;
    viewSeat=ui.lobby.playing?ui.lobby.seat:-1;
    // One pass per batch, including multiple simulation steps before Frame.
    // The last rendered yaw of a removed enemy remains available to Fall.
    const uint32 previous=effectBatch++;
    for(int i=0;i<r.nEnemies;++i)Track(r.enemies[i],previous,breaks&&breaks->replaced[i]);
}
void FWindStage::Frame(const sail::UI& ui,const flight::Run& r,const sail::Settings& o,float dt,float aspect,bool game)
{
    reaperWarning=false;localDepth6=1.f;
    tracePieces6=livePieces6=omenSite6=omenChapter6=courtCount6=companionCount6=0;omenStrength6=0;
    curtainRuler6=-1;curtainPose6=crownScale6=closingTime6=0;
    if(game&&r.campaign.chapter){
        if(ui.lobby.playing){
            for(int j=0;j<4;++j)if(ui.lobby.mask&(1<<j))
                courtFeet6[courtCount6++]=pt(ui.lobby.party[j].pose.p);
        }else courtFeet6[courtCount6++]=pt(r.p);
    }
    sounds.Reset();audible=false;tableauNear=-1;
    viewPrefs=ui.access;viewSeat=game&&ui.lobby.playing?ui.lobby.seat:-1;viewHero=r.p;
    // Online offers and menus belong to the owner. The world underneath
    // them keeps advancing, including locally reconstructed pose and FX.
    const bool settling=ui.finale()||ui.farewell();
    const bool advancing=settling||ui.page==sail::Page::Play||(ui.lobby.playing&&r.act.active);
    const bool fittingRoom=!game&&ui.page==sail::Page::Armory;
    const bool freezePortrait=fittingRoom&&(ui.stillHero||ui.access.reducedMotion);
    castRig->Begin(!freezePortrait&&(!game||advancing)?dt:0,ui.quality,ui.inCamp()?2:game?1:0);
    actingSeat=0;
    if(!freezePortrait&&(!game || advancing)) time=FMath::Fmod(time+dt,1200.f);
    rumble=FMath::Max(0.f,rumble-dt*2.6f);
    const bool act=game&&r.act.active&&!ui.inCamp();
    if(loam)loam->SetVisibility(act&&flight::wildFen(r.act));
    if(!act&&LastBiome==MarchesSector){
        for(auto& layer:terrain)layer.Flush();
        for(auto& layer:district)layer.Flush();
        for(auto& layer:arcMeshBatches)layer.Flush();
    }
    if(ui.inCamp()){sanctuary.Flush();ResetEffects();Village(ui,dt,aspect);castRig->End();return;}
    const bool cellar=game&&!act&&r.vault.room;
    const bool throne=game&&!act&&flight::guardianFloor(r);
    const float opening=throne&&r.nEnemies?FMath::SmoothStep(0.f,.68f,r.vault.entrance):0.f;
    const float dist=game?32.f:fittingRoom?19.3f:6.25f;
    float approach=0;
    const float age=act?flight::guardianShot(r):-1.f;
    const float reveal=FMath::SmoothStep(.02f,.89f,age)*(1-FMath::SmoothStep(2.03f,flight::Entrance-.04f,age));
    const float arc=FMath::SmoothStep(.27f,2.81f,age);
    FVector throneFocus=FVector::ZeroVector;
    const int entryCode=act&&!closeup&&!settling?r.campaign.ruler():-1;
    FVector entryFeet=FVector::ZeroVector;
    float lensWeight=0,entryAge=0;
    if(entryCode>=0&&flight::gateOpen(r.act)&&!(r.act.started&16)){
        entryFeet=pt(flight::land(r.act).sites[4].p)+FVector(5,0,0);
        lensWeight=1.f-FMath::SmoothStep(17.f,28.f,float((entryFeet-pt(r.p)).Size2D()));
    }
    if(act)for(int j=0;j<r.nEnemies;++j)if(r.enemies[j].type==20){
        const auto& guardian=r.enemies[j];
        // At the western threshold the crown would sit under the health bar.
        // Widen only for the approach, retaining the close reveal for melee.
        approach=GuardianApproach(r,guardian);
        throneFocus=pt(guardian.p,2.35f+.78f*(1-arc));
        if(entryCode>=0){
            entryFeet=pt(guardian.p);
            entryAge=guardian.age;
            lensWeight=(1.f-FMath::SmoothStep(flight::Entrance,flight::Entrance+.77f,entryAge))*
                (1.f-FMath::SmoothStep(17.f,28.f,float((entryFeet-pt(r.p)).Size2D())));
        }
    }
    if(lensWeight>0)throneFocus=entryFeet+FVector(0,0,arcCentre(entryCode,entryAge));
    const float ending=act&&settling?ui.time-(ui.farewell()?ui.lastStandAt:ui.victoryAt):0.f;
    closingTime6=ending;
    const FVector remains=pt(r.act.cache[4],.17f);
    const float closing=ending>0?FMath::SmoothStep(.06f,.84f,ending)*(ui.farewell()?.68f:1.f):0;
    const float playingHeight=act?19.f*FMath::Lerp(ui.magnification,1.f,FMath::Max(approach,closing))+approach*3.f-11.f*closing:cellar?19.5f:17.75f-6.5f*opening;
    float height=fittingRoom?6.95f*FMath::Max(1.f,1.778f/aspect):closeup?7.f:(game?FMath::Lerp(playingHeight,11.2f-2.5f*arc,reveal):3.92f)*FMath::Max(1.f,1.62f/aspect);
    FVector2D target=game?FVector2D(r.p.x*.92,r.p.y*.84):FVector2D::ZeroVector;
    if(cellar)target=FVector2D(r.p.x*.48,r.p.y*.28);
    if(opening>0)target=target*(1-opening)+FVector2D(r.enemies[0].p.x,r.enemies[0].p.y)*opening;
    // World-space tracking. The old arena camera recentred the hero towards
    // the origin, which puts a hero at the edge of an extended map off-screen.
    if(act)target=ActFocus(r,approach);
    const bool snap=act&&(LastBiome!=MarchesSector || LastSeed!=r.seed || (Focus-target).SizeSquared()>100);
    Focus=game&&!snap?FMath::Vector2DInterpTo(Focus,target,dt,11):target;
    float j=viewPrefs.reducedMotion?0.f:rumble*o.shake*.008f;
    // Keep the follow camera current underneath the travelling shot. No
    // catch-up or snap when we hand the view back to the player.
    Pitch=FRotator(game?(cellar?-59.f:-55.f+23*opening+reveal*(34.f+arc*10.f)):-3.5f,
        reveal*(21.f-33.f*arc)-12*closing,0);
    if(entryCode>=0&&viewPrefs.reducedMotion&&reveal>0)Pitch=FRotator(-55.f+13.f*reveal,0,0);
    Pitch.Pitch+=37*closing;
    FVector focal=game?FVector(Focus.X+j*FMath::Sin(145*time),Focus.Y+j*FMath::Cos(103*time),.52+1.6*opening):FVector(0,-height*FMath::Min(1.778f,aspect)*.21f,1.12);
    if(fittingRoom)focal=FVector(0,4.03,1.035);
    // Lead the outgoing shot before the cinematic bars close in. Never
    // pull a separated player toward another party's encounter.
    if(lensWeight>0){
        const double lead=.36*lensWeight*(1.-FMath::SmoothStep(2.17f,flight::Entrance+.45f,entryAge));
        focal=FMath::Lerp(focal,throneFocus,lead);
    }
    focal=FMath::Lerp(focal,throneFocus,double(reveal));
    focal=FMath::Lerp(focal,remains+FVector(-.87,0,1.27),double(closing));
    if(lensWeight>0)
        height=arcFrame(entryCode,entryAge,entryFeet,focal,Pitch,dist,aspect,height,lensWeight);
    Fov=FMath::RadiansToDegrees(2.f*FMath::Atan(height*aspect*.5f/dist));
    Camera=(focal-Pitch.Vector()*dist)*100;
    if(closing>0){
        // The last hit may put a gate banner between the camera and the
        // party. Clear the foreground as the camera lowers. Keep at least
        // 5.5 m in front of the focal point for all four sets of weapons,
        // and leave the entire floor visible even in a narrow window.
        const auto view=Pitch.Vector();
        const double slope=-view.Z+view.Size2D()*height/(2*dist);
        const double limit=(Camera.Z-70.)/FMath::Max(.01,slope);
        tableauNear=float(FMath::Min(100.*(dist-5.5),limit)*closing);
    }
    const bool studio=fittingRoom&&sanctuary.Mesh;
    if(studio){
        // Frame x44..512, drawn in camera space to preserve the same crop on ultrawide.
        const double depth=dist+4,unit=6.95*depth/(900*dist);
        const auto centre=Camera*.01+Pitch.RotateVector(FVector(depth,-522*unit,87*unit));
        sanctuary.Poses.Emplace(Pitch,centre*100,FVector(1,472*unit,708*unit));
        sanctuary.Dye.Append({1.04f,1.04f,1.04f,0.f,0.f,0.f});
    }
    sanctuary.Flush();
    const int sector=studio?-7:act?MarchesSector:cellar?-4:throne?-5:game?r.biome:-1;
    BuildDecor=quality!=ui.quality || LastBiome!=sector || LastSeed!=r.seed || (act&&(terrainKey!=r.act.terrain||soundMap.plan!=r.act.plan));
    if(!effectBatch&&(LastBiome!=sector||snap))ResetEffects();
    quality=ui.quality;
    LastBiome=sector;
    LastSeed=r.seed;
    if(act){
        audible=advancing;
        listener=pt(r.p);soundMap.plan=r.act.plan;soundMap.terrain=terrainKey=r.act.terrain;
        mix=1.f/(1.f+.045f*r.nEnemies);
        if(BuildDecor){
            region=-1;buzzed=false;heralded=false;
            buildingTerrain=true;
            Marches(r);
            buildingTerrain=false;
            if(loam&&!loam->IsRegistered()&&flight::wildFen(r.act)&&loam->GetNumSections())
                loam->RegisterComponent();
            for(auto& layer:terrain)layer.Flush();
        }
        if(flight::wildFen(r.act)){
            // The camera is local. Keep the footprint from placeBuildings
            // and cut away only the obstructing walls, never the collision.
            const int sector6=terrainStudy(r);
            const bool modules6=AvailableLand(sector6);
            if(flight::crossing(r.act)){
                if(modules6)Landmarks(r,ui,sector6);
                #include "CrossingDecor.inl"
            }
            const auto& box=flight::land(r.act).solids[0];
            const FVector centre=pt(box.p),front=pt(box.axis),up=FVector::UpVector;
            const FVector across=FVector::CrossProduct(up,front);
            const auto local=[&](FVector p){
                const auto delta=p-centre;
                return FVector(FVector::DotProduct(delta,front),FVector::DotProduct(delta,across),delta.Z);
            };
            const auto eye=local(Camera*.01);
            const bool open=!BuildDecor&&batch[MarshLodge].Mesh&&batch[MarshLodge].Mesh->GetInstanceCount()==0;
            const double pad=open?.60:.32;
            const auto behind=[&](V location){
                const auto base=local(pt(location));
                if(base.SizeSquared2D()>196.)return false;
                // The eaves overhang the log walls. Sample the view ray at
                // knee level, at the windows, at the eaves and at the ridge.
                for(double z:{.28,1.65,3.25,4.8,6.1}){
                    if(eye.Z<=z)break;
                    const auto hit=FMath::Lerp(base,eye,z/eye.Z);
                    const double width=z<3?box.half.x:z<4?3.53:z<5?2.6:1.35;
                    if(FMath::Abs(hit.X)<width+pad&&FMath::Abs(hit.Y)<(z<3?box.half.y:3.69)+pad)return true;
                }
                return false;
            };
            bool cut=behind(r.p)||(modules6&&inDangerSight(r,centre,4.4));
            if(ui.lobby.playing)for(int seat=0;seat<4&&!cut;++seat)
                if(ui.lobby.mask&(1<<seat))cut=behind(ui.lobby.party[seat].pose.p);
            if(!cut){
                const auto hut=centre-up*.24;
                if(modules6)Facade(sector6,centre-up*.077,front,1.);
                else Show(MarshLodge,hut,1.36,silk,ink(0x0a0a13),front.Rotation());
                Show(Glimmer,hut-front*2.86+up*1.96,3.4,ink(0xffa53f,.55f));
            }else{
                // A top-down section retains the doorway and the exact
                // solid outline. Its floor stays below combat indicators.
                const auto angle=front.Rotation();
                const double length=2*box.half.x,depth=2*box.half.y;
                auto timber=[&](double x,double y,double h,double sx,double sy,C tone){
                    Show(Ray,centre+front*x+across*y+up*h,FVector(sx,sy,1),tone,black,angle);
                };
                timber(0,0,.014,length,depth,ink(0x281c1c));
                for(int plank=0;plank<12;++plank)
                    timber((plank-5.5)*length/12,0,.021,length/12-.024,depth-.31,ink(0x50332b,.80f+.08f*(plank%3)));
                for(int sign:{-1,1}){
                    timber(0,sign*(box.half.y-.105),.04,length,.21,ink(0x98633e));
                    timber(sign*(box.half.x-.115),0,.04,.23,depth,ink(0xa57148));
                    for(int end:{-1,1})
                        timber(sign*(box.half.x-.17),end*(box.half.y-.17),.053,.34,.34,ink(0x543129));
                }
                timber(-box.half.x+.17,0,.048,.34,1.19,ink(0xd09656));
            }
        }
    }else if(!cellar&&!throne&&!studio)Scenery(game?r.biome:0,game?r.seed:1167,game);
    if(game){
        const float step=advancing?dt:0.f;
        const float effects=o.intensity*.01f*(quality==0?.3f:quality==1?.65f:1.f)*(viewPrefs.reducedFlash?.52f:1.f);
        if(act&&!settling){
            MarchLife(r,step,effects*viewPrefs.decorGain());
            if(r.campaign.chapter)Omens(r,ui);
        }
        if(!settling)Combat(r,step,effects,ui.lobby);
        else if(ui.finale()){
            ResetEffects();
            // Final tableau. Keep the actual party and equipment, but stage
            // the portraits independently of distance, death or spectator mode.
            const int mask=ui.lobby.playing&&ui.lobby.mask?ui.lobby.mask:1;
            const float arrive=FMath::SmoothStep(.23f,1.01f,ending);
            int seats=0,order=0;
            for(int seat=0;seat<4;++seat)seats+=(mask>>seat)&1;
            for(int seat=0;seat<4;++seat)if(mask&(1<<seat)){
                const auto actor=ui.lobby.playing&&ui.lobby.mask?ui.lobby.party[seat].pose:sail::Avatar::read(r,0);
                const float side=order++-.5f*(seats-1);
                const auto position=remains+spin(-12).RotateVector(FVector(-1.3+side*side*.37,side*1.99,-.15));
                Motion pose{};pose.yaw=168+side*11;
                pose.gesture=.55f*FMath::Sin(FMath::SmoothStep(.68f,2.18f,ending)*UE_PI);
                pose.gait=time*1.4f;
                if(arrive>.01f){
                    Show(Disc,position,.79*arrive,ink(0x231b26));
                    Show(Arc,position+FVector(0,0,.09),.95*arrive,gold,black,spin(90*time+60*seat));
                    actingSeat=seat;
                    Hero(pose,actor.pilot,position,1.27f*arrive,ink(0xffbe75,.09f),false);
                }
            }
        }
        if(settling&&r.campaign.ruler()>=0&&ending<1.42f)
            Curtain(r.campaign.ruler(),remains,ending,ui.farewell(),effects);
        // Leave the dying figure and its own motif alone. The old trophy
        // previously cut through the body at mid-swing. Keep the party,
        // camera, final pose, title and return on their original clocks.
        const float salute6=r.campaign.final()&&arcReady?FMath::SmoothStep(.92f,1.17f,ending):1.f;
        if(ending>0&&ui.finale()&&salute6>.001f){
            const float t=FMath::Clamp(ending/ui.VictoryDuration,0.f,1.f);
            const auto up=FVector::UpVector;
            const auto ghost=ink(0x75d7d1,1.12f);
            const float fade=1-FMath::SmoothStep(.03f,.58f,t);
            const auto soul=remains+up*(1.62+5*t*t);
            if(fade>.001f){
                // Dissolve the curse before the group poses for the tableau.
                Show(Glimmer,soul,4*fade*salute6,ghost*(.24f+.28f*effects));
                for(int k=0;k<9;++k){
                    const float phi=k*UE_TWO_PI/9+3*t;
                    const auto echo=soul+radial(phi,1.84f*fade)+up*(k%3*.42);
                    Show(SoulRibbon,echo,FVector(.32,.39,.67)*(fade*salute6),ghost*.43f,ghost*.23f,spin(phi*57));
                }
            }
            crownScale6=salute6;
            Show(Diadem,remains+up*(.12+3.2*fade),1.39*salute6,gold,black,FRotator(0,160*t,18*fade));
            Show(Arc,remains,(1.5+8*t)*salute6,gold*(1-t),black,spin(126*t));
            Show(Glimmer,remains,4.62*salute6,gold*.43f);
            // The three beacons answer the falling crown. Keep the fan on
            // the far side of the landing, above the owner and victory text.
            const float swell=salute6*FMath::SmoothStep(.03f,.37f,t)*(1-FMath::SmoothStep(.73f,.99f,t));
            if(swell>.001f){
                const auto heart=remains+FVector(1.07,0,1.22+1.63*fade);
                const FLinearColor pearl=ink(0xffedb9,1.71f);
                const float radiance=swell*(.46f+.54f*effects);
                if(quality&&effects>.1f)for(int n=0;n<18;++n){
                    const float cinderAngle=n*2.39996f+1.64f*t;
                    const auto glintPoint=heart+radial(cinderAngle,(1.32f+.53f*(n%5))*swell)+up*(2.82*t+.34*(n%7));
                    Show(Gem,glintPoint,(.72+.23*(n%3))*swell,pearl*radiance,black,spin(27*n+280*t));
                }
                Show(Glimmer,heart,5.8*swell,pearl*(.36f*radiance));
                for(int k=0;k<3;++k){
                    const float u=FMath::SmoothStep(.05f+.09f*k,.49f+.09f*k,t);
                    const float roll=(k-1)*46.f+73*u;
                    const auto halo=heart+up*(.21*k);
                    const float extent=.85f+.87f*k+1.42f*(1-u);
                    Show(Arc,halo,extent*(.6+.4*swell),(k==1?ice:gold)*radiance,
                        black,FRotator(58,-12*closing,roll));
                    if(quality&&effects>.08f)
                        Show(Oath,halo,extent,pearl*(.19f*radiance),black,FRotator(58,-12*closing,-roll));
                }
                for(int side:{-1,1}){
                    const int plumes=5+quality*2;
                    for(int k=0;k<plumes;++k){
                        const float u=float(k)/(plumes-1);
                        const float open=FMath::SmoothStep(.04f+.16f*u,.34f+.14f*u,t);
                        if(open<.01f)continue;
                        const float shed=FMath::SmoothStep(.58f+.12f*u,1.f,t);
                        const auto root=heart+FVector(.1,side*(.57+u*1.68+.91*shed),.84*u+1.78*shed);
                        const auto tip=FVector(.61,side*(1.12+2.82*open-.86*u),-.84+3.61*u+1.57*(1-open));
                        const auto facing=FRotationMatrix::MakeFromZY(tip,FVector(0,-side*tip.Z,side*tip.Y)).Rotator();
                        const auto hue=(ghost*(1-u)+pearl*u)*(.52f+.48f*effects);
                        const float width=(.83f+.33f*u)*swell;
                        Show(Plume,root,FVector(.47,width,tip.Size()*open*swell),hue,ghost*(.071f*radiance),facing);
                        if(quality&&effects>.1f)
                            Show(Reliquary,root+tip*open*swell,.34*swell,pearl,black,spin(k*29+time*84));
                    }
                }
            }
            for(int i=0;i<10+quality*7;++i){
                float a=i*2.4f+t*3.5f;
                auto q=remains+radial(a,(2+3*t)*(.4f+.18f*(i%5)))+up*(.4+9*t*t+.44*(i%6));
                Show(Bolt,q,FVector(.046,.046,.24)*((1-t)*salute6),i%2?ghost:gold,black,spin(52*i));
                if(i%4==0)Show(WardenMask,q,.45*(1-t)*salute6,ghost,ghost*.14f,spin(180+35*t));
            }
        }
        if(ui.lobby.playing&&(ui.networkPrefs&2)&&ui.lobby.pingTime>0){
            Show(Ring,pt(ui.lobby.marker,.16f),.85+.19*FMath::Sin(9*time),ice);
            Show(Bolt,pt(ui.lobby.marker,1),FVector(.09,.09,2),ice);
        }
        if(ui.lobby.playing&&!settling&&reveal<.92f){
            for(int i=0;i<4;++i)if(ui.lobby.mask&(1<<i)){
                auto actor=ui.lobby.party[i].pose;
                if(i==ui.lobby.seat)actor.p=r.p;
                Animate(actor,party[i],step,effects,i!=ui.lobby.seat);
            }
        }
    }
    else
    {
        solo={};
        const int model=ui.menuPilot();
        const auto& display=studioPoses[model];
        solo.yaw=(fittingRoom?display.yaw:184.f)+(fittingRoom&&ui.access.reducedMotion?0:FMath::Sin(time*.48f)*6);
        for(auto& pose:party)pose={};
        if(ui.page==sail::Page::Beast){
            const int id=ui.beast;
            const float scale=id==6||id==4?1.55f:id>=15?1.12f:1.26f;
            if(!castRig->Draw(FMovingCast::Foe+id,0x400000000ull+id,FVector(0,0,.02),178+17*FMath::Sin(time*.63f),scale,silk,black,{}))
                Show(Foe+id,FVector(0,0,.02),scale,silk,black,FRotator(0,178+17*FMath::Sin(time*.63f),2*FMath::Sin(time*2)));
            Show(Ring,FVector(0,0,.03),1.3,gold);
            Show(Arc,FVector(0,0,.04),1.18,ice,black,spin(time*23));
        }else if(fittingRoom)Hero(solo,model,FVector(0,display.offset,0),display.size,black,false);
        else Hero(solo,model,FVector::ZeroVector,model==1?1.06f:1.f,black,false);
        ResetEffects();
    }
    castRig->End();
    if(act){
        for(auto& layer:arcMeshBatches)layer.Flush();
        for(auto& layer:district)layer.Flush();
    }
    for(int m=0;m<Count;++m) if(m<Court || m>Sky || BuildDecor) batch[m].Flush();
}
// One planted foot in world space while the other catches up. Render only.
// Corrections and dashes replant both feet instead of stretching a leg.
void FWindStage::StepPair::advance(FVector pos,float facing,float dt,float hip,float width,bool slide)
{
    landed=false;seen=true;
    const auto delta=pos-previous;
    const float distance=float(delta.Size());
    previous=pos;yaw=facing;
    const auto right=spin(yaw+90).Vector();
    auto rest=[&](int j){return pos+right*(j?width:-width);};
    if(!planted||slide||distance>1.28f*hip){
        for(int j=0;j<2;++j){ground[j]=rest(j);toe[j]=yaw;}
        phase=1;weight=0;travel=FVector::ZeroVector;planted=true;return;
    }
    if(dt<=0)return;
    if(distance>.001f)travel=delta.GetSafeNormal();
    weight=FMath::FInterpTo(weight,FMath::Min(1.f,distance/(dt*hip*5.6f)),dt,19);
    if(phase>=1){
        int freeFoot=1-moving;
        auto offset=[&](int j){return float((ground[j]-rest(j)).Size());};
        if(offset(moving)>offset(freeFoot)+hip*.19f)freeFoot=moving;
        if(offset(freeFoot)>hip*.12f){
            moving=freeFoot;phase=0;from=ground[moving];startYaw=toe[moving];
        }
    }
    if(phase<1){
        phase=FMath::Min(1.f,phase+FMath::Max(dt*6.6f,distance/(hip*.84f)));
        landed=phase>=1;
        const auto target=rest(moving)+travel*(hip*.39f*weight);
        const float eased=phase*phase*(3-2*phase);
        ground[moving]=FMath::Lerp(from,target,eased);
        toe[moving]=startYaw+FMath::FindDeltaAngleDegrees(startYaw,yaw)*eased;
        ground[moving].Z+=FMath::Sin(phase*UE_PI)*hip*(.08f+.14f*weight);
    }
}
FQuat FWindStage::StepPair::joint(FVector pos,int leg,float height,float lateral)const
{
    if(!planted)return FQuat::Identity;
    FVector diff=spin(yaw).UnrotateVector(ground[leg]-pos)-FVector(0,lateral,0);
    diff.Z=0;
    const auto reach=diff.GetClampedToMaxSize(height*.56);
    const auto drop=FMath::Sqrt(FMath::Max(.001,double(height*height)-reach.SizeSquared()));
    return FQuat::FindBetweenNormals(-FVector::UpVector,(reach-FVector(0,0,drop)).GetSafeNormal());
}
void FWindStage::Hero(const Motion& motion,int id,FVector pos,float scale,C light,bool dodge,float depth6)
{
    const auto& [yaw,gait,stride,swing,gesture,turn,shots,casts,shifts,walkers,steps,windup,stagger,shift,balance]=motion;
    const float h=(id==1?.82f:1.f), w=id==1?1.12f:1.f;
    const auto& style=bearings[id];
    const float foot=FMath::Sin(gait)*stride;
    const FQuat root=spin(yaw+turn).Quaternion();
    const FVector dashAxis=root.UnrotateVector(balance.dashDir);
    const float drive=dodge?FMath::Max(.21f,balance.drive):balance.drive;
    const float forward=float(dashAxis.X)*drive,dashSide=float(dashAxis.Y)*drive;
    const float settle=FMath::Sin(balance.land*UE_PI);
    const float quiet=(1-stride)*(1-drive)*(1-FMath::Max(gesture,FMath::Max(swing,shift)));
    const float cycle=(steps.planted?balance.breath:time)*style.tempo+id*.71f;
    const float inhale=FMath::Sin(cycle)*quiet,drift=FMath::Sin(cycle-.73f)*quiet;
    const float bob=.019f*inhale+style.step*foot*foot+style.lift*drive-.058f*settle;
    const float flourish=FMath::Sin(gesture*UE_PI);
    // Fire already applied damage this frame. Start at contact, then recover.
    // Strike on contact, ease the wrist and torso out of the follow-through together.
    const float cut=swing*swing*(3.f-2.f*swing);
    const float wind=windup-.35f*cut;
    float bend=1.9f*inhale-5*stride-11*cut+7*windup+13*stagger-style.dip*forward-8*settle;
    // A separate secondary action. Fast extension, softer return and a
    // counter-rotation of the free arm. Feet keep their existing support.
    constexpr float twist[]={-26,15,-23,19,8,-35,-14,33,-21};
    constexpr float stance[]={-12,-18,6,13,16,-14,-9,-13,11};
    const float snap=FMath::SmoothStep(.05f,.82f,shift)*(1-FMath::SmoothStep(.82f,1.f,shift));
    const float echo=FMath::Sin(shift*2*UE_PI)*shift;
    // Shoulder line, casting lean and release weight for each school.
    // Avoid summing every pose at full intensity during a simultaneous
    // shot, cast and dodge. Keep the shoulders free for the power.
    constexpr float recoilPitch[]={-2,-11,6,8,-6,-9,7,-2,10};
    constexpr float windYaw[]={23,9,-22,14,13,32,-14,36,-19};
    constexpr float reachRoll[]={-7,9,-18,-11,7,-12,10,15,-12};
    const float attack=1-.67f*FMath::Max(snap,flourish);
    const float arc=windYaw[id]*(windup-.94f*cut)*attack;
    bend+=stance[id]*snap+5*flourish+recoilPitch[id]*(cut-windup)*attack;
    const FRotator torso(bend,2*drift-6*foot+arc+twist[id]*(snap-.45f*flourish)-9*dashSide,
        3*foot+6*stagger+10*echo+style.dip*dashSide+7*balance.lean+reachRoll[id]*(flourish-.57f*cut));
    const FQuat spine=torso.Quaternion();
    const FVector waist(0,0,.84*h);
    const auto jointAt=[&](FVector p){return waist+spine.RotateVector(p-waist);};
    const auto pigment=silk*(id==4?.93f:1.04f);
    const auto actor=sillage::probe::Hero(actingSeat);
    FMovingCast::FInput input;
    input.timing=balance.timing;input.drawDepth6=depth6;
    input.dodgePhase=balance.dodgePhase;
    input.attack=swing;input.prepare=balance.timing.draw;input.cast=gesture;input.skill=shift;
    input.hit=stagger;input.dodge=drive;input.guard=id==0&&gesture>.05f?.65f:balance.studyGuard;
    if(balance.returnTime>0)input.rise=1-balance.returnTime;
    input.weapon=light;input.weapon.A=1;
    // Rotate at the rig's chest hinge only. Feet and weapon attachments
    // stay in the sampled hierarchy, even while changing direction.
    const int beat=balance.weaponMotion.beat;
    const float effort=cut*attack*(1-drive)*(1-stagger)*(viewPrefs.reducedMotion?.32f:1.f);
    if(id==0&&beat==flight::SwordFinish)input.bend=FRotator(-5,-9,2)*effort;
    if(id==1&&beat==flight::LoadedAxe)input.bend=FRotator(-8,3,3)*effort;
    // The Ravager now carries the entire weight transfer in both axe takes.
    const bool rigged=castRig.IsValid()&&castRig->Draw(id,actor,pos,yaw+turn,scale,pigment,light,input);
    const auto part=[&](int model,FVector pivot,FRotator rot,float z)
    {
        const FQuat q=rot.Quaternion();
        FVector anchor=pivot-q.RotateVector(pivot);
        if(model==Guard||model==Weapon)anchor+=jointAt(pivot)-pivot;
        anchor.Z+=z;
        if(rigged)return;
        if(sillage::probe::active&&(model==LeftLeg||model==RightLeg)){
            const int j=model==RightLeg;
            const double side=j?1.:-1.;
            auto sole=[&](double x,double y){return pos+root.RotateVector(anchor+q.RotateVector(FVector(x,y*w*side,0)))*scale;};
            sillage::probe::Foot(actor,j,sole(-.16553,.21091),sole(.25673,.16120),drive<=.05f&&(!steps.planted||steps.phase>=1||steps.moving!=j));
        }
        Show(model+id,DrawPoint6(pos+root.RotateVector(anchor)*scale,depth6),scale*depth6,pigment,light,(root*q).Rotator());
    };
    Show(Disc,pos+FVector(.1,.04,.006),FVector(.54,.432,1)*scale,ink(0x121621));
    Show(Disc,pos+FVector(.52,.19,.003)*scale,FVector(.91,.37,1)*scale,ink(0x1a2530),black,spin(20));
    part(Body,waist,torso,bob);
    for(int j=0;j<2;++j){
        const double y=(j?.18:-.18)*w;
        const FVector pivot(0,y,.84*h);
        auto leg=steps.joint(pos,j,.84f*h,float(y));
        if(drive>.001f){
            // Extend the leading foot and draw the trailing knee up. Never
            // move the contact anchors used for the next planted step.
            const float lead=j?15.f:-24.f;
            leg=FRotator(lead*forward,0,-lead*dashSide).Quaternion()*leg;
        }
        const auto toe=leg.RotateVector(FVector(.256,0,0));
        const double clearance=FMath::Abs(toe.Z)*(toe.Z>0?.65:1.);
        double raise=(steps.planted?steps.ground[j].Z:0)+clearance-(pivot-leg.RotateVector(pivot)).Z;
        raise+=drive*(style.lift+(j?0.f:.054f));
        part(j?RightLeg:LeftLeg,pivot,leg.Rotator(),float(raise));
    }
    auto sword=id==2 || id==3? FRotator(8*cut+bend,-12*wind,3*cut):FRotator(bend-21*cut+10*wind-7*foot,-60*wind-15*cut,24*cut);
    const FRotator poses[]={{8,-61,31},{-46,-14,9},{38,17,-22},{30,-32,31},{54,13,-26}};
    const FRotator other[]={{-64,54,-22},{25,32,-32},{-73,-95,22},{47,-16,42}};
    sword+=(id<5?poses[id]:other[id-5])*flourish;
    // Auto-attacks resolve on contact. Follow through in the weapon's own
    // plane and let the off hand counterbalance the weight on recovery.
    FRotator counter(0,0,0);
    if(id==0){sword+=FRotator(9*wind,-26*cut,11*wind);counter=FRotator(-9*cut,14*wind,0);}
    if(id==1){sword+=FRotator(36*wind-15*cut,21*cut,9*foot);counter=FRotator(20*wind,-13*cut,7*cut);}
    if(id==2){sword+=FRotator(15*wind,11*cut,0);counter=FRotator(18*wind,-38*wind,12*cut);}
    if(id==3){sword+=FRotator(27*wind-20*cut,21*wind,25*cut);counter=FRotator(14*cut,8*cut,-18*cut);}
    if(id==4){sword+=FRotator(29*wind-22*cut,32*wind,0);counter=FRotator(14*cut,12*wind,-13*cut);}
    if(id==5){
        // Alternate dominant hand. The trailing axe counters the forward
        // chop instead of repeating the same bilateral swing every time.
        const float side=beat==flight::PlainBeat?(shots%2?1.f:-1.f):flight::returningBeat(beat)?-1.f:1.f;
        sword+=FRotator((-27-25*side)*wind,(-54-33*side)*cut,17*foot);
        counter=FRotator(29*side*wind,(-34-37*side)*cut,23*cut);
    }
    if(id==6){sword+=FRotator(34*cut,17*wind,-25*cut);counter=FRotator(43*windup-21*cut,-22*flourish,8*cut);}
    if(id==7){sword+=FRotator(16*wind,-83*wind-25*cut,-28*cut);counter=FRotator(24*windup,55*wind,18*flourish);}
    if(id==8){sword+=FRotator(-37*cut,28*wind,18*foot);counter=FRotator(47*flourish+25*windup,33*snap,-8*drift);}
    const FRotator second[]={{26,-54,11},{-31,24,22},{53,-18,-14},{47,37,19},
        {65,-8,21},{33,-72,19},{-33,-36,42},{23,69,-37},{49,21,38}};
    sword+=second[id]*snap+FRotator(20*echo,-15*echo,12*echo);
    // Offset wrist and guard timing. Recover the off hand after the weapon.
    const float trail=FMath::Sin(swing*UE_PI);
    sword+=FRotator(style.weapon*drift-16*forward+7*settle,style.sweep*drive+9*dashSide,4*drift-12*dashSide);
    counter+=FRotator(style.guard*inhale+20*forward+style.guard*trail,
        -.55f*style.sweep*drive+style.guard*trail,-3*drift+17*dashSide);
    // The staff stays upright in the travelling pose. Drive both hands
    // from the same shoulder line, with a delayed wrist as the torso settles.
    const float intent=FMath::Clamp(cut+snap+flourish+drive,0.f,1.f);
    if(id==3||id==8){
        const double rest=1.-intent;
        sword.Roll*=1.-.86*rest;
        sword.Yaw*=1.-.62*rest;
        sword.Pitch*=1.-.74*rest;
    }
    sword.Pitch+=trail*(id==1||id==4?14:6)-4*settle;
    sword.Yaw+=trail*(id==7||id==5?-15:7);
    counter.Yaw-=trail*6;
    // The nine authored bodies include the headgear, shoulder pieces and weapons.
    part(Weapon,{0,.36*w,1.38*h},sword,bob);
    part(Guard,{0,-.36*w,1.38*h},FRotator(7*foot-8*cut+bend+19*flourish+(id==5?42*wind:0),id==5?88*cut:12*cut,flourish*26)+counter+FRotator((id==1?57:29)*snap,-twist[id]*snap,23*echo-27*snap),bob);
}
void FWindStage::Scenery(int biome,uint32 seed,bool game)
{
    static const int ground[]={0xbedaca,0xf4c2a3,0xc0adea,0xc1ddff,0xee9982};
    static const int leaves[]={0xb5dcaf,0xff9138,0xab7ee7,0x99c4ea,0xff5637};
    const auto turf=ink(ground[biome],game?.72f:.86f);
    auto leaf=ink(leaves[biome]);
    Show(Court,{0,0,0},1,turf);
    if(game && biome) Show(Bastion+biome-1,{0,0,0},1,biome==4?silk*.55f:turf*.83f,black,spin(float(seed%360)));
    FRandomStream stream(seed+biome*4317u);
    auto rng=[&](double a,double b){return float(stream.FRandRange(a,b));};
    if(!game)
    {
        Show(Sky,{80,0,0},1,silk);
        Show(Disc,{65,5.9,13.68},3.86,ink(0xffd295,2.44f),black,FRotator(90,0,0));
        Show(Ridge,{50,-1,0},FVector(.95,1.34,.31),silk*.37f,ink(0x6b7c91));
        for(int i=0;i<7;++i)
        {
            double y=-15+i*4.75;
            Show(Keep,{25+4.1*FMath::Sin(i*4.f),y,0},rng(.21f,.52f),ink(0x7493a8),ink(0x394e6a),spin(i*39));
            Show(Rampart,{19,y,0},.64,ink(0x657080),ink(0x2d485a));
        }
        for(int i=0;i<27;++i)
        {
            float y=rng(-17,17),x=rng(6,18);
            if(y>-3 && y<6.9f) continue;
            Show(i%4?Pine:Elder,{x,y,0},rng(.46f,1.16f),ink(0x6697aa),ink(0x1b3448));
        }
        for(int side:{-1,1})
        {
            Show(Spire,{3.4,3.48*side,0},1,ink(0x8295af),ink(0x172432));
            Show(Standard,{2.9,2.87*side,0},.68,silk);
            Show(Brazier,{1,1.97*side,0},.61,silk);
            for(int j=0;j<14;++j)
            {
                float h=FMath::Fmod(time*(.75f+.3f*(j%4))+j*.36f,1.7f);
                Show(Bolt,FVector(.88+.14*FMath::Cos(j*2.43f),1.97*side+.165*FMath::Sin(j*4.5f+h*3),.9+h),
                    FVector(.055,.044,j%3?.12:.24)*(1.05-h*.55),ink(j%3?0xffac17:0xff5a11,3.8f),black,FRotator(12*FMath::Sin(time*6+j),0,0));
            }
            for(int i=0;i<13;++i)
            {
                const float y=side*rng(1.26,3.28);
                Show(i%3?Moss:Grave,{rng(-2,4),y,0},rng(.31,.79),ink(0x7fadc7),black,spin(rng(0,360)));
            }
        }
        Show(Disc,{0,0,.001},1.17,ink(0x28353d));
        Show(Edge,{0,0,.004},1.135,gold);
        Show(Seal,{0,0,.003},1.08,ink(0xc5995d));
    }
    else
    {
        for(int i=0;i<72;++i)
        {
            float a=(i+.12f)*UE_TWO_PI/72;
            float k=rng(.54,1.03), facing=rng(0,360);
            auto pos=radial(a,rng(21.64,22.88));
            const bool front=pos.X<-.58*FMath::Abs(pos.Y);
            if(front) k*=.52f;
            int kind=i%12==0?Brazier:i%8==1?Standard:i%5==0?Spire:Grave;
            if(biome==2 && kind==Grave && i%2) kind=Crystal;
            Show(kind,pos,k,kind==Grave?turf:silk,black,spin(kind==Standard?FMath::RadiansToDegrees(a):facing));
            Show(Disc,pos+FVector(.21,.08,0),FVector(1.02,.74,1)*k,ink(0x293539));
            if(quality==0||(quality==1&&i%2))continue;
            auto tree=radial(a,rng(26,32));
            int outer=biome==0?(i%4==0?Elder:Pine):biome==1?(i%3==0?Elder:Rampart):biome==2?Crystal:biome==3?Pine:(i%4==0?Brazier:Spire);
            auto variant=biome==1 && outer==Elder?ink(0xff9633,1.6f):biome==3?ink(0xadc6e8,2):turf;
            Show(outer,tree,k*rng(1.36,2.2),variant,biome==3?ink(0x435466):black,spin(outer==Rampart?FMath::RadiansToDegrees(a):facing));
            if(pos.X>0 && i%5==0) Show(biome==3 || biome==0?Pine:Keep,tree*1.41,1.24,turf,black,spin(facing));
        }
        for(int i=0;i<(quality==0?0:quality==1?110:260);++i)
        {
            float a=rng(0,UE_TWO_PI);
            float radius=i<37?rng(2,18.8):rng(19.65,24.6);
            auto place=radial(a,radius);
            float k=rng(.43,1.51)*(i<37?.42f:1.f);
            Show(biome==4?Grave:Moss,place,k*(biome==4?.32f:1.f),leaf,black,spin(a*93));
        }
        Show(Edge,{0,0,.031},20.1,ink(0xffbf70,.85f));
        Show(Seal,{0,0,.026},20.42,ink(0xf2cd82));
        for(int i=0;i<48;++i)
        {
            auto loc=radial(i*UE_TWO_PI/48,20.7f);
            loc.Z=.036;
            Show(Bolt,loc,FVector(i%4?.22:.52,.09,.13),gold,black,spin(i*7.5f));
        }
    }
    for(int i=0;i<(quality==0?0:quality==1?32:game?142:56);++i)
    {
        float h=FMath::Fmod(time*rng(.32f,.82f)+rng(0,4),4.f);
        FVector p=game?radial(rng(0,UE_TWO_PI),rng(5,21)):FVector(rng(-2,6),rng(-4,4),0);
        p.Z=(game && biome==3)?4-h:h;
        p.Y+=.44*FMath::Sin(h*2+i);
        float size=(game?.041f:.016f)*FMath::Sin(h*UE_PI*.25f);
        Show(Bolt,p,FVector(.64,.69,1.44)*size,(game && biome==3?silk:gold)*1.52f,black,spin(time*65+i*77));
    }
}
#include "ReaperWorld.inl"
#include "CombatWorld.inl"

void FWindStage::Burst(const flight::Fx& fx)
{
    using namespace flight;
    if(fx.kind==Supplement){
        // Decorate a fresh Sentence only for actual, credited self-shields.
        if(fx.family==ShieldGain&&fx.owner==fx.recipient&&fx.value>0){
            for(int i=streaks.Num()-1;i>=0;--i){
                auto& wave=streaks[i];
                const auto& cast=wave.fx;
                if(wave.sentenceBatch==effectBatch&&cast.kind==PowerWave&&cast.c.x==8&&cast.c.y<0&&cast.owner==fx.owner&&
                    cast.p.x==fx.p.x&&cast.p.y==fx.p.y){
                    wave.shieldFacets=FMath::Min(4,wave.shieldFacets+1);
                    break;
                }
            }
        }
        return;
    }
    const bool fromTeammate=viewSeat>=0&&fx.owner<4&&int(fx.owner)!=viewSeat;
    if((fx.kind==Hurt&&(viewSeat<0||fx.recipient==4||int(fx.recipient)==viewSeat))||fx.kind==Major)rumble=.34f;
    if(fx.kind==Pulse&&fx.c.x>=15&&FVector2D::DistSquared(Focus,FVector2D(fx.p.x,fx.p.y))<24*24){
        rumble=FMath::Max(rumble,fx.c.x==16?.22f:.095f);
        cueAt(fx.c.x==20?45:46,pt(fx.p),27,fx.c.x==16?.5f:.84f,.85f);
    }
    if(fx.kind==PowerCast&&viewSeat<0){solo.gesture=1;solo.balance.castStart=true;if(sillage::probe::active&&!sillage::probe::active->team)sillage::probe::Gesture(sillage::probe::Hero(0),2);}
    if(!fromTeammate&&(fx.kind==PowerCast || fx.kind==Dash))rumble=FMath::Max(.14f,rumble);
    // Leave gesture and camera feedback intact. The avatar owns all four beats.
    if(fx.c.x==8&&(fx.kind==PowerCast||(fx.kind==PowerWave&&fx.c.y>0)))return;
    if(fx.kind==Fire){
        // Party avatars already receive the authoritative release count.
        // Never advance the solo animation for a teammate's attack.
        if(viewSeat<0){
            if(sillage::probe::active&&!sillage::probe::active->team)sillage::probe::Gesture(sillage::probe::Hero(0),1);
            solo.swing=1;++solo.shots;solo.balance.weaponMotion.queued=fx.attack;
        }else if(fx.owner<4)party[fx.owner].balance.weaponMotion.queued=fx.attack;
        if(fx.c.x<=0)return;
    }
    if(fx.kind==Storm || fx.kind==Alarm) return;
    if(fromTeammate&&!viewPrefs.allyFX&&(fx.kind==Fire||fx.kind==Dash||fx.kind==Impact||fx.kind==Critical||fx.kind==PetStrike))return;
    namespace contact=sillage::contact;
    if(fx.kind==Impact||fx.kind==Critical){
        if(!contact::impact(fx))return;
        if(const int uid=contact::victim(fx)){
            auto& body=tracks.FindOrAdd(uid).response;
            if(!body.start(fx,fromTeammate?viewPrefs.allyGain():1.f,viewSeat))return;
            // An old mark can finish at its recorded location after a death.
            // No spatial reassignment, even when two victims overlap.
            for(int i=streaks.Num()-1;i>=0;--i){
                if(contact::victim(streaks[i].fx)!=uid)continue;
                streaks.RemoveAtSwap(i,1,EAllowShrinking::No);
                break;
            }
        }
    }
    if(streaks.Num()>=(quality==0?66:quality==1?122:190)){
        int rank=fxRank(fx.kind), at=-1;
        float oldest=-1;
        for(int i=0;i<streaks.Num();++i){
            const auto& w=streaks[i];
            int other=fxRank(w.fx.kind);
            if(other<rank||(other==rank&&w.t/w.life>oldest)){at=i;rank=other;oldest=w.t/w.life;}
        }
        if(at<0)return;
        streaks.RemoveAtSwap(at,1,EAllowShrinking::No);
    }
    float life=fx.kind==Heal&&fx.c.y==-11?1.55f:fx.kind==ShardGain?(fx.c.y==1?.24f:1.04f):fx.kind==Major?.88f:fx.kind==PowerWave?(fx.c.x==7?.58f:.42f):fx.kind==PowerCast?.45f:fx.kind==Kill?.56f:fx.kind==Pulse?.45f:
        fx.kind==Chain?.29f+.083f*FMath::Clamp(fx.c.x,0.f,11.f):fx.kind==BoneBurst?.76f:fx.kind==PetEnd?.5f:
        fx.kind==SteamBurst?.64f:fx.kind==StarPrison?.83f:fx.kind==SoulFire?.76f:
        fx.kind==FrostBreak?.53f:fx.kind==EmberPulse||fx.kind==Detonate?.37f:contact::impact(fx)?contact::Duration:.2f;
    if(fx.kind==PowerWave&&fx.c.x==8&&fx.c.y<0)life=42.f/60.f;
    float facing=0;
    int lastModel=-1;
    if((fx.kind==Kill||fx.kind==Major)&&fx.c.x>=1&&fx.c.x<=33){
        facing=deg(fx.b)+180;
        const int uid=int(fx.c.y)/4;
        // A lethal hit can create a response before the first rendered pose.
        if(uid>0)if(const auto* last=tracks.Find(uid);last&&last->seen)facing=last->yaw;
        if(uid>0&&castRig)if(const auto* last=castRig->tracks.Find(sillage::probe::Foe(uid)))lastModel=last->model;
    }
    const int serial=marker++;
    streaks.Add({fx,0,life,serial%43,facing,lastModel,serial});
    if(fx.kind==PowerWave&&fx.c.x==8&&fx.c.y<0)streaks.Last().sentenceBatch=effectBatch;
    marker%=100000;
}
#include "Heraldry.inl"
void FWindStage::Animate(const sail::Avatar& r,Motion& motion,float dt,float effects,bool remote)
{
    using namespace flight;
    auto& [yaw,gait,stride,swing,gesture,turn,shots,casts,shifts,walkers,steps,windup,stagger,shift,balance]=motion;
    actingSeat=0;
    for(int i=0;i<4;++i)if(&motion==&party[i])actingSeat=i;
    const auto actorId=sillage::probe::Hero(actingSeat);
    const int recorded=balance.weaponMotion.queued;
    bool castStart=balance.castStart,skillStart=false;
    balance.castStart=false;
    bool release=&motion==&solo&&recorded>=0;
    if(remote)effects*=viewPrefs.allyGain();
    if(balance.hero!=r.pilot){
        // A late join receives totals. Only increments represent new attacks.
        if(balance.hero>=0){
            steps={};swing=gesture=shift=0;
            for(auto& walker:walkers)walker={};
        }
        balance={};balance.hero=r.pilot;
        shots=r.shots;casts=r.casts;shifts=r.skill.uses;
        yaw=deg(r.dir);
    }
    if(r.shots!=shots){
        if(r.shots>shots){release=true;swing=1;if(sillage::probe::active)sillage::probe::Gesture(actorId,1);}
        else swing=0;
        shots=r.shots;
    }
    if(r.casts!=casts){
        if(r.casts>casts){castStart=true;gesture=1;if(sillage::probe::active)sillage::probe::Gesture(actorId,2);}
        else gesture=0;
        casts=r.casts;
    }
    if(r.skill.uses!=shifts){
        if(r.skill.uses>shifts){skillStart=true;shift=1;if(sillage::probe::active)sillage::probe::Gesture(actorId,3);}
        else shift=0;
        shifts=r.skill.uses;
    }
    float delta=FMath::FindDeltaAngleDegrees(yaw,deg(r.dir));
    yaw=FMath::UnwindDegrees(yaw+delta*(1.f-FMath::Exp(-dt*35.f)));
    steps.advance(pt(r.p),yaw,dt,r.pilot==1?.69f:.84f,r.pilot==1?.202f:.18f,r.dash>0);
    balance.breath+=dt;
    const bool dashing=r.dash>0;
    if(dashing){
        balance.dodgePhase=unitPhase(1-r.dash/(r.longDodge?.2f:.15f));
        balance.dashDir=pt(r.velocity).GetSafeNormal();
        if(balance.dashDir.IsNearlyZero())balance.dashDir=spin(yaw).Vector();
        balance.land=0;
    }else{
        if(balance.dashing)balance.land=1;
        balance.dodgePhase=unitPhase(balance.dodgePhase+dt*4);
    }
    balance.dashing=dashing;
    balance.land=FMath::Max(0.f,balance.land-5.9f*dt);
    balance.drive=FMath::FInterpTo(balance.drive,dashing?1.f:0.f,dt,dashing?38.f:15.f);
    stride=steps.weight;
    const auto localTravel=spin(yaw).UnrotateVector(steps.travel);
    balance.lean=FMath::FInterpTo(balance.lean,float(localTravel.Y)*stride,dt,12.f);
    gait=(steps.moving?UE_PI:0.f)+steps.phase*UE_PI;
    auto footfall=[&](){
        // Query the walker, not the listener. A friend across the junction
        // can be on grass while the local player is still on flagstones.
        const auto footAt=pt(r.p);
        auto nearSite=[&](int id,double radius){
            return (footAt-pt(land(soundMap).sites[id].p)).SizeSquared()<radius*radius;
        };
        int foot=nearSite(7,14)?38:nearSite(5,12)?37:36;
        if(foot==37){
            for(const auto& path:land(soundMap).paths)if(path.a==5||path.b==5){
                const auto a=pt(land(soundMap).sites[path.a].p),b=pt(land(soundMap).sites[path.b].p);
                const auto axis=(b-a).GetSafeNormal();
                const auto projection=FVector::DotProduct(footAt-a,axis);
                if(projection>1.63&&projection<(b-a).Size()-1.63&&
                    (footAt-a-axis*projection).SizeSquared()<1.25*1.25)foot=36;
            }
        }
        if(wideFen(soundMap)){
            const auto& layout=land(soundMap);
            const auto bank=sampleMarsh(layout,r.p.x,r.p.y);
            if(bank.shore<1.2f&&bank.road>1.4f&&!inMarshHall(soundMap,layout,r.p.x,r.p.y))foot=116;
        }
        cueAt(foot,pt(r.p),10,1-r.pilot*.019f,remote?.29f:.84f,!remote);
    };
    auto& stroke=balance.weaponMotion;
    if(release){
        // A peer can skip a Fire event. The authoritative NEXT axe still
        // identifies the stroke that has just landed. No replay on join.
        stroke.queued=recorded>=0?recorded:balance.anticipated;
        if(r.pilot==5&&recorded<0&&returningBeat(stroke.queued)==returningBeat(r.nextBeat))
            stroke.queued=returningBeat(r.nextBeat)?OutwardAxe:ReturnAxe;
        stroke.start(r.reload,bearings[r.pilot].recover,r.pilot==2);
        swing=1;
    }else swing=stroke.advance(swing,dt);
    balance.anticipated=r.nextBeat;
    const float prepare=release?0.f:stroke.anticipation(r.reload);
    if(windup<=0&&prepare>0)cueAt(47,pt(r.p),9,1-r.pilot*.012f,remote?.35f:.72f);
    windup=prepare;
    stagger=FMath::Clamp(r.flash*5.f,0.f,1.f);
    if(!castStart)gesture=FMath::Max(0.f,gesture-dt*2.25f);
    if(!skillStart)shift=FMath::Max(0.f,shift-dt*1.85f);
    const float preview=stroke.preview(r.reload,swing,dt,r.pilot==2);
    balance.timing=heroTiming(r.pilot,stroke.beat,r.nextBeat,swing,preview,r.ticks,r.feast);
    balance.timing.intent=r.pilot==2?(swing>0?0:stroke.bowDraw(r.reload)):windup;
    turn=r.pilot==0 && r.ticks ? -r.ticks*(1080.f/Powers[0].ticks) : 0;
    if(r.ticks)
    {
        const float reach=r.radius;
        const auto centre=r.pilot==0?r.p:r.focus;
        if(r.pilot==7&&(!remote||viewPrefs.allyFX)){
            // advancePower decrements before the frame is presented.
            const float tick=float(FMath::Max(0,Powers[7].ticks-r.ticks-1));
            ReaperScythes(pt(centre,.085f),reach,tick,false,reaperWarning?effects*.42f:effects);
        }
        if(r.pilot==0)
        {
            for(int side:{0,180})
                Show(Slash,pt(centre,side?.64f:1.08f),FVector(reach,reach*.85,1),
                    (side?ice:gold)*(.4f+effects*.73f),black,spin(turn+yaw+side));
        }
        if(r.pilot==6){
            // The ring persists between damage beats. Rising crystals are drawn only on a replicated impact.
            const auto rim=ink(0x88dfff,remote?.34f+.83f*viewPrefs.allyGain():1.4f);
            Show(Edge,pt(centre,.072f),reach,rim,black,spin(time*14));
            if(quality&&effects>.08f){
                const auto origin=pt(centre,.08f);
                const float weather=motion.balance.breath;
                Show(Vapour,origin,reach,rim*(.26f*effects),black,spin(-weather*83));
                for(int j=0;j<4+quality*3;++j){
                    const float flake=FMath::Frac(weather*.82f+j*.421f);
                    const float a=weather*1.7f+2.4f*j;
                    auto flurry=origin+radial(a,reach*(.83f-.48f*flake))+FVector(0,0,2.2*(1-flake));
                    Show(Plume,flurry,.41*FMath::Sin(UE_PI*flake),rim,black,FRotator(49,a*57.296+84,42));
                }
            }
            for(int j=0;j<6;++j){
                const float a=j*UE_PI/3+time*.18f;
                Show(Needle,pt(centre,.11f)+radial(a,reach*.94),FVector(.42,.095,1),rim,black,spin(a*57.296f));
            }
        }
        if(r.pilot==2 || r.pilot==4)
        {
            const bool field=r.pilot==4;
            auto aura=field?gold:ink(0x76ffa2,1.55f);
            Show(Edge,pt(centre,.085f),reach,aura,black,spin(time*32));
            Show(Seal,pt(centre,.09f),reach*.928f,aura*(remote?.21f+.54f*viewPrefs.allyGain():.75f),black,spin(-time*24));
            if(field)
                for(int j=0;j<18*effects;++j)
                {
                    float h=FMath::Fmod(time*1.34f+j*.61f,2.f);
                    auto p=pt(centre,.12f+h)+radial(j*2.4f+time*.4f,reach*.9f);
                    Show(Bolt,p,FVector(.041,.041,.4*(2-h)),gold*(2-h));
                }
        }
    }
    const auto seatColour=ink(viewPrefs.teamColor(actingSeat),1.5f);
    if(!closeup)Show(Ring,pt(r.p,-.16f),remote?.76:.85,remote?(r.hp>0?seatColour:red):r.cooling?ink(0x559caa):ice);
    if(r.invuln>0 || r.shield>0) Show(Arc,pt(r.p),1.09,r.invuln>0?gold:ice,black,spin(time*60));
    if(r.hp>0&&r.skill.active>0){
        const float reach=r.pilot==0?3.f:1.3f;
        Show(Arc,pt(r.p,.19f),reach,r.pilot==0?ice:red,black,spin(-160*time));
    }
    if(r.hp>0&&r.aura>0){
        auto tint=r.burning?ink(0xff6326,1.9f):gold;
        if(!remote)Show(Ring,pt(r.p,.096f),r.aura,tint*.89f);
        Show(Seal,pt(r.p,.104f),r.aura,tint*(remote?.30f:.62f),black,spin(24*time));
        if(!remote||viewPrefs.allyFX>=2)for(int j=0;j<9;++j){
            const float a=time*.42f+j*(2*UE_PI/9);
            const auto p=pt(r.p,.15f)+radial(a,r.aura);
            Show(Bolt,p,FVector(.082,.082,r.burning?.23+.12*FMath::Sin(j*5+time*9):.064),tint,black,FRotator(12,57.3f*a,0));
        }
    }
    for(int i=0;i<5;++i){
        if(r.hp>0&&r.skill.minions[i].life>0){Skeleton(r,walkers[i],i,dt);++companionCount6;}
        else walkers[i].life=0;
    }
    if(r.hp<=0&&!closeup&&!castRig->hideFallen){
        balance.fallen=true;balance.downTime=FMath::Min(1.f,balance.downTime+dt*1.88f);
        FMovingCast::FInput down;down.death=balance.downTime;
        castRig->Draw(r.pilot,actorId,pt(r.p),yaw,1,silk*.74f,black,down);
    }
    if(r.hp>0&&!closeup){
        if(balance.fallen){balance.returnTime=1;balance.fallen=false;balance.downTime=0;}
        balance.returnTime=FMath::Max(0.f,balance.returnTime-2.6f*dt);
        if(r.dash>0||swing>.5f||gesture>.5f||shift>.5f||stride>.5f)balance.returnTime=0;
        Hero(motion,r.pilot,pt(r.p),1,r.flash>0?red*(viewPrefs.reducedFlash?.1f:.36f):black,r.dash>0,
            remote?1.f:localDepth6);
        if(r.pilot!=7&&(castRig->models[r.pilot].batch.Mesh?castRig->pose.landed:steps.landed&&stride>.18f))footfall();
        Mantle(r,motion,dt,effects,remote);
    }
}
void FWindStage::Combat(const flight::Run& r,float dt,float effects,const sail::Cabin& lobby)
{
    const bool coop=lobby.playing;
    using namespace flight;
    if(r.act.active)Beacons(r,effects);
    else Depths(r,effects);
    // The two notches are a stored parry. A single notch is the lesser
    // charge from guarded hits. Readable even with both numbers and FX off.
    if(windingFen(r.act)&&r.pilot==0&&r.art(3)&&r.line.ember>0){
        const bool parried=r.line.ember>5;
        const auto hue=parried?ink(0x8effff,2.25f):gold;
        for(int n=0;n<(parried?2:1);++n){
            const float x=r.p.x-1.08f-.29f*n;
            for(float sign:{-1.f,1.f}){
                const V tip{x+.21f,r.p.y},end{x-.06f,r.p.y+sign*.41f};
                Line(tip,end,.205f,.165f,ink(0x15213c));
                Line(tip,end,.116f,.182f,hue);
            }
        }
    }
    // Own ground markers stay readable independently of the effects slider.
    for(const auto& node:r.line.nodes)if(node.life>0){
        const bool bones=r.pilot==8;
        const auto centre=pt(node.p,.12f);
        auto tone=ink(bones?(node.life<1.5f?0xffad52:0x71ffd0):r.pilot==4?0xff7927:r.pilot==6||r.pilot==2?0x74e3ff:r.pilot==7?0xde91ff:0xffce79,1.6f);
        const bool canGather=bones&&r.art(0)&&r.pending!=9&&r.shield<r.shieldCap();
        if(bones&&!canGather&&node.life>=1.5f)tone=r.art(1)?ink(0xc782ff,1.45f):ink(0x839897,.65f);
        Show(Ring,centre,bones?.59f:.68f,tone);
        if(bones){
            if(canGather)Show(Arc,centre,1.25f,tone*.54f,black,spin(63*time));
            if(node.life<1.5f)Show(Ring,centre,.73f+.18f*node.life,tone);
            if(r.art(1))Show(Seal,centre,.83f,tone*.55f,black,spin(time*32));
            if(r.hollow())Show(Ring,centre,.74f,gold);
            if(canGather){
                const FVector tip=centre+FVector(0,0,1.18+.08*FMath::Sin(time*6));
                for(int side:{-1,1})Show(Bolt,tip+FVector(0,side*.118,.118),FVector(.37,.066,.066),tone,black,FRotator(44,90*side,0));
            }
            Show(WardenMask,centre+FVector(0,0,.6+.10*FMath::Sin(time*6)),.83,silk,tone*.24f,spin(180));
            if(quality)Show(Glimmer,centre+FVector(0,0,.51),1.24,tone*(effects*.58f));
        }else{
            Show(Reliquary,centre+FVector(0,0,.58),.92,tone,black,spin(110*time));
            Show(Seal,centre,1.f+1.2f*(1-node.life),tone*.5f,black,spin(time*80));
        }
    }
    if(r.ritual.phase==1){
        for(int side=0;side<2;++side){
            auto spot=side?r.ritual.b:r.ritual.a;
            C color=(r.ritual.occupied&(1<<side))?ice:gold;
            Show(Ring,pt(spot,.143f),2.55,color);
            Show(Seal,pt(spot,.145f),2.37,color*.75f,black,spin(time*(side?37:-37)));
            Show(Arc,pt(spot,.147f),.4+1.68*r.ritual.progress,color);
        }
    }
    // Low silhouettes let the player see through every projectile barrier.
    const auto* sites=fields(r.biome);
    constexpr int hues[]={0x63e9aa,0xffbc57,0xba8cff,0x68e5ff,0xff7048};
    for(int j=0;j<4&&!r.act.active&&!r.vault.room&&!guardianFloor(r);++j){
        const auto& f=sites[j];
        const C glow=ink(hues[r.biome],r.attune>0?.59f:1.75f);
        const float radius=f.radius;
        Show(Disc,pt(f.point,.034f),radius,ink(hues[r.biome],.20f),ink(0x232e40));
        Show(Ring,pt(f.point,.046f),radius,glow);
        Show(Edge,pt(f.point,.049f),radius*.84f,ink(0xffdb92));
        auto rune=[&](float x,float y,float a,float b){
            Line({f.point.x+x*radius,f.point.y+y*radius},{f.point.x+a*radius,f.point.y+b*radius},.115f,.056f,glow);
        };
        rune(-.54f,0,.54f,0);
        for(int sign:{-1,1}){
            const float d=sign*.47f;
            if(!r.biome){rune(.32f,d,0,0);rune(0,d,-.32f,0);}
            if(r.biome==1){rune(.4f,0,.4f,d);rune(.4f,d,-.25f,d*.75f);rune(-.25f,d*.75f,-.57f,0);}
            if(r.biome==2){rune(.5f,0,0,d);rune(-.5f,0,0,d);}
            if(r.biome==3){rune(-.29f,-d,.29f,d);rune(0,d,.16f,d*.6f);}
            if(r.biome==4){rune(.32f,d,.32f,0);rune(-.44f,0,-.44f,d*.66f);}
        }
        const int sides=3+r.biome;
        for(int i=0;i<sides;++i){
            const float a=UE_TWO_PI*i/sides+j*.65f;
            auto pos=pt(f.point,.34f)+radial(a,radius*.91f);
            Show(Bolt,pos,FVector(.21,.21,.40),ink(0x79664b),ink(0x3f3642),spin(a*57.3f));
            pos.Z+=.43f+effects*.075f*FMath::Sin(time*2.8f+i);
            Show(Bolt,pos,FVector(.118,.118,r.attune>0?.10:.24),glow);
        }
        if(r.attune<=0)Show(Arc,pt(f.point,.071f),radius*1.16f,glow,black,spin(time*46));
    }
    // Top layer for damage silhouettes. Keep it just above the friendly
    // floor art so pale fractures cannot paint over the escape boundary.
    const auto hazardHue=viewPrefs.palette?ink(viewPrefs.dangerColor(),2.f):red;
    const auto caution=viewPrefs.palette?ink(viewPrefs.warningColor(),1.64f):ink(0xff9162);
    const bool heavyEdge=viewPrefs.hazardContrast!=0;
    // The host sends only this seat's outstanding currency. Never create a
    // combat zone for a shard or inherit the party shrine's heal / radius.
    for(int i=0;i<r.shards.size;++i){
        const auto p=r.shards.piles[i].p;
        if(FMath::Square(p.x-r.p.x)+FMath::Square(p.y-r.p.y)>25.f*25.f)continue;
        if(amberReady){
            const float phase=FMath::Frac(.317f*p.x+.163f*p.y)*UE_TWO_PI;
            const C cycle(viewPrefs.reducedMotion?0.f:time,phase,1.f);
            const C pulse(viewPrefs.reducedMotion?0.f:1.f,viewPrefs.reducedFlash?0.f:effects,0);
            Show(RawAmber,pt(p,.91f),1.,cycle,pulse);
            Show(EmberPool,pt(p,.085f),.79,ink(0xffab32,.49f));
        }else{
            Show(Gem,pt(p,.91f),4.2,ink(0xffad26,1.55f),ink(0xffe27b,.63f),spin(68*time));
            Show(Glimmer,pt(p,.08f),1.2,ink(0xffc649,.44f));
        }
    }
    bool foregroundWarning=false;
    for(int i=0;i<r.nZones;++i)
    {
        const auto& z=r.zones[i];
        const float k=FMath::Clamp(z.time/FMath::Max(z.total,.01f),0.f,1.f);
        const float radius=dangerRadius(z);
        const bool hazard=timedDamage(z)||z.kind==Drain;
        if(hazard||z.kind==Beam){
            const auto axis=pt(z.b)-pt(z.a);
            auto offset=pt(r.p)-pt(z.a);
            if(z.kind==Beam&&!axis.IsNearlyZero())
                offset-=axis*FMath::Clamp(FVector::DotProduct(offset,axis)/axis.SizeSquared(),0.,1.);
            if(offset.SizeSquared()<FMath::Square(radius+6.f))foregroundWarning=true;
        }
        if(CastGround(r,z,effects))continue;
        const auto shade=ink(0x2b0719),light=ink(heavyEdge?0xffffff:0xffe7af,viewPrefs.reducedFlash?1.23f:2.04f);
        auto col=z.kind==Shrine?gold:z.kind==Sanctuary?ice:z.kind==Vortex?ink(0x9969df):hazardHue;
        if(z.kind==Beam)
        {
            // The collision is a capsule, including both ends.
            Line(z.a,z.b,radius*2,.115f,ink(0x701c39));
            const float angle=FMath::Atan2(z.b.y-z.a.y,z.b.x-z.a.x);
            for(float sign:{-1.f,1.f})
            {
                V n{-sign*FMath::Sin(angle)*radius,sign*FMath::Cos(angle)*radius};
                V a{z.a.x+n.x,z.a.y+n.y},b{z.b.x+n.x,z.b.y+n.y};
                Line(a,b,heavyEdge?.28f:.16f,.184f,shade);
                Line(a,b,heavyEdge?.151f:.073f,.193f,z.time<.23f?light:col);
            }
            for(V end:{z.a,z.b}){
                Show(Disc,pt(end,.114f),radius,ink(0x701c39));
                Show(Ring,pt(end,.181f),radius,col);
            }
            Line(z.a,z.b,radius*(2-1.96f*k),.128f,col);
            // A pair of broken inlays closes towards the strike, while
            // the outside rails never move off the collision boundary.
            const auto ray=pt(z.b)-pt(z.a);
            const auto normal=FVector(-ray.Y,ray.X,0).GetSafeNormal();
            const int glyphs=FMath::Clamp(int(ray.Size()/2.35),1,quality?13:5);
            for(int j=0;j<glyphs;++j){
                const auto mid=pt(z.a,.202f)+ray*((j+.5)/glyphs);
                for(int sign:{1,-1}){
                    const auto slash=(normal*sign*radius*.53-ray.GetSafeNormal()*.33);
                    Show(Ray,mid+slash*.5,FVector(slash.Size(),.063,1),z.time<.23f?light:caution,black,slash.Rotation());
                }
            }
            if(z.time<.23f)Line(z.a,z.b,.095f,.175f,light);
            continue;
        }
        if(hazard){
            const bool drain=z.kind==Drain;
            const float left=drain?drainDelay(z):z.time;
            const float filled=drain?FMath::Clamp(1-left/.75f,.01f,1.f):1-k*.98f;
            Show(Ring,pt(z.a,.172f),radius*1.033f,shade);
            Show(Ring,pt(z.a,.181f),radius,col);
            if(heavyEdge)Show(Edge,pt(z.a,.19f),radius,light);
            Show(Edge,pt(z.a,.187f),radius*.95f,light);
            Show(Ring,pt(z.a,.193f),radius*filled,left<.24f?light:col);
            Show(Warning,pt(z.a,.149f),radius,col*(drain&&left<0?.76f:left<.24f?.45f:.21f),black,spin(z.kind*21));
            const int petals=drain?6:4;
            for(int j=0;j<petals;++j){
                const float angle=UE_TWO_PI*j/petals+(drain?.47f:.785f);
                const auto at=pt(z.a,.20f)+radial(angle,radius*.86f);
                Show(Bolt,at,FVector(.14,.063,.046)*FMath::Min(radius,1.95f),left<.24f?light:ink(0xffaa72),black,spin(angle*57.296f));
            }
        }else if(z.kind==Vortex){
            // Inward chevrons describe the actual pulling field. Keep
            // the centre clear for any delayed detonation beneath it.
            auto swirl=ink(0xee90ff,1.72f);
            Show(Edge,pt(z.a,.072f),radius,swirl*.68f);
            if(quality)Show(Vapour,pt(z.a,.075f),radius,swirl*(.32f*effects),black,spin(68*z.time));
            for(int j=0;j<7;++j){
                const float a=j*UE_TWO_PI/7+z.time*.52f;
                const float u=FMath::Frac(z.time*1.38f+.28f*(j%2));
                auto arrow=pt(z.a,.092f)+radial(a,radius*(.24f+.59f*u));
                for(int side:{-1,1})
                    Show(Needle,arrow+radial(a+side*.69f,.21f),FVector(.59,.11,1),
                        swirl*FMath::Min(1.f,u*(1-u)*7),black,spin(57.296f*a+side*39));
            }
        }else if(z.kind!=Shrine){
            Show(Edge,pt(z.a,-.32f),radius,col,black,spin(time*22));
            Show(z.r>4.f?Seal:Ring,pt(z.a,-.29f),radius*(.8f+.08f*FMath::Sin(time*6)),col*.64f,black,spin(-time*24));
        }
        if(z.kind==Shrine){
            // Shared healing altars have a fixed pedestal and a larger stone.
            Show(Seal,pt(z.a,.096f),.78,ink(0xffde82,1.15f));
            if(amberReady){
                Show(RawAmber,pt(z.a,1.09f),1.25,C(viewPrefs.reducedMotion?0.f:time,0,1.25f),
                     C(viewPrefs.reducedMotion?0.f:1.f,viewPrefs.reducedFlash?0.f:effects,0));
                Show(EmberPool,pt(z.a,.085f),1.,ink(0xffab32,.49f));
            }else Show(Gem,pt(z.a,1.09f),5.8,gold);
        }
        else if(z.kind==Sanctuary)
        {
            Show(Bolt,pt(z.a,.2f),FVector(.36,.36,.88),col,black,spin(90*time));
            Show(Ring,pt(z.a,-.16f),.52,col);
        }
        else if(z.kind!=Vortex)
        {
            Show(Needle,pt(z.a,-.2f),FVector(.25,.06,1),col,black,spin(45));
            Show(Needle,pt(z.a,-.2f),FVector(.25,.06,1),col,black,spin(-45));
        }
    }
    const uint32 previousBatch=effectBatch;
    effectBatch=0;
    for(auto& track:tracks)track.Value.seen=false;
    for(int i=0;i<r.nEnemies;++i)
    {
        const auto& e=r.enemies[i];
        float sway=FMath::Sin(e.age*11+e.uid);
        const auto p=pt(e.p,.02f*(1+sway));
        float size=foeScale(e.type,e.r);
        if(r.act.active&&e.type<15&&e.age<.38f&&(e.type||!e.phase)){
            const float ease=FMath::SmoothStep(.0f,.38f,e.age);
            // Keep an immediately dangerous creature readable from frame one.
            size*=.72f+.28f*ease;
            Show(Arc,pt(e.p,.091f),e.r*(1.58-.57*ease),ink(0xacd8bb)*(1-ease),black,spin(e.uid*37+ease*72));
            if(quality)Show(Vapour,pt(e.p,.114f),e.r*(.85+ease),ink(0xbadaa8)*(.75f*(1-ease)));
        }
        Show(Disc,pt(e.p,.012f),e.r*.78,ink(0x252932));
        Show(Disc,pt(e.p,.009f)+FVector(.32,.13,0)*e.r,FVector(1.1,.63,1)*e.r,ink(0x2c3438),black,spin(19));
        if(flight::markedFoe(r,e))
        {
            auto hue=ink(r.route.event==5?0x70ffec:0xfe609d,1.8f);
            Show(Arc,pt(e.p,.092f),e.r*1.13,hue,black,spin(time*34));
        }
        if(e.elite>=0 || e.type>=15)
        {
            static constexpr int gild[]={0xff692a,0x6cee91,0xe6b6ff,0xa5c1db,0xd3a0ff,0x80e8ff,0xee69b8,0xe5dc76};
            auto hue=e.elite>=0?ink(gild[e.elite],1.45f):e.type>=20?red:gold;
            Show(Arc,pt(e.p,-.155f),e.r*1.25f,hue,black,spin(time*65));
            if(e.elite>=0)Show(Bolt,p+FVector(0,0,e.r*2.28f),FVector(.06,.06,.12),hue);
        }
        if(e.type==20&&e.age>=Entrance&&r.campaign.chapter&&r.act.active){
            const float range6=float((pt(r.p)-p).SizeSquared2D());
            localDepth6=FMath::Min(localDepth6,sail::Readability::heroDepth(range6,e.r));
        }
        const bool sculpted=CastAhead(r,i);
        if(sculpted){
            if((pt(r.p)-p).SizeSquared()<256.)foregroundWarning=true;
        }else if(e.warn>0&&windingFen(r.act)&&e.type==5&&e.elite<0){
            // Show the resistant facing, never imply a circular damage zone.
            if(e.chill<=0&&e.burn<=0){
                V prev{};
                for(int rib=-4;rib<=4;++rib){
                    const float a=rib*.3295f;
                    const float f=FMath::Cos(a)*(e.r+.47f),s=FMath::Sin(a)*(e.r+.47f);
                    const V at{e.p.x+e.dir.x*f-e.dir.y*s,e.p.y+e.dir.y*f+e.dir.x*s};
                    if(rib!=-4){
                        Line(prev,at,.24f,.149f,ink(0x17233d));
                        Line(prev,at,.12f,.168f,ink(0x91e7ff,1.68f));
                    }
                    prev=at;
                }
            }
        }else if(const int rays=drawnBows(r.act,e)){
            const float drawn=1.f-e.warn/(e.type==2?.72f:.94f);
            const auto point=ink(0xffe6a5,2.23f),shaft=ink(0xff5632,1.64f);
            Show(Ring,pt(e.p,.168f),e.r*(2.1f-.94f*drawn),point);
            for(int ray=0;ray<rays;++ray){
                const auto lane=arrowPath(r.act,e,ray);
                auto notch=[&](float d,float offset=0.f)->V{
                    return {e.p.x+lane.axis.x*d-lane.axis.y*offset,e.p.y+lane.axis.y*d+lane.axis.x*offset};
                };
                // Dark line under warm dashes. The bright edge advances to
                // the exact cutoff used by the simulation, on every preset.
                for(float d=e.r+.13f;d<lane.distance-.08f;d+=1.21f){
                    const V tail=notch(d),tip=notch(FMath::Min(d+.86f,lane.distance));
                    Line(tail,tip,.19f,.159f,ink(0x341323));
                    Line(tail,tip,.096f,.174f,d<drawn*lane.distance?point:shaft);
                }
                const float head=FMath::Min(lane.distance,1.f+drawn*lane.distance);
                if(head>.55f)for(float sign:{-1.f,1.f})
                    Line(notch(head-.43f,.28f*sign),notch(head),.136f,.197f,point);
            }
        }else if(e.warn>0)
        {
            // Charge direction is locked when the enemy winds up. Mark it all the way
            // to the arena boundary, not just at the monster's feet.
            const auto tintWarn=e.warn<.2f?ink(0xffc589,2.65f):red;
            Show(Ring,pt(e.p,-.075f),e.r*(1.23f+.1f*FMath::Sin(e.warn*24)),tintWarn);
            const float reach=e.rush*flight::rushSpeed(e.type,r.act.active);
            for(float dist=e.r*1.36f+.25f;dist<=reach;dist+=1.57f)
            {
                V tip{e.p.x+e.dir.x*dist,e.p.y+e.dir.y*dist};
                if(r.act.active?!onTrail(r.act,tip):tip.x*tip.x+tip.y*tip.y>Arena*Arena)break;
                for(float side:{-1.f,1.f})
                {
                    V tail{tip.x-e.dir.x*.52f+side*e.dir.y*.33f,tip.y-e.dir.y*.52f-side*e.dir.x*.33f};
                    Line(tail,tip,.19f,-.058f,ink(0x471127));
                    Line(tail,tip,.103f,-.038f,tintWarn);
                }
            }
        }
        // A player's own temporary target only. Keep the indicators
        // on the ground, separate from the shared violet silhouette.
        if((r.pilot==8||r.pilot==5||r.pilot==3)&&r.line.target==e.uid&&
            (r.pilot==3?r.line.guard:r.line.ember)>0){
            const C tone=r.pilot==8?ink(0x72eac3,1.44f):r.pilot==3?ink(0xd5a6ff,1.38f):gold;
            const float reach=e.r+.17f;
            for(float sign:{-1.f,1.f}){
                V pivot{e.p.x,e.p.y+sign*reach};
                for(float a:{-1.f,1.f}){
                    V tail{pivot.x+a*.32f,pivot.y+sign*.21f};
                    Line(tail,pivot,.16f,.15f,ink(0x17152d));
                    Line(tail,pivot,.082f,.166f,tone);
                }
            }
        }
        if(r.pilot==7)if(const auto* bleed=bleedOn(r,e.uid)){
            const auto hue=ink(0xf490ad,bleed->time<30?.84f:1.56f);
            const float height=1.05f+e.r*1.38f;
            // Short bars instead of a second floating number in a crowd.
            for(int n=0;n<bleed->stacks;++n){
                const float offset=(n-.5f*(bleed->stacks-1))*.17f;
                const V at{e.p.x-.58f,e.p.y+offset};
                Line(at,{at.x+.28f,at.y+.085f},.092f,height,hue);
            }
        }
        if(e.chill>0&&quality>0){
            const float melt=FMath::Clamp(e.chill*4.f,.18f,1.f);
            for(int sign:{-1,1})Show(RimeSpire,pt(e.p)+FVector(.13,sign*e.r*.63,0),
                FVector(.17,.18,sign>0?.62:.86)*melt,silk,black,FRotator(0,0,27*sign));
        }
        if(e.burn>0){
            Show(Arc,pt(e.p,.16f),e.r*1.17f,ink(0xff761f,2.1f),black,spin(95*time));
            for(int j=0;j<2+quality;++j){
                const float v=FMath::Frac(time*2.8f+j*.38f+e.uid*.19f);
                auto ember=pt(e.p,e.r*(.8f+v*1.8f))+radial(e.uid+j*2.4f,e.r*.82f);
                Show(Bolt,ember,FVector(.20*(1-v),.20*(1-v),.81*(1-v)),j?ink(0xff5120,2.6f):gold,black,FRotator(15,134*j,0));
            }
        }
        C tint=e.chill>0?ink(0x72cbff):silk;
        C bias=e.burn>0?ink(0x76200c):e.chill>0?ink(0x144b71):black;
        if(r.act.active&&e.type==12&&(e.uid&0xffffff)==encounterTarget(r.act)&&mimicAwake(r.act))continue; // EncounterWorld draws both jaws.
        TGuardValue<bool> contour(outliningFoe,e.mark>0&&e.hp>0);
        auto& pose=Track(e,previousBatch);
        const float reaction=pose.response.advance(e,dt,viewPrefs.reducedMotion!=0);
        // Grounded rotation shared by the puppet and rigid fallback. Leave
        // the telegraph and the beginning of a released attack in control.
        auto bendAt=[&](float yaw,float prepare,float release){
            if(!reaction)return FRotator::ZeroRotator;
            const auto axis=spin(yaw).UnrotateVector(pt(pose.response.axis)).GetSafeNormal();
            const float amount=15*reaction*(1-.73f*FMath::Max(prepare,release));
            if(sillage::probe::active&&amount>0&&!axis.IsZero())sillage::probe::active->bends.Add(e.uid);
            return FRotator(-axis.X*amount,0,axis.Y*amount);
        };
        if(e.flash>0){
            const float gain=e.warn>0||e.rush>0||r.nEnemies>36?.09f:.22f;
            bias+=ink(0xffe0b5)*FMath::Square(FMath::Min(1.f,e.flash*12.5f))*effects*gain;
        }
        // Covers the full 15 m of an archer lane near the player.
        if((e.warn>0||e.rush>0)&&!e.breed&&(pt(r.p)-p).SizeSquared()<256.)foregroundWarning=true;
#include "FenCreatures.inl"
        float lift=0,tilt=0;
        if(e.type>=20 && e.phase&&!(r.act.active&&e.type==20)){
            const int kind=e.type-20;
            const C aura=ink(hues[(kind+2)%5],1.8f);
            const float windup=e.action==0?FMath::Sin(FMath::Clamp(e.clock/1.7f,0.f,1.f)*UE_PI):0;
            lift=windup*effects*1.1f;
            tilt=-19*windup*effects;
            bias+=aura*((.075f+.22f*windup)*effects);
            for(int j=0;j<5+kind;++j){
                const float angle=UE_TWO_PI*j/(5+kind)+time*(.7f+.16f*kind);
                auto gem=pt(e.p,1.25f+lift+.43f*FMath::Cos(2*angle))+radial(angle,e.r*(1.21f+windup));
                Show(Bolt,gem,FVector(.095,.095,.24+.32*windup),aura,black,FRotator(12,angle*57.3f,0));
            }
            if(windup>0){
                Show(Arc,pt(e.p,.14f),e.r*(1.4f+2.4f*windup),aura,black,spin(time*132));
                Show(Ring,pt(e.p,lift+.3f),e.r*1.14f,gold);
            }
        }
        if(e.type>=20){
            const auto color=ink(hues[e.type-20],1.7f);
            const int courtNumber=e.type==20&&r.act.active?r.campaign.ruler():-1;
            const bool hasSigil=courtNumber>0&&arcReady&&flight::chapterActive(courtNumber);
            if(hasSigil&&e.age<Entrance){
                CourtArrival(courtNumber,p,e.age,false,Entrance);
                lift+=float(arcLift(courtNumber,e.age));
            }else if(r.act.active&&e.type==20&&e.age<Entrance){
                const float arise=1-FMath::SmoothStep(.29f,1.64f,e.age);
                lift+=arise*1.69f;tilt-=arise*12;
                const float reign=FMath::SmoothStep(.46f,1.53f,e.age)*(1-FMath::SmoothStep(2.26f,2.86f,e.age));
                const auto halo=p+FVector(2.2,0,lift+3.02);
                const auto shade=ink(0x63ffcd,1.41f);
                Show(Glimmer,halo,7.4*reign,shade*.65f,black,FRotator(90,0,0));
                for(int sign:{-1,1})for(int s=0;s<3;++s){
                    const float a=e.age*3+s*1.45f;
                    const auto face=p+FVector(1+s,sign*(3.2+s*.83+.38*FMath::Cos(a)),
                        .59+(1.4+s*.86)*reign+.37*FMath::Sin(a));
                    Show(WardenMask,face,(.81-.1*s)*reign,shade,shade*.22f,FRotator(8*FMath::Sin(a),180+sign*19,sign*9));
                    Show(Glimmer,face,1.95*reign,shade*.42f,black,FRotator(90,0,0));
                    Show(Bolt,face-FVector(0,0,.84)*reign,FVector(.06,.08,.86)*reign,shade*.84f);
                }
                Show(Edge,halo,3.02*reign,gold*.91f,black,FRotator(90,0,0));
                Show(Arc,halo,3.24*reign,gold*.78f,black,FRotator(90,0,33*e.age));
                for(int k=0;k<17;++k){
                    const float a=(k-8)*.21f;
                    const FVector rayDir(0,FMath::Sin(a),FMath::Cos(a));
                    Show(Bolt,halo+rayDir*(3.54*reign),FVector(.08,.075,k%2?.23:.51)*reign,
                        gold,black,FRotator(0,0,57.29578f*a));
                }
            }
            if(r.vault.entrance>0){
                const float rise=FMath::Clamp(r.vault.entrance/1.85f,0.f,1.f);
                lift+=1.5f*rise;
                Show(Seal,pt(e.p,.12f),2.4+rise*4,color,black,spin(time*67));
                for(int j=0;j<8;++j)
                    Show(Gem,pt(e.p,.25f+rise*2.53f)+radial(time+j*UE_PI/4,2.11f+rise*2.8f),2.94,color);
            }
            if(e.phase){
                if(e.type!=15&&!(r.act.active&&e.type==20))Show(Diadem,pt(e.p,lift+2.4f),1.41,silk,color*.12f,spin(time*25));
                if(hasSigil){
                    const float change6=flight::changeDuration(r.campaign);
                    if(!e.action)CourtArrival(courtNumber,p,change6-e.clock,true,change6);
                    const auto trim6=ink(CourtMotifs[courtNumber].accent,viewPrefs.reducedFlash?.36f:.68f);
                    for(int arm6:{-1,1}){
                        const double lean6=viewPrefs.reducedMotion?0.:.12*FMath::Sin(3.1f*e.age);
                        const auto point6=p+FVector(0,arm6*(1.12+lean6),3.74+lean6);
                        Piece(25+courtNumber,point6,FVector(.66),silk,trim6*.24f,FRotator(0,180,25*arm6));
                    }
                }else if(r.act.active&&e.type==20){
                    const auto firelight=ink(0xff5429,1.26f);
                    const auto crown=pt(e.p,lift+3.8f);
                    for(int point=0;point<5;++point){
                        const float turn=point*UE_TWO_PI/5+time*1.83f;
                        const auto mote=crown+radial(turn,1.22f)+FVector(0,0,.28*FMath::Sin(2*turn+time));
                        Show(Bolt,mote,FVector(.19,.22,.67),firelight,gold*.33f,FRotator(37,turn*57.296,0));
                        if(quality&&effects>.1f)Show(Glimmer,mote,1.48,firelight*(.32f*effects));
                    }
                    Show(Arc,crown,1.24,gold,black,spin(time*105));
                }
                tint*=hasSigil?ink(CourtMotifs[courtNumber].accent,.17f)+silk*.83f:
                    ink(hues[e.type-20])*.54f+silk*.44f;
                bias+=color*.044f;
            }
        }
        if(r.vault.room==3&&e.type>15&&e.type<20)Show(Diadem,pt(e.p,1.98f),.79,silk,gold*.15f,spin(time*26));
        const int rig=MarchRig::index(e.type);
        const float brace=e.warn>0?FMath::Min(1.f,3*e.warn):0;
        const float hip=rig>=0?MarchRig::rigs[rig].hip:.6f;
        if(r.act.active&&!e.type&&e.phase&&e.age<.88f){
            const float rise=FMath::SmoothStep(.05f,.83f,e.age);
            const auto rim=ink(0x8ffbd5,1.6f);
            Show(Disc,p+FVector(0,0,.038),FVector(.72,.51,1),ink(0x221427));
            Show(Arc,p+FVector(0,0,.087),.63,rim,black,spin(e.uid*27+rise*134));
            FMovingCast::FInput summon;summon.rise=rise;
            if(!castRig->Draw(FMovingCast::Foe,sillage::probe::Foe(e.uid),p+FVector(0,0,(rise-1)*1.56),deg(e.dir),size,ink(0xd4ebca),rim*.08f,summon))
                Show(Foe,p+FVector(0,0,(rise-1)*1.56),size,ink(0xd4ebca),rim*.08f,FRotator(57*(1-rise),deg(e.dir),0));
            if(quality)for(int bit=0;bit<5;++bit)
                Show(Bolt,p+radial(bit*1.2566f+e.uid,.46f+rise*.35f)+FVector(0,0,.14+1.7*rise*(1-rise)),
                    FVector(.12,.15,.19)*(1.1-rise),ink(0x835e45),black,spin(bit*41));
            continue;
        }
        const auto base=pt(e.p);
        if(r.act.active&&e.elite>=0&&flight::encounterTarget(r.act)&&(e.uid&0xffffff)==flight::encounterTarget(r.act)){
            C stamp=e.hp<e.maxHp*.5f?ink(0xff614f,1.61f):gold;
            Show(Diadem,base+FVector(0,0,2.6+.08*FMath::Sin(time*4)),.66,stamp,black,spin(time*48));
            Show(Seal,base+FVector(0,0,.08),1.3,stamp*.69f,black,spin(-time*21));
        }
        float facing=r.act.active&&e.type==20&&e.age<2.19f?180.f:deg(e.dir);
        if(pose.planted&&!e.warn&&!e.rush)
            facing=FMath::UnwindDegrees(pose.yaw+FMath::FindDeltaAngleDegrees(pose.yaw,facing)*FMath::Min(1.f,dt*20));
        const bool bones=e.type==0||e.type==2;
        const double span=hip*size;
        // advance plants a fresh pair after Track drops the prior occupant.
        // The sole probe must close that interval even when the UID is reused.
        const bool samePose=pose.planted;
        const bool probe=measure&&bones&&samePose&&!e.rush&&
            (base-pose.previous).SizeSquared()<=FMath::Square(1.28*span);
        pose.advance(base,facing,dt,hip*size,.19f*hip*size,e.rush>0);
        auto stomp=[&](){
            if(e.type>=15&&FVector::DistSquared(base,pt(r.p))<121.){
                rumble=FMath::Max(.073f,rumble);
                cueAt(45,base,13,.54f,.57f*mix);
            }
            const bool bone=e.type==0||e.type==1||e.type==2;
            cueAt(bone?35:46,base,e.type>=15?13:8,e.type>=15?.68f:e.type==4?1.33f:1.f,mix*(e.type>=15?1.3f:.78f));
        };
        const float rock=(pose.moving?-1.f:1.f)*FMath::Sin(pose.phase*UE_PI)*pose.weight;
        const bool aimed=e.type==2||e.type==9;
        const bool caster=e.type==8||e.type==11||e.type==13||e.type==14||e.type==17||e.type==20;
        const float draw=e.type==20&&r.act.active&&e.age<Entrance?0.f:FMath::SmoothStep(0.f,.54f,.54f-e.clock);
        // Some attacks use the visible wind-up or a direct approach instead
        // of the charge timer. Latch one sound across preparation and release.
        const bool contact=e.type==3||e.type==4||e.type==5||e.type==6;
        const float reach=e.r+(pose.warning?2.25f:1.45f);
        const bool nearby=(pt(r.p)-base).SizeSquared()<reach*reach;
        const bool preparing=e.warn>0||(contact&&nearby)||
            (draw>.08f&&(e.type>=15||(e.type==0&&nearby)));
        const bool released=pose.action>=0&&pose.action<e.action;
        const bool cast=released&&(aimed||e.type==7||caster||e.type==10||e.type>=15);
        if(!pose.warning&&(preparing||cast))
            cueAt(sillage::bestiary::warning(e.type,e.breed),base,e.type==20?23:14,1.f,contact&&e.warn<=0?.63f:1.f);
        pose.warning=preparing;
        if(released){pose.release=1;if(sillage::probe::active)sillage::probe::Gesture(sillage::probe::Foe(e.uid),4);}
        pose.action=e.action;
        pose.release=FMath::Max(0.f,pose.release-3.3f*dt);
        const float strike=pose.release*pose.release;
        const auto bend=bendAt(facing,draw,pose.release);
        const float pitch=tilt+float(bend.Pitch)+(aimed?9*strike-5*draw:7*draw-12*strike)
            +(e.rush>0?-17.f:11*brace-5*pose.weight);
        if(e.type<15&&e.warn<=0&&e.rush<=0&&draw>.08f&&(aimed||e.type==8||e.type==7)){
            const auto source=base+spin(facing).Vector()*.52+FVector(0,0,1.62*span);
            const auto cue=aimed?gold:ink(0xdf7dff,1.54f);
            Show(Glimmer,source,draw*1.4,cue*.57f);
            Show(Bolt,source,.14*draw,cue,black,spin(time*180));
        }
        if(r.act.active&&e.type==0&&draw>.08f&&(pt(r.p)-base).SizeSquared()<12){
            foregroundWarning=true;
            if(arcReady&&r.campaign.chapter){
                if(!e.breed&&!e.arcRole&&!(e.phase&&e.r>.75f))
                    Circular(e.p,e.r+1.12f,e.clock,.54f,0,Blast,effects);
            }else{
                Show(Edge,base+FVector(0,0,.06),e.r+1.12f,red*(.26f+.62f*draw));
                Show(Arc,base+FVector(0,0,.08),(e.r+1.12f)*draw,red*.82f,black,spin(facing));
            }
        }
        if(e.type==5&&e.chill<=0&&e.burn<=0&&e.flash>0)
            Show(Arc,base+FVector(0,0,.7),.93,gold,black,spin(facing));
        FMovingCast::FInput actPose;
        actPose.prepare=e.warn>0?FMath::Clamp(1.f-.58f*e.warn,.15f,.97f):e.rush>0?0.f:draw;
        actPose.attack=pose.release;actPose.bend=bend;
        actPose.spell=caster;actPose.guard=e.type==5&&e.chill<=0&&e.burn<=0?.54f:0.f;
        actPose.flying=e.rush>0;
        if(e.type==20&&r.act.active&&e.age<Entrance)actPose.rise=FMath::Clamp(e.age/Entrance,0.f,1.f);
        const int slot6=e.type==20?r.campaign.ruler():e.arcRole?r.campaign.place():-1;
        const int visual6=slot6<0?-1:(e.type==20?FMovingCast::Guardians:
            e.arcRole==1?FMovingCast::Kin:FMovingCast::Lieutenants)+slot6;
        const bool rigged6=visual6>=0&&castRig->models[visual6].batch.Mesh;
        const int key=rigged6?visual6:e.type==20?FMovingCast::Regent:FMovingCast::Foe+e.type;
        if(rigged6){
            actPose.guard=0;
            const flight::Zone* leading=nullptr;
            if(e.type==20||e.arcRole)for(int iz=0;iz<r.nZones;++iz){
                const auto& q=r.zones[iz];
                if(q.firstGesture>0&&q.firstGesture<=4&&q.source==e.type&&q.arcRole==e.arcRole&&
                   (!e.arcRole||q.signer==(unsigned(e.uid)&1023u))&&
                   (q.kind!=Drain||drainDelay(q)>0)){
                    leading=&q;break;
                }
            }
            if(leading){
                const bool well=leading->kind==Drain;
                const float remaining=well?drainDelay(*leading):leading->time;
                const float duration=well?.75f:leading->total;
                const float beat=FMath::Clamp(1-remaining/duration,0.f,1.f);
                actPose.maneuver=pose.stroke=leading->firstGesture-1;
                actPose.gesturePhase=.4f*beat;
                actPose.gestureWeight=FMath::SmoothStep(0.f,.14f,beat);
                pose.followThrough=1;
            }else if(pose.stroke>=0&&pose.followThrough>0){
                actPose.maneuver=pose.stroke;
                actPose.gesturePhase=1-.6f*pose.followThrough;
                actPose.gestureWeight=FMath::SmoothStep(0.f,.26f,pose.followThrough);
                pose.followThrough=FMath::Max(0.f,pose.followThrough-dt*2.31f);
            }
        }
        auto where=base;
        if((rig<0||rigged6)&&!castRig->models[key].numFeet)where.Z=p.Z+lift+(caster&&e.type!=8?.21f*draw+.05f*sway:0);
        auto cloth=tint;
        auto rimLight=bias;
        if(e.type==20&&(!rigged6||slot6==0)){cloth*=ink(0xb9c1dc);rimLight*=.39f;}
        if(e.type==15)cloth*=ink(0xffb198);
        if(castRig->Draw(key,sillage::probe::Foe(e.uid),where,facing,size,cloth,rimLight,actPose)){
            if(castRig->pose.landed)stomp();
            if(!rigged6||(!e.arcRole&&!slot6)){
                const auto root=spin(facing).Quaternion();
                auto bone=[&](FName name){return FTransform(castRig->pose.joint(name));};
                auto point=[&](FName name,FVector at){return where+root.RotateVector(bone(name).TransformPosition(at))*size;};
                const FQuat skull=root*bone(TEXT("head")).GetRotation();
                // Match the two luminous triangles of Regent in Art/Vault.txt.
                if(flight::lichRage(e))for(int side:{-1,1})
                    Show(Bolt,point(TEXT("head"),{.313,.094*side,1.65}),FVector(.048,.093,.033)*size,ink(0xff0905,4),black,skull.Rotator());
                const FQuat torso=root*bone(TEXT("chest")).GetRotation();
                if(e.type<=2){
                    Show(HollowEyes,point(TEXT("head"),{}),size,silk,black,skull.Rotator());
                    if(!e.type&&e.phase&&e.r>.8f)for(int flank:{-1,1})
                        Show(Glaive,point(TEXT("chest"),{0,.38*flank,1.19}),FVector(.65,.48,1.)*size,ink(0xbd472f),gold*.08f,FRotator(55,facing,flank*26));
                }
                if(e.type==4){
                    for(int side:{-1,1}){
                        Show(RimeSpire,point(TEXT("head"),{.39,.17*side,.58}),FVector(.14,.10,.31)*size,ink(0x483847),bias,(skull*FRotator(23,0,side*14).Quaternion()).Rotator());
                        Show(Bolt,point(TEXT("head"),{.62,.14*side,.54}),FVector(.093,.061,.039)*size,ink(0xffbd67,1.72f),black,skull.Rotator());
                    }
                    Show(Bolt,point(TEXT("chest"),{-.12,0,.59}),FVector(.53,.23,.16)*size,ink(0x645051),bias,torso.Rotator());
                }
                if(e.type==18){
                    for(int side:{-1,1})Show(SoulRibbon,point(TEXT("chest"),{-.34,0,.64}),FVector(.93+.24*draw,.61,.7)*size,
                        ink(0xff6779),ink(0x95141e,.23f),(torso*FRotator(-26-24*draw+38*strike,-side*(21+10*FMath::Sin(e.age*7+side)+23*draw),14*FMath::Sin(e.age*7+side)).Quaternion()).Rotator());
                    if(draw>.05f)Show(Glimmer,point(TEXT("head"),{.58,0,.53}),1.48*draw,ink(0xff4c30,1.7f));
                }
                if(e.type==11||e.type==15||e.type==16||e.type==17||e.type==20)
                    Command(e,point(TEXT("chest"),{}),torso,size,tint,bias,draw,strike,effects,true);
            }
        }else if(rig>=0){
            if(pose.landed&&pose.weight>.17f)stomp();
            const int first=Runner+rig*3;
            const FQuat facingQ=spin(facing).Quaternion();
            const FVector hinge(0,0,hip*size);
            const bool beast=e.type==4||e.type==6||e.type==18;
            const float bound=beast?rock*rock:0.f;
            const auto bodyQ=FRotator(pitch+7*bound,facing,(beast?6:4)*rock+bend.Roll).Quaternion();
            const float bob=hip*size*(.055f*FMath::Abs(rock)+.15f*bound-.11f*brace);
            const auto origin=base+hinge-bodyQ.RotateVector(hinge)+FVector(0,0,bob);
            if(e.type==4){
                // Ear tips, ridge and jaw share the skull's pitch through the leap.
                auto socketAt=[&](double x,double y,double z){return origin+bodyQ.RotateVector(FVector(x,y,z))*size;};
                for(int side:{-1,1}){
                    Show(RimeSpire,socketAt(.39,.17*side,.58),FVector(.14,.10,.31)*size,ink(0x483847),bias,(bodyQ*FRotator(23,0,side*14).Quaternion()).Rotator());
                    Show(Bolt,socketAt(.62,.14*side,.54),FVector(.093,.061,.039)*size,ink(0xffbd67,1.72f),black,bodyQ.Rotator());
                }
                Show(Bolt,socketAt(-.12,0,.59),FVector(.53,.23,.16)*size,ink(0x645051),bias,bodyQ.Rotator());
            }
            const int parts=armSocket(e.type);
            if(e.type==15||e.type==16)Command(e,origin,bodyQ,size,tint,bias,draw,strike,effects);
            else Show(parts<0?first:parts,origin,size,tint,bias,bodyQ.Rotator());
            if(e.type<=2){
                Show(HollowEyes,origin,size,silk,black,bodyQ.Rotator());
                if(e.type==0&&e.phase&&e.r>.8f){
                    for(int flank:{-1,1}){
                        auto shoulder=origin+bodyQ.RotateVector(FVector(0,.38*flank,1.19))*size;
                        Show(Glaive,shoulder,FVector(.65,.48,1.)*size,ink(0xbd472f),gold*.08f,FRotator(55,facing,flank*26));
                    }
                }
            }
            if(e.type==18){
                const auto seat=origin+bodyQ.RotateVector(FVector(-.34,0,.64))*size;
                for(int side:{-1,1}){
                    const float hiss=FMath::Sin(e.age*7+side);
                    const auto pennant=FRotator(-26-24*draw+38*strike,-side*(21+10*hiss+23*draw),14*hiss);
                    Show(SoulRibbon,seat,FVector(.93+.24*draw,.61,.7)*size,ink(0xff6779),ink(0x95141e,.23f),
                        (bodyQ*pennant.Quaternion()).Rotator());
                }
                if(draw>.05f)Show(Glimmer,origin+bodyQ.RotateVector(FVector(.58,0,.53))*size,
                    1.48*draw,ink(0xff4c30,1.7f));
            }
            if(parts>=0)for(int j=0;j<2;++j){
                const bool cross=e.type==9;
                const FVector pivot(0,cross?0.:(j?.286:-.286)*span,1.592*span);
                FRotator arm((j?1:-1)*18*rock+12*draw,0,0);
                if(cross)arm=FRotator(14*draw+23*strike-9,0,0);
                else if(aimed)arm=FRotator((j?-26:43)*draw+13*strike,(j?-33:24)*draw,9*draw);
                else if(e.type==1)arm=FRotator(j?(e.warn>0?-32:e.rush>0?-46:7*rock):20*brace,0,0);
                else if(!j&&e.type==5)arm=FRotator(e.chill>0||e.burn>0?-28:24,17,8*rock);
                else if(j||e.type==10)arm+=FRotator(36*draw-49*strike,23*draw-50*strike,13*draw);
                arm+=FRotator(.42*bend.Pitch,bend.Roll*.46,0);
                const auto q=arm.Quaternion();
                Show(parts+1+j,origin+bodyQ.RotateVector(pivot-q.RotateVector(pivot)),size,tint,bias,(bodyQ*q).Rotator());
            }
            for(int j=0;j<2;++j){
                const float y=(j?.19f:-.19f)*hip*size;
                if(bones){
                    // The pelvis rocks above the planted ankle. Do not rotate a
                    // rigid shin around it when the target crosses our path.
                    const auto ivory=ink(e.type==0?0xeed9ae:0xbba182)*tint;
                    const auto toe=spin(pose.toe[j]).Vector();
                    const auto foot=pose.ground[j]+FVector(0,0,.10*span);
                    const auto socket=base+hinge+FVector(0,0,bob-.08*span)+bodyQ.RotateVector(FVector(0,y,0));
                    const auto kneeAxis=FVector::VectorPlaneProject(facingQ.GetForwardVector(),(socket-foot).GetSafeNormal()).GetSafeNormal();
                    const auto knee=(socket+foot)*.5+kneeAxis*FMath::Sqrt(FMath::Max(.003*span*span,.221*span*span-.25*(socket-foot).SizeSquared()));
                    auto bone=[&](FVector a,FVector b,double thickness){
                        const auto axis=b-a;
                        Show(Bolt,(a+b)*.5,FVector(thickness*span,thickness*span,.57*axis.Size()),ivory,bias,FRotationMatrix::MakeFromZ(axis).Rotator());
                    };
                    bone(socket,knee,.084);bone(knee,foot,.073);
                    const auto tip=foot+toe*(.23*span);
                    bone(foot-toe*(.09*span),tip,.109);
                    if(sillage::probe::active)sillage::probe::Foot(sillage::probe::Foe(e.uid),j,
                        foot-toe*(.09*span)-FVector(0,0,.10*span),tip-FVector(0,0,.10*span),
                        !e.rush&&(pose.phase>=1||j!=pose.moving),samePose);
                    if(measure){
                        if(probe&&j!=pose.moving&&pose.phase<1)hostile.sample(pose.contact[j],tip,dt);
                        pose.contact[j]=tip;
                    }
                    continue;
                }
                auto q=pose.joint(base,j,hip*size,y);
                const FVector pivot(0,y,hip*size);
                FVector offset=pivot-q.RotateVector(pivot);
                offset.Z=pose.ground[j].Z;
                Show(first+1+j,base+facingQ.RotateVector(offset),size,tint,bias,(facingQ*q).Rotator());
            }
        }else{
            const float castPose=caster?draw-strike:0.f;
            const auto pivot=FVector(0,0,.64*size);
            const auto rotation=FRotator(pitch+6*castPose,facing-14*castPose,2*sway+8*castPose+bend.Roll);
            const float hover=caster&&e.type!=8?.21f*draw+.05f*sway:0;
            const auto origin=p+FVector(0,0,lift+hover)+pivot-rotation.RotateVector(pivot);
            if(e.type==11||e.type==17||e.type==20)
                Command(e,origin,rotation.Quaternion(),size,tint,bias,draw,strike,effects);
            else Show(Foe+e.type,origin,FVector(size,size,size*(1+.012*sway)),tint,bias,rotation);
        }
        if(e.type>=15 && e.type<20 && e.hp<e.maxHp)
        {
            float f=FMath::Clamp(e.hp/e.maxHp,.01f,1.f);
            Show(Ray,p+FVector(-e.r*1.3,0,.35),FVector(.14,2*e.r,1),ash);
            Show(Ray,p+FVector(-e.r*1.3,e.r*(f-1),.36),FVector(.08,2*e.r*f,1),red);
        }
    }
    for(auto it=tracks.CreateIterator();it;++it)if(!it.Value().seen)it.RemoveCurrent();
    reaperWarning=foregroundWarning;
    if(!coop){
        const float shot=guardianShot(r);
        if(shot<.75f||shot>2.22f)Animate(sail::Avatar::read(r,solo.shots),solo,dt,effects,false);
    }
    for(int i=0;i<r.nShots;++i)
    {
        const auto& s=r.shots[i];
        float size=FMath::Max(s.r,s.hostile?.17f:.09f);
        auto col=s.hostile?hazardHue:s.crit?gold:ice;
        auto rot=spin(deg(s.vel));
        auto center=pt(s.p,.83f);
        if(s.hostile)
        {
            if(ReleaseShot(r,s))continue;
            const auto tail=rot.Vector()*size;
            const auto ember=ink(0xff7428,1.98f);
            // Keep a solid warm edge at the actual hurt radius, even on Low.
            Show(Disc,center,size*1.12,ink(0x710f29));
            if(heavyEdge)Show(Ring,center+FVector(0,0,.025),size*1.1,hazardHue);
            if(s.source==2){
                Show(FlightQuarrel,center,FVector(1.25,1.14,1.14),silk,red*.11f,rot);
                Show(Needle,center-tail*2.4,FVector(.52,.072,1),ember,black,rot);
            }else{
                const bool heavy=s.source>=15;
                const auto hue=viewPrefs.palette?hazardHue:heavy?ember:s.source==9?ink(0xff54ab,1.48f):red;
                Show(heavy?Glaive:Bolt,center,FVector(heavy?2.12:1.57,1.22,1.14)*size,hue,red*.37f,
                     heavy?spin(rot.Yaw+time*376):rot);
                Show(Bolt,center+FVector(0,0,.087),FVector(1,.47,.46)*size,ink(0xffedbb,2),black,rot);
                if(quality)for(int j:{-1,1})
                    Show(Needle,center-tail*1.04,FVector(1.48,.23,.3)*size,hue,black,spin(rot.Yaw+j*25));
            }
        }
        else{
            // Ownership survives interpolation and reflection. Never infer a shooter by proximity.
            const auto& source=lobby.party[s.owner].pose;
            const bool remote=coop&&s.owner!=lobby.seat;
            const int hero=remote?FMath::Clamp(source.pilot,0,8):r.pilot;
            const C palette[]={ice,ink(0xf0a54b),ink(0x98edab),ink(0xc5a0ff),gold,ink(0xff9950),ink(0x78dfff),ink(0xf587cf),ink(0x66efba)};
            const float gain=remote?.22f+1.06f*viewPrefs.allyGain():1.28f;
            if(remote&&!viewPrefs.allyFX){
                // A point preserves the shot's path, while clearing the hostile silhouette.
                Show(Bolt,center,FVector(1.46,.65,.65)*size,palette[hero]*gain,black,rot);
                continue;
            }
            const auto axis=rot.Vector();
            col=palette[hero]*gain;
            if((!remote||viewPrefs.allyFX>1)&&effects>.12f&&quality&&r.nShots<130){
                if(hero==7)Show(Glaive,center,FVector(.37,.44,.48),col,black,spin(rot.Yaw+time*513));
                if(hero==2)for(int side:{-1,1})Show(Needle,center-axis*.071,FVector(.34,.055,1),col,black,spin(rot.Yaw+32*side));
                if(hero==8)Show(WardenMask,center,.29,col,black,rot);
            }
            const auto touch=flightTouch(s,remote?source.shotTraits:weaponTraits(r));
            const bool snow=touch.frost,fire=touch.fire,spark=touch.spark;
            const bool detail=(!remote||viewPrefs.allyFX==3)&&quality>0&&r.nShots<180;
            const auto shape=snow?FVector(2.68,.60,.81):hero==2?FVector(3.06,.41,.42):hero==3||hero==8?FVector(1.25,1,1):FVector(1.98,.81,.68);
            if(hero==1){
                if(s.style&Tempered){
                    Show(Ring,center-FVector(0,0,.34),size*1.6,ink(0xffd18a,gain));
                }
                // Each shard tracks the real attack, with iron cutting edges and a low dust trail.
                const auto head=center-FVector(0,0,.34);
                const C edge=snow?ice:fire?ink(0xff9252):ink(0xa9e1e5);
                Show(Glaive,head,FVector(1.44,.77,.89)*size,edge*gain,black,FRotator(12,rot.Yaw,90));
                Show(Needle,head-axis*size,FVector(.54,.14,1),edge*gain,black,rot);
                if(detail&&effects>.15f)Show(Vapour,head-axis*.35,FVector(.47,.19,.15),ink(0x9b8662,.44f),black,rot);
            }else if(hero==5){
                Show(FlightAxe,center,1.,silk*(remote?gain:1.07f),snow?ice*.24f:black,FRotator(13,rot.Yaw+time*730,17));
                if(detail&&effects>.1f)Show(Arc,center,.47,(snow?ice:col)*.86f,black,spin(rot.Yaw+time*730));
            }else if(hero==7&&(s.style&CoreShot)){
                const bool home=(s.style&Returning)!=0;
                // The open face points into the return. Preserve this cue
                // even when the scythe also applies Chill.
                const auto blade=snow?ice:col;
                Show(Glaive,center,FVector(2.1,2.3,1)*size,blade,black,spin(rot.Yaw+(home?180.f:0.f)));
                if(home)Show(Arc,center-axis*size,FVector(.65,.42,1),silk*gain,black,rot);
            }else if(snow){
                Show(RimeSpire,center-axis*(2.23*size),FVector(.86,.81,4.46)*size,
                    silk*gain,ice*.05f,FRotator(-90,rot.Yaw,0));
                if((!remote||viewPrefs.allyFX>1)&&quality&&effects>.1f&&r.nShots<125)for(int j=1;j<=3;++j){
                    auto vapour=center-axis*(size*(2.2+j*.84))+FVector(0,0,.029*FMath::Sin(time*14+j));
                    Show(Needle,vapour,FVector(.17,.065+.017*j,.06),ink(0x89b9cb,.77f-.13f*j),black,rot);
                }
            }else if(hero==7){
                Show(Glaive,center,FVector(2.1,2.3,1)*size,col,black,rot);
            }else Show(Bolt,center,shape*size,col,black,rot);
            if(detail&&(hero==3||hero==8))Show(Ring,center,size*1.54,col);
            if(detail&&hero==7&&!(s.style&Returning))Show(Slash,center,size*1.7,col,black,spin(time*620));
            if(fire&&hero!=1)Show(Bolt,center-axis*size*1.52,FVector(1.74,.83,.81)*size,ink(0xff761f,1.98f*gain),black,rot);
            if(spark&&(!remote||viewPrefs.allyFX>1)){
                for(int side:{-1,1}){
                    auto pos=center-axis*(side<0?size:0.f);
                    Show(Needle,pos,FVector(1.9*size,.067,1),ink(0xf3caff,2.5f),black,spin(rot.Yaw+side*43));
                }
            }else if(s.crit&&!remote&&hero!=5&&hero!=1)Show(Bolt,center+axis*size,FVector(.72,.53,.67)*size,gold*1.6f,black,rot);
        }
        if(effects>.2f && (s.hostile || ((!coop||s.owner==lobby.seat||viewPrefs.allyFX>1)&&r.nShots<150))) Show(Needle,center-rot.Vector()*size*2,FVector(2.4*size,.43*size,1),col*.62f,black,rot);
    }
    int falls=quality==0?5:quality==1?10:16;
    int fusions=quality==0?2:quality==1?4:6;
    if(foregroundWarning){effects*=.42f;falls=FMath::Min(falls,5);}
    for(int i=streaks.Num()-1;i>=0;--i)
    {
        auto& piece=streaks[i];
        auto& f=piece.fx;
        const float beforeStep=piece.t;
        piece.t+=dt;
        const float x=piece.t/piece.life,y=1-x;
        if(x>=1){streaks.RemoveAtSwap(i,1,EAllowShrinking::No);continue;}
        if(f.kind==Heal&&f.c.y==-11){
            const auto root=pt(f.p,.072f);
            const float open=FMath::SmoothStep(0.f,.32f,x)*(1-FMath::SmoothStep(.69f,1.f,x));
            const auto sea=ink(0x66ffce,1.6f);
            Show(Seal,root,1.64*open,sea*.69f,black,spin(time*64));
            Show(Arc,root,1.24+1.76*x,gold*y,black,spin(-240*x));
            for(int wing:{-1,1})for(int k=0;k<3+quality;++k){
                const float d=.62f+.245f*k;
                const auto at=root+FVector(0,wing*d*open,.4+1.5*x+.17*k);
                Show(Plume,at,FVector(.32,.25,.94)*open,k%2?gold:sea,black,FRotator(0,0,-wing*(29+k*7)));
            }
            continue;
        }
        if(f.kind==ShardGain){
            if(f.c.y==1){
                // A quick pull follows the moving hero, including during a dash.
                const float u=FMath::SmoothStep(0.f,1.f,x);
                const auto here=pt(f.p,.91f)*(1-u)+pt(r.p,1.08f)*u;
                const float size=1-u;
                if(size>.005f){
                    const float phase=FMath::Frac(.317f*f.p.x+.163f*f.p.y)*UE_TWO_PI;
                    if(amberReady)Show(RawAmber,here,size,C(viewPrefs.reducedMotion?0.f:time,phase,size));
                    else Show(Gem,here,4.2*size,gold);
                }
                continue;
            }
            // Separate shared shrine payout.
            const auto origin=pt(f.p,.27f);
            if((origin-pt(r.p)).SizeSquared()>400)continue;
            const float travel=FMath::SmoothStep(.25f,1.f,x);
            const auto goal=(pt(f.b)-pt(r.p)).SizeSquared()<16?pt(r.p,1.1f):pt(f.b,1.1f);
            const auto centre=origin+(goal-origin)*travel+FVector::UpVector*(1.22*FMath::Sin(x*UE_PI));
            const float weight=FMath::SmoothStep(0.f,.11f,x)*(1-FMath::SmoothStep(.72f,1.f,x));
            if(amberReady){
                // Short, already-credited fly-in. No ground marker or duplicate pickup.
                const float size=.54f*weight;
                if(size>.005f)Show(RawAmber,centre,size,C(viewPrefs.reducedMotion?0.f:time,1.1f,size));
                continue;
            }
            Show(Gem,centre,3.13*weight,gold);
            continue;
        }
        if(f.kind==Pulse&&f.attack&&Shatter(r,piece,effects))continue;
        if(f.kind==Pulse&&f.c.x>=15){
            const int id=int(f.c.x);
            const auto hue=ink(id==16?0xffad52:id==15?0xff643d:0x57efc6,1.78f);
            const auto here=pt(f.p,.086f);
            const float light=FMath::Sin(UE_PI*x);
            if(f.c.y==float(Beam)){
                const auto axis=pt(f.b)-pt(f.p);
                const auto across=FVector::CrossProduct(FVector::UpVector,axis.GetSafeNormal());
                for(int shard=0;shard<13;++shard){
                    const auto base=here+axis*((shard+.5)/13.);
                    if(id==15){
                        Show(Arc,base+across*((x-.5)*1.22),.83*y,hue,black,FRotator(72,axis.Rotation().Yaw,90));
                    }else Show(Bolt,base+FVector(0,0,.67*light),FVector(.21,.25,.64+.67*light)*y,hue);
                }
            }else for(int shard=0;shard<(quality?10:6);++shard){
                const float angle=shard*UE_TWO_PI/(quality?10:6);
                const auto axis=radial(angle,f.value);
                const auto tip=here+axis*(.63+.31*x);
                if(id==20){
                    Show(SoulRibbon,tip+FVector(0,0,.69*light),FVector(.42,.37,1.46)*y,hue,black,spin(shard*39+132*x));
                }else{
                    Show(Needle,here+axis*.31,FVector(.64*f.value,.099*y,1),hue*y,black,spin(angle*57.296f));
                    Show(Needle,tip,FVector(.43*f.value,.085*y,1),hue*y,black,spin(angle*57.296f+(shard%2?22:-26)));
                    if(quality)Show(Bolt,tip+FVector(0,0,.81*light),FVector(.15,.19,.31)*y,ink(0xb9886e),black,spin(shard*53));
                }
            }
            continue;
        }
        if((f.kind==Kill||f.kind==Major)&&f.c.x>=1&&f.c.x<=33){
            if(falls>0&&(pt(f.p)-pt(r.p)).SizeSquared()<729){
                Fall(piece,effects);
                --falls;
            }
            continue;
        }
        // Unowned cues, protection, revivals and hostile FX retain full priority.
        const bool allyEffect=coop&&f.owner<4&&int(f.owner)!=lobby.seat&&
            (f.kind==Impact||f.kind==Critical||f.kind==Fire||f.kind==PowerCast||f.kind==PowerWave||f.kind==Chain||
             f.kind==BoneBurst||f.kind==PetEnd||f.kind==PetStrike||f.kind==FrostBreak||f.kind==EmberPulse||f.kind==Detonate||
             f.kind==SteamBurst||f.kind==StarPrison||f.kind==SoulFire);
        TGuardValue<float> sourceEffects(effects,allyEffect?effects*viewPrefs.allyGain():effects);
        if(sillage::contact::impact(f)){
            // A dead victim leaves its mark in place until expiry. A new
            // occupant of the ID with no contact cannot inherit that mark.
            if(const auto* actor=tracks.Find(sillage::contact::victim(f));actor&&actor->response.rank<0){
                streaks.RemoveAtSwap(i,1,EAllowShrinking::No);continue;
            }
            if(effects<=0||(allyEffect&&!viewPrefs.allyFX))continue;
            // Only damage events have a victim. Start the tapered mark at
            // the recorded point, even if the victim has since moved or died.
            const bool secondary=allyEffect||sillage::contact::secondary(f);
            const bool critical=f.kind==Critical;
            const float reach=(secondary?.48f:foregroundWarning?.66f:critical?.86f:.78f)*(1-x*x);
            const float width=(secondary?.057f:.098f)*y;
            const float gain=(secondary?.78f*effects:.60f+.72f*effects)*y;
            const auto tint=(critical?gold:silk)*gain;
            const auto origin=pt(f.p,foregroundWarning?1.04f:1.34f);
            const float heading=FMath::Atan2(f.c.y,f.c.x);
            const int rays=critical&&!secondary?2:1;
            for(int j=0;j<rays;++j){
                const float angle=heading+(rays==1?0.f:j?.34f:-.34f);
                const auto tip=origin+radial(angle,reach*.5f);
                const auto turn=spin(FMath::RadiansToDegrees(angle));
                if(!secondary)Show(Needle,tip,FVector(reach*.54,width*1.6,1),ash*y,black,turn);
                Show(Needle,tip+FVector(0,0,.018),FVector(reach*.5,width,1),tint,black,turn);
            }
            continue;
        }
        if(f.kind==SteamBurst||f.kind==StarPrison||f.kind==SoulFire){
            if(fusions<=0||(pt(f.p)-pt(r.p)).SizeSquared()>729)continue;
            --fusions;
        }
        if(f.kind==PowerWave&&f.c.x==8&&f.c.y<0){
            if(allyEffect&&!viewPrefs.allyFX)continue;
            ReaperScythes(pt(f.p,.085f),f.value,beforeStep*60.f,true,effects);
            // Keep the sweep fixed at impact, but carry earned facets with their owner.
            if(piece.shieldFacets&&effects>.08f&&!foregroundWarning){
                const auto caster=coop&&f.owner<4&&int(f.owner)!=lobby.seat?lobby.party[f.owner].pose.p:r.p;
                const float fade=1-FMath::SmoothStep(.52f,1.f,x);
                for(int j=0;j<piece.shieldFacets;++j){
                    const float angle=UE_TWO_PI*j/piece.shieldFacets-.65f+(viewPrefs.reducedMotion?0.f:.63f*x);
                    const auto at=pt(caster,.91f)+radial(angle,1.46f);
                    Show(Bolt,at,FVector(.18,.51,.72)*fade,gold*fade,black,spin(angle*57.296f));
                    Show(Bolt,at,FVector(.22,.41,.61)*fade,ice*(effects*fade),black,spin(angle*57.296f));
                }
            }
            continue;
        }
        if(Signature(piece,effects))continue;
        auto col=f.kind==Kill?ink(0xf07135):f.kind==Hurt?red:f.kind==Dash || f.kind==Chain || f.kind==Heal || f.kind==Pulse?ice:gold;
        col*=.35f+effects*.77f;
        if(f.kind==PowerCast || f.kind==PowerWave)
        {
            const float radius=f.value, gain=(.35f+effects*.8f)*y;
            const C palette[]={ice,ink(0xff8724,2),ink(0x6dffa3,1.6f),ink(0xca8aff,2),gold,red,ink(0x8adfff,2),ink(0xdb59ff,2),ink(0x41ffaa,2)};
            const int source=f.c.x>=1&&f.c.x<=9?int(f.c.x)-1:r.pilot;
            const auto light=palette[source]*gain;
            if(f.kind==PowerCast)
            {
                if(source==3)
                {
                    Line(f.p,f.b,.72f*y,.18f,light);
                    Line(f.p,f.b,.11f*y,.21f,silk*gain*2);
                }
                Show(Arc,pt(f.p,.17f),1+1.1f*x,light,black,spin(105*x));
                continue;
            }
            Show(Arc,pt(f.p,.135f),radius*(1-y*y),light*.65f,black,spin(x*85));
            if(source==3){
                Show(Edge,pt(f.b,.135f),radius,light);
                // The swept path is 42% of a burst radius on either side.
                const float a=FMath::Atan2(f.b.y-f.p.y,f.b.x-f.p.x);
                for(float sign:{-1.f,1.f}){
                    V offset{-FMath::Sin(a)*radius*.42f*sign,FMath::Cos(a)*radius*.42f*sign};
                    Line({f.p.x+offset.x,f.p.y+offset.y},{f.b.x+offset.x,f.b.y+offset.y},.065f,.13f,light);
                }
            }
            for(int j=0;j<4+12*effects;++j)
            {
                const float a=j*2.4f+piece.number;
                const float d=radius*(.25f+.115f*(j%7));
                auto gem=j%3?light:silk*gain;
                if(source==1)
                {
                    float size=FMath::Sin(x*UE_PI)*(.5f+.26f*(j%5));
                    const auto ground=pt(f.p)+radial(a,d*.72f);
                    const auto offset=ground-pt(viewHero),eye=Camera*.01-pt(viewHero);
                    const float clear=sail::Readability::rubbleScale(float(offset.X),float(offset.Y),
                        float(eye.X),float(eye.Y),float(eye.Z));
                    const auto rock=ground+FVector::UpVector*(.36f*size*clear);
                    Show(Bolt,rock,FVector(.3,.24,size)*clear,j%2?ink(0x653836):gem,black,FRotator(25,57*a,0));
                    Show(Needle,pt(f.p,.12f)+radial(a,d*.48f),FVector(.52*d,.045,1),light,black,spin(57.296f*a));
                }
                else if(source==2)
                {
                    float h=FMath::Max(0.f,5*y-1.28f+.28f*(j%5));
                    auto p=pt(f.p,.28f+h)+radial(a,d)+FVector(h*.85,0,0);
                    Show(Bolt,p,FVector(.076,.076,1.14),gem*1.55f,black,FRotator(-40,0,0));
                }
                else
                {
                    auto p=pt(source==3 && j%2?f.b:f.p,.45f+x*y*5)+radial(a,d*(1-y*y));
                    Show(Needle,p,FVector(radius*.24*y,.052,1),gem,black,spin(57.296f*a));
                }
            }
            continue;
        }
        if(f.kind==Fire)
        {
            // The departure is a sweep, including on a miss. Keep the
            // long arcs low and dimmer than the confirmation on the body.
            const bool longArc=f.value==4||f.value==7;
            const float s=f.c.x*(.8f+.2f*x);
            const float gain=longArc?.16f+.49f*effects:.38f+effects;
            const bool reverse=returningBeat(f.attack);
            const float sweep=viewPrefs.reducedMotion?0.f:(54*x-27)*(reverse?-1.f:1.f);
            const auto cutColour=f.value==5?ink(0xffb475):f.value==7?ink(0xf395d7):gold;
            const auto hue=cutColour*y*gain;
            Show(Slash,pt(f.p,longArc?.24f:.93f),FVector(s,s*(f.c.y/1.23f),1),hue,black,spin(deg(f.b)+sweep));
            if(f.attack==TwinAxe)Show(Slash,pt(f.p,.71f),FVector(s,s*1.10f,1),hue*.72f,black,spin(deg(f.b)+180+sweep));
            if(f.attack==SwordFinish)Show(Arc,pt(f.p,.55f),s,hue*.76f,black,spin(deg(f.b)+sweep));
            continue;
        }
        if(f.kind==Chain || f.kind==Dash)
        {
            const float size=f.kind==Chain?.13f:.38f;
            Line(f.p,f.b,size*y,.25f,col);
            continue;
        }
        float range=f.kind==Major?5.f:f.kind==Kill?1.35f:f.kind==Pulse?f.value:f.kind==Level?3:.7f;
        if(f.kind==Pulse)Show(Edge,pt(f.p,.13f),range,col*y);
        else Show(Ring,pt(f.p,.44f),range*(1-y*y),col*y);
        int n=(f.kind==Major?33:f.kind==Kill?9:4)*effects;
        for(int j=0;j<n;++j)
        {
            const float a=j*2.4f+piece.number;
            auto place=pt(f.p,.48f+x-x*x)+radial(a,range*(1-y*y)*(.5f+.24f*(j%5)));
            Show(Needle,place,FVector((.12+range*.12)*y,.055*y,1),j%2?col:silk,black,spin(FMath::RadiansToDegrees(a)));
        }
    }
}
