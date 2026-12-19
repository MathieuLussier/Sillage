#pragma once
#include "WindStage.h"

// All rendering state lives on the stage. The replicated actor and save format
// know nothing about the skeleton. Attachment queries use the very same pose
// as the shader, including floor corrections and secondary motion.
struct FMovingCast {
    static constexpr int Bones=64, Width=3*Bones, Rows=1536, Feet=8;
    enum EModel {Hero=0,Foe=9,Regent=34,Breed=35,Iron=43,Rook=44,Moth=45,Toad,Crow,Wisp,Total};
    enum EClip {Idle,Walk,Run,Attack,Cast,Skill,Guard,Dodge,Hit,Death,Rise,Clips};
    struct FBone {
        FName name;
        int parent=-1;
        FVector3f pivot{},end{};
        bool skirt=false,cloth=false,leg=false;
    };
    struct FAction {
        TArray<FTransform3f> data;
        float duration=1;
        int samples=0;
    };
    struct FFoot {
        int bone=0;
        FVector3f heel{},toe{};
    };
    struct FModel {
        int count=0,numFeet=0,reactionHinge=-1;
        float stride[2]{};
        FBone bones[Bones];
        FAction actions[Clips];
        FFoot feet[Feet];
        FSilk batch;
        bool load(const FString& file);
        int find(FName name) const;
    };
    struct FAnchor {
        FVector world{},last{},from{};
        float angle=0;
        bool planted=false,tickless=true;
    };
    struct FTrack {
        uint32 tick=0;
        int model=-1;
        float scale=0,rate=0,phase=0,pace=0,angle=0,lag=0,velocity=0,sway=0,turn=0,clock=0;
        FVector last{},heading{};
        FAnchor pins[Feet];
    };
    struct FInput {
        float prepare=0,attack=0,cast=0,skill=0,dodge=0,hit=0,guard=0,rise=-1,death=-1,cycle=-1;
        FRotator bend=FRotator::ZeroRotator;
        bool flying=false,reset=false,spell=false,poseOnly=false;
        FLinearColor weapon=FLinearColor::Transparent;
    };
    struct FPose {
        bool landed=false;
        const FModel* model=nullptr;
        FTransform3f delta[Bones];
        FTransform3f joint(FName name) const;
    } pose;
    FModel models[Total];
    TMap<uint64,FTrack> tracks;
    UTexture2D* palette=nullptr;
    TArray<FVector4f> rows;
    uint32 frame=0;
    float dt=0;
    int quality=2,sceneKey=-1,peakRows=0,overflow=0;
    bool hideFallen=false;
    FWindStage* owner=nullptr;
    void Init(AActor* scene,FWindStage* stage);
    void Begin(float step,int level,int key);
    void End();
    void Support(FTrack& track,const FInput& input,FVector p,float angle,float scale,float rate,uint64 uid);
    bool Draw(int model,uint64 uid,FVector p,float yaw,float scale,FLinearColor tint,FLinearColor bias,const FInput& input);
};
