#pragma once
#include "FlightUI.h"
#include "ContactResponse.h"
#include "MarchRig.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Camera/CameraTypes.h"
#include "ProceduralMeshComponent.h"

struct FSilk
{
    UInstancedStaticMeshComponent* Mesh=nullptr;
    TArray<FTransform> Poses;
    TArray<float> Dye;
    void Flush();
    void Outline(FVector camera,float boneRow=-1);
};
struct FWavelet
{
    flight::Fx fx;
    float t=0, life=0;
    int number=0;
    // Capture the final rendered orientation before an enemy is swapped out.
    float facing=0;
    int model=-1,serial=0;
    int shieldFacets=0;
    uint32 sentenceBatch=0;
};
struct FMovingCast;
struct FWindStage
{
    TSharedPtr<FMovingCast> castRig;
    int actingSeat=0,viewSeat=-1;
    bool outliningFoe=false;
    float localDepth6=1.f;
    // Move a draw along the view ray. The same ratio applies to vertices
    // and animated offsets, so every point retains its exact projection.
    FVector DrawPoint6(FVector metres,float ratio) const{
        return ratio==1.f?metres:metres*ratio+Camera*(.01*(1.-ratio));
    }
    sail::Readability viewPrefs;
    flight::V viewHero{};
    enum Model { Body, LeftLeg=9, RightLeg=18, Weapon=27, Guard=36, Foe=45, Court=70, Moss, Grave, Pine, Elder, Crystal, Spire, Rampart, Keep, Standard, Brazier, Ridge, Bastion, Crypt, Winter, Rift, Sky, Slash, Ring, Arc, Disc, Edge, Seal, Bolt, Ray, Haze, Needle, Haven, Smithy, Hall, Outfit, Bazaar, WarTable, Straw, CrestHelm, Pauldrons, Sabatons, Gem, GreatBlade, Underhall, Archway, Coffer, Spikes, Obelisk, Ruin, Diadem, Dais, WatchTower, CurfewBell, IronGate, Briar, RookWing, Willow, Snag, Sedge, Lily, FenGrave, FenWater, Mire, Glimmer, WardenMask, Cairn, Reach0_0, Reach0_1, Reach0_2, Reach1_0, Reach1_1, Reach1_2, Reach2_0, Reach2_1, Reach2_2, Reach5_0, Reach5_1, Reach5_2, Reach7_0, Reach7_1, Reach7_2, Reach9_0, Reach9_1, Reach9_2, Reach10_0, Reach10_1, Reach10_2, FenStalk, FenMoth, FenBell, FenReef, MarshCedar, MarshRoot, MarshOrchid, MarshLantern, MarshLodge, MarshCap, MarshRush, MarshGate, Vapour, Rime, Cinder, Oath, Warning, RimeSpire, Reliquary, Plume, SoulRibbon, Glaive, Cast11_0, Cast11_1, Cast11_2, Cast15_0, Cast15_1, Cast15_2, Cast16_0, Cast16_1, Cast16_2, Cast17_0, Cast17_1, Cast17_2, Cast20_0, Cast20_1, Cast20_2, CacheWood, CacheLeaf, CacheTide, CacheNight, CacheSun, Regent, RegentLeft, RegentRight, FlightAxe, FlightQuarrel, HollowEyes, RawAmber, EmberPool, Runner, Count=Runner+MarchRig::Count*3 };
    int quality=2,LastBiome=-2;
    uint32 LastSeed=0;
    bool BuildDecor=true;
    struct Walker {
        FVector last{},contact[2]{},feet[2]{},toes[2]{},travel{};
        float phase=0,life=0,yaw=0,speed=0,idle=0,impact=0,wait=0,strike=0;
        bool planted[2]{},occluded=false;
    };
    struct Sound { int id;float pitch,gain,pan;bool personal=false; };
    TArray<Sound,TInlineAllocator<16>> sounds;
    FVector listener{};
    float mix=1;
    bool audible=false;
    void cueAt(int id,FVector at,float radius,float pitch=1,float loudness=1,bool personal=false);
    // Compare the rendered shoe tip with its previous world position, excluding
    // a step in flight, a new actor or a discontinuous network correction.
    struct Contacts {
        int samples=0;
        double peak=0;
        void sample(FVector before,FVector now,float dt){
            if(dt>0){++samples;peak=FMath::Max(peak,(before-now).Size()/dt);}
        }
    } hostile,allied;
    bool measure=false,closeup=false;
    struct StepPair {
        FVector previous{},contact[2]{},ground[2]{},from{},travel{};
        float phase=1,yaw=0,weight=0,toe[2]{},startYaw=0;
        int moving=0,action=-1;
        float release=0,followThrough=0;
        int stroke=-1;
        sillage::contact::Response response;
        uint32 batch=0;
        bool planted=false,seen=false,landed=false,warning=false;
        void advance(FVector pos,float facing,float dt,float hip,float width,bool slide);
        FQuat joint(FVector pos,int leg,float height,float lateral)const;
    };
    TMap<int,StepPair> tracks;
    uint32 effectBatch=0;
    StepPair& Track(const flight::Enemy& enemy,uint32 previous,bool crossedLife=false);
    void ResetEffects();
    float gust=0,insect=0,ambience=0;
    flight::Act soundMap{};
    int region=-1;
    bool heralded=false,buzzed=false;
    void MarchLife(const flight::Run& r,float dt,float effects);
    struct Balance {
        FVector dashDir=FVector::ZeroVector;
        float drive=0,land=0,lean=0,breath=0;
        // Arc-length sampled positions, independent of local frame rate.
        FVector wake[9]{};
        int samples=0;
        float remainder=0,fade=0;
        flight::AttackMotion weaponMotion;
        int anticipated=flight::PlainBeat;
        flight::HeroTiming timing;
        float dodgePhase=0,studyGuard=0;
        bool castStart=false;
        float practiceCut=42.f;
        bool dashing=false,fallen=false;
        float downTime=0,returnTime=0;
        int hero=-1;
    };
    struct Motion{
        float yaw=0,gait=0,stride=0,swing=0,gesture=0,turn=0;
        uint32 shots=0,casts=0,shifts=0;
        Walker walkers[5];
        StepPair steps;
        float windup=0,stagger=0,shift=0;
        Balance balance;
    };
    Motion solo,party[4];
    void Skeleton(const sail::Avatar& hero,Walker& pose,int slot,float dt);
    void Fall(const FWavelet& wave,float effects);
    bool reaperWarning=false;
    void ReaperScythes(FVector origin,float radius,float tick,bool sentence,float effects);
    bool Signature(const FWavelet& wave,float effects);
    void Animate(const sail::Avatar& hero,Motion& pose,float dt,float effects,bool remote);
    void Mantle(const sail::Avatar& hero,Motion& pose,float dt,float effects,bool remote);
    void Command(const flight::Enemy& foe,FVector origin,FQuat torso,float size,
        FLinearColor tint,FLinearColor bias,float draw,float strike,float effects,bool animated=false);
    void Hero(const Motion& pose,int id,FVector pos,float scale,FLinearColor light,bool dodge,float depth6=1.f);
    FSilk batch[Count];
    static constexpr int Glyphs=73,LandPieces=10;
    FSilk arcMeshBatches[Glyphs],district[flight::ChapterEntries*LandPieces];
    int arcLoaded=0,arcExpected=0,landLoaded=0;
    int tracePieces6=0,livePieces6=0,omenSite6=0,omenChapter6=0;
    float omenStrength6=0;
    FVector courtFeet6[4]{};
    int courtCount6=0,companionCount6=0,curtainRuler6=-1;
    float curtainPose6=0,crownScale6=0,closingTime6=0;
    double ReliefRoom(FVector foot)const;
    bool arcReady=false;
    void InitChapters(AActor* scene);
    void Omens(const flight::Run& run,const sail::UI& ui);
    void CourtArrival(int code,FVector base,float age6,bool change,float duration);
    void Curtain(int code,FVector landing,float elapsed,bool interlude,float strength);
    bool AvailableLand(int index)const;
    void Landmark(int index,int piece,FVector position,FVector scale,FRotator rotation,FLinearColor tint);
    void Facade(int index,FVector foot,FVector outside,double scale);
    struct FBankPiece6 {
        FVector root;
        float yaw,size;
        int piece;
    };
    TArray<FBankPiece6> outerBank6;
    void Landmarks(const flight::Run& run,const sail::UI& ui,int index);
    void Piece(int number,FVector at,FVector scale,FLinearColor colour,FLinearColor bias,FRotator rotation);
    void Circular(flight::V at,float radius,float remaining,float duration,int glyph,int kind,float strength);
    void Channel(flight::V a,flight::V b,float radius,float remaining,float duration,int glyph,bool charge=false);
    bool CastGround(const flight::Run& r,const flight::Zone& z,float strength);
    bool CastAhead(const flight::Run& r,int index);
    bool Shatter(const flight::Run& r,const FWavelet& w,float strength);
    bool ReleaseShot(const flight::Run& r,const flight::Shot& shot);
    FSilk sanctuary;
    bool amberReady=false;
    // The same ribbons and shards used for spell effects also make up the paving
    // and river. Their static copy is built once, independently of combat.
    static constexpr int MarchesSector=-6;
    FSilk terrain[Count-Sky-1];
    bool buildingTerrain=false;
    UProceduralMeshComponent* loam=nullptr;
    uint16 terrainKey=0;
    // Cosmetic anchors belong to this stage only. Never copy a plume,
    // a footprint or a frightened animal into the authoritative simulation.
    enum FenPart { Reed, Pad, Wisp, Crow, Toad, Vane, Branch, Chimes, Steam, Spore, Candle, ChainLamp, Blight };
    struct FenDetail {
        FVector p;
        float scale,yaw;
        int model;
        float startled=-1;
    };
    TArray<FenDetail> bankLife;
    struct GroundTrace { FVector p; float life; int kind; };
    TArray<GroundTrace,TInlineAllocator<32>> wetPrints;
    FVector lastPrint=FVector::ZeroVector;
    bool leftFoot=false;
    float outdoors=1;
    FVector4 skyGain=FVector4(1,1,1,1);
    void ApplyFenSky(FPostProcessSettings& settings) const;
    void LivingFen(const flight::Run& r,float dt,float effects);
    void Wetlands(const flight::Run& r);
    void Marches(const flight::Run& r);
    void Beacons(const flight::Run& r,float effects);
    TArray<FWavelet> streaks;
    float rumble=0, time=0, direction=0;
    int marker=0, loaded=0;
    FVector Camera=FVector(-850,0,3600);
    FVector2D Focus=FVector2D::ZeroVector;
    FRotator Pitch=FRotator(-76,0,0);
    float Fov=54;
    float tableauNear=-1; // Camera override in Unreal centimetres, finale only.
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
    void BeginEffects(const sail::UI& ui,const flight::Run& run,const sillage::contact::GuestContacts* breaks=nullptr);
    void Burst(const flight::Fx& fx);
    void View(FMinimalViewInfo& v);
};
