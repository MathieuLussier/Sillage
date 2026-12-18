#pragma once
#include "FlightUI.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Camera/CameraTypes.h"

struct FSilk
{
    UInstancedStaticMeshComponent* Mesh=nullptr;
    TArray<FTransform> Poses;
    TArray<float> Dye;
    void Flush();
};
struct FWavelet
{
    flight::Fx fx;
    float t=0, life=0;
    int number=0;
};
struct FWindStage
{
    enum Model { Body, LeftLeg=9, RightLeg=18, Weapon=27, Guard=36, Foe=45, Court=70, Moss, Grave, Pine, Elder, Crystal, Spire, Rampart, Keep, Standard, Brazier, Ridge, Bastion, Crypt, Winter, Rift, Sky, Slash, Ring, Arc, Disc, Edge, Seal, Bolt, Ray, Haze, Needle, Haven, Smithy, Hall, Outfit, Bazaar, WarTable, Straw, CrestHelm, Pauldrons, Sabatons, Gem, GreatBlade, Underhall, Archway, Coffer, Spikes, Obelisk, Ruin, Diadem, Dais, Count };
    int quality=2,LastBiome=-2;
    uint32 LastSeed=0;
    bool BuildDecor=true;
    struct Walker {
        FVector last{}, feet[2]{},takeoff{},toes[2]{},startToe{},travel{};
        float phase=1,life=0,yaw=0,speed=0,stepSize=0;
        int leg=0;
    };
    struct Motion{
        float yaw=0,gait=0,stride=0,swing=0,gesture=0,turn=0;
        uint32 shots=0,casts=0;
        Walker walkers[5];
    };
    Motion solo,party[4];
    void Skeleton(const sail::Avatar& hero,Walker& pose,int slot,float dt);
    bool Signature(const FWavelet& wave,float effects);
    void Animate(const sail::Avatar& hero,Motion& pose,float dt,float effects,bool remote);
    void Hero(const Motion& pose,int id,FVector pos,float scale,FLinearColor light,bool dodge,int weapon=0,int armour=0,flight::Loadout gear={});
    FSilk batch[Count];
    // The same ribbons and shards used for spell effects also make up the paving
    // and river. Their static copy is built once, independently of combat.
    static constexpr int MarchesSector=-6;
    FSilk terrain[Count-Sky-1];
    bool buildingTerrain=false;
    void Marches(const flight::Run& r);
    void Beacons(const flight::Run& r,float effects);
    TArray<FWavelet> streaks;
    float rumble=0, time=0, direction=0;
    int marker=0, loaded=0;
    FVector Camera=FVector(-850,0,3600);
    FVector2D Focus=FVector2D::ZeroVector;
    FRotator Pitch=FRotator(-76,0,0);
    float Fov=54;
    void Init(UWorld* World);
    void Show(int index,FVector pos,FVector scale,FLinearColor dye,FLinearColor bias=FLinearColor::Black,FRotator rot=FRotator::ZeroRotator);
    void Show(int i,FVector p,double s,FLinearColor dye,FLinearColor bias=FLinearColor::Black,FRotator rot=FRotator::ZeroRotator)
    { Show(i,p,FVector(s),dye,bias,rot); }
    void Line(flight::V a,flight::V b,float thick,float h,FLinearColor c);
    void Village(const sail::UI& ui,float dt,float aspect);
    void Frame(const sail::UI& ui,const flight::Run& r,const sail::Settings& options,float dt,float aspect,bool game);
    void Scenery(int biome,uint32 seed,bool game);
    void Depths(const flight::Run& r,float effects);
    void Combat(const flight::Run& run,float dt,float effects,const sail::Cabin& lobby);
    void Burst(const flight::Fx& fx);
    void View(FMinimalViewInfo& v);
};
