#include "MotionSkin.h"
#include "ChapterWorkshop.h"
#include <initializer_list>
#include "MotionProbe.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Actor.h"
#include "Serialization/MemoryReader.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "VoidReaper.inl"

namespace {
constexpr bool RequireMotionBase(float pace,int walk,int run){
    // At a low frame rate FInterpTo can hit 1 exactly in a single frame.
    // Decorative wings have only an ambient cycle and share the pose buffer.
    return pace<1.f || !walk || !run;
}
static_assert(RequireMotionBase(1,0,0)&&RequireMotionBase(1,16,0)&&
              RequireMotionBase(.99f,24,24)&&!RequireMotionBase(1,24,24));
}

int FMovingCast::FModel::find(FName name) const{
    for(int i=0;i<count;++i)if(bones[i].name==name)return i;
    return INDEX_NONE;
}
FTransform3f FMovingCast::FPose::joint(FName name) const{
    const int i=model?model->find(name):-1;
    return i<0?FTransform3f::Identity:delta[i];
}
bool FMovingCast::FModel::load(const FString& file,int modelIndex){
    TArray<uint8> data;
    if(!FFileHelper::LoadFileToArray(data,*(file+TEXT(".pose")))||data.Num()<20||FMemory::Memcmp(data.GetData(),"SKA1",4))return false;
    FMemoryReader r(data);
    r.Seek(4);
    int32 clips=0,triangles=0;
    float minimum=0;
    r<<count<<clips<<triangles<<minimum;
    if(count<1||count>Bones||clips<1||clips>Clips||triangles<1||data.Num()<20+76*count)return false;
    for(int i=0;i<count;++i){
        auto& b=bones[i];
        ANSICHAR name[49]{};
        r.Serialize(name,48);
        b.name=FName(UTF8_TO_TCHAR(name));
        r<<b.parent;
        r.Serialize(&b.pivot,12);r.Serialize(&b.end,12);
        if(b.parent>=i||b.parent< -1||b.pivot.ContainsNaN()||b.end.ContainsNaN())return false;
        b.cloth=FCStringAnsi::Strncmp(name,"cape",4)==0;
        b.skirt=b.cloth&&(b.pivot.X>-.09f||FCStringAnsi::Strncmp(name,"cape.skirt",10)==0);
    }
    static const ANSICHAR* names[Clips]={"idle","walk","run","attack","cast","skill","guard","dodge","hit","death","rise","cast.carnage"};
    for(int j=0;j<clips;++j){
        if(r.Tell()+32>r.TotalSize())return false;
        ANSICHAR tag[25]{};r.Serialize(tag,24);
        int k=0;
        while(k<Clips&&FCStringAnsi::Strcmp(names[k],tag))++k;
        if(k==Clips||actions[k].samples)return false;
        auto& a=actions[k];
        r<<a.samples<<a.duration;
        if(a.samples<2||a.samples>121||!(a.duration>0)||r.Tell()+40*count*a.samples>r.TotalSize())return false;
        a.data.Reserve(a.samples*count);
        for(int n=0;n<a.samples*count;++n){
            float f[10];
            r.Serialize(f,40);
            FTransform3f t(FQuat4f(f[3],f[4],f[5],f[6]),FVector3f(f[0],f[1],f[2]),FVector3f(f[7],f[8],f[9]));
            if(!t.IsValid())return false;
            a.data.Add(t);
        }
    }
    if(!actions[Idle].samples)return false;
    if(r.IsError()||r.Tell()!=r.TotalSize())return false;
    TArray<uint8> contact;
    if(!FFileHelper::LoadFileToArray(contact,*(file+TEXT(".sole")))||contact.Num()<12)return false;
    FMemoryReader s(contact);
    s<<stride[0]<<stride[1]<<numFeet;
    const bool archer=modelIndex==2;
    if(numFeet<0||numFeet>Feet||contact.Num()!=12+28*numFeet+(archer?40:0))return false;
    // Some creatures plant their hands. Even with just two supports their
    // chest must stay out of the reaction, as on four-legged creatures.
    const int chest=find(TEXT("chest")),head=find(TEXT("head"));
    bool chestSupports=numFeet>2,headSupports=false;
    for(int i=0;i<numFeet;++i){
        auto& f=feet[i];
        s<<f.bone;s.Serialize(&f.heel,12);s.Serialize(&f.toe,12);
        if(f.bone<0||f.bone>=count||f.heel.ContainsNaN()||f.toe.ContainsNaN())return false;
        int joint=f.bone;
        for(int j=0;j<3;++j){
            if(joint<0)return false;
            bones[joint].leg=true;joint=bones[joint].parent;
        }
        for(int pivot=f.bone;pivot>=0;pivot=bones[pivot].parent){
            chestSupports|=pivot==chest;
            headSupports|=pivot==head;
        }
    }
    reactionHinge=!chestSupports?chest:headSupports?-1:head;
    if(modelIndex<Foe){
        if(chest<0||reactionHinge!=chest||bones[chest].parent<0)return false;
        for(int j=0;j<count;++j)
            bones[j].upper=j==chest||(bones[j].parent>=0&&bones[bones[j].parent].upper);
        if(!BindHands())return false;
    }
    if(archer){
        // Additional markers follow the arrow and string independently
        // of the wrist pivots in Ranger.blend.
        arrow=find(TEXT("weapon.R"));cord=find(TEXT("weapon.L"));
        if(arrow<0||cord<0||bones[arrow].parent!=find(TEXT("hand.R"))||
           bones[cord].parent!=find(TEXT("hand.L"))||!bones[arrow].upper||!bones[cord].upper)return false;
        uint8 marker[4]{};s.Serialize(marker,4);
        s.Serialize(&nock,12);s.Serialize(&shaft,12);s.Serialize(&knot,12);
        if(s.IsError()||FMemory::Memcmp(marker,"BOW1",4)||nock.ContainsNaN()||
           shaft.ContainsNaN()||knot.ContainsNaN())return false;
        shaft-=nock;
        if(shaft.Size()<.5f||shaft.Size()>2.f)return false;
        shaft.Normalize();
        // The same shaft travels with the chest until the glove reaches
        // it at frame 3. Derive that socket from the original idle pose,
        // before recentering the keys below.
        int link=arrow;
        while(link!=chest){
            if(link<0)return false;
            quiver=quiver*actions[Idle].data[link];
            link=bones[link].parent;
        }
    }
    if(modelIndex==7){
        gripHand=find(TEXT("hand.R"));
        secondHand=find(TEXT("hand.L"));
        if(secondHand<0||gripHand<0)return false;
        const int elbow=bones[secondHand].parent;
        if(elbow<0||bones[elbow].parent<0)return false;
        auto rest=[&](int link){
            FTransform3f transform=FTransform3f::Identity;
            for(;link>=0;link=bones[link].parent)transform=transform*actions[Idle].data[link];
            return transform;
        };
        secondGrip=rest(secondHand).GetRelativeTransform(rest(gripHand));
    }
    if(modelIndex<Foe){
        // Animated keys store the delta relative to the armature origin.
        // Interpolate the local displacement of the joint itself. This
        // preserves both rigid elbows and intentional translations such
        // as pelvis motion, the floating crystal and the Ranger's nock.
        for(auto& clip:actions)for(int j=0;j<clip.data.Num();++j){
            auto& key=clip.data[j];
            const FVector3f at=anchor(j%count);
            key.SetTranslation(key.TransformPosition(at)-at);
        }
    }
    return true;
}
void FMovingCast::Init(AActor* scene,FWindStage* stage){
    owner=stage;
    if(FParse::Param(FCommandLine::Get(),TEXT("LegacyMotion")))return;
    auto* base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Fleet/M_Motion.M_Motion"));
    if(!base)return;
    palette=UTexture2D::CreateTransient(Width,Rows,PF_A32B32G32R32F);
    if(!palette)return;
    palette->SRGB=false;
    palette->NeverStream=true;palette->Filter=TF_Nearest;
    palette->UpdateResource();
    auto* mat=UMaterialInstanceDynamic::Create(base,scene);
    mat->SetTextureParameterValue(TEXT("BoneRows"),palette);
    int loaded=0,chapters=0,expected=0;
    for(int i=0;i<Ensemble;++i){
        const int which=(i-Guardians)%flight::ChapterEntries;
        if(i>=Guardians){
            if(!flight::chapterActive(which))continue;
            ++expected;
        }
        const FString code=i>=Guardians?FString::Printf(TEXT("arc%c%02d"),i<Kin?'B':i<Lieutenants?'C':'M',which+1):
            i<Foe?FString::Printf(TEXT("hero%d"),i):
            i<Regent?FString::Printf(TEXT("foe%d"),i-Foe):i==Regent?FString(TEXT("regent")):
            i<Iron?FString::Printf(TEXT("breed%d"),1+i-Breed):FString(i==Iron?TEXT("ironmask"):i==Rook?TEXT("rook"):i==Moth?TEXT("moth"):i==Toad?TEXT("toad"):i==Crow?TEXT("crow"):TEXT("wisp"));
        auto& model=models[i];
        if(!model.load(sillage::workshop::clips(i>=Guardians)/code,i)||
           (i>=Guardians&&(!model.actions[Walk].samples||!model.actions[Run].samples||!model.actions[Attack].samples||
                            !model.actions[Cast].samples||!model.actions[Skill].samples||!model.actions[Guard].samples||
                            !model.actions[Death].samples||!model.actions[Rise].samples))||
           (i<Foe&&(!model.actions[Attack].samples||!model.actions[Skill].samples||
                    !model.actions[Cast].samples||(i==5&&!model.actions[Carnage].samples)))){
            UE_LOG(LogTemp,Warning,TEXT("Motion data unavailable %s"),*code);
            continue;
        }
        const FString name=TEXT("P_")+code;
        auto* asset=LoadObject<UStaticMesh>(nullptr,*(sillage::workshop::fleet(name)+name+TEXT(".")+name));
        if(!asset)continue;
        auto* m=NewObject<UInstancedStaticMeshComponent>(scene);
        m->SetMobility(EComponentMobility::Movable);m->SetStaticMesh(asset);
        m->SetCanEverAffectNavigation(false);m->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        m->SetCastShadow(false);m->SetNumCustomDataFloats(10);
        m->SetMaterial(0,mat);
        scene->AddInstanceComponent(m);m->RegisterComponent();
        model.batch.Mesh=m;
        if(i>=Guardians)++chapters;else ++loaded;
    }
    UE_LOG(LogTemp,Display,TEXT("Motion: %d/%d rigs, palette %dx%d"),loaded,int(Total),Width,Rows);
    UE_LOG(LogTemp,Display,TEXT("ChapterMotion rigs=%d/%d stage=%d"),chapters,expected,flight::chapterStage());
    if(!loaded&&!chapters)palette=nullptr;
    if(models[7].batch.Mesh){
        auto skin=MakeShared<FVoidReaper>();
        if(skin->Load(scene,models[7]))reaper=skin;
        else UE_LOG(LogTemp,Warning,TEXT("hero7.vr3 missing or incompatible. Using original rig."));
    }
}
void FMovingCast::Begin(float step,int level,int key){
    dt=FMath::Clamp(step,0.f,.1f);quality=level;++frame;
    if(reaper)reaper->elapsed+=dt;
    if(key!=sceneKey){tracks.Reset();sceneKey=key;}
    rows.Reset();
}
void FMovingCast::End(){
    if(reaper)reaper->End();
    if(!palette)return;
    for(auto it=tracks.CreateIterator();it;++it)if(it.Value().tick!=frame)it.RemoveCurrent();
    if(rows.Num()){
        // Both buffers outlive this game tick, including on a threaded RHI.
        auto* pixels=new FVector4f[rows.Num()];
        FMemory::Memcpy(pixels,rows.GetData(),rows.Num()*sizeof(FVector4f));
        auto* region=new FUpdateTextureRegion2D(0,0,0,0,Width,rows.Num()/Width);
        palette->UpdateTextureRegions(0,1,region,Width*16,16,reinterpret_cast<uint8*>(pixels),
            [](uint8* p,const FUpdateTextureRegion2D* area){delete[] reinterpret_cast<FVector4f*>(p);delete area;});
    }
    for(auto& m:models)m.batch.Flush();
}

// A long weapon links two branches. The artist's left glove travels
// with the shaft. Blending the shoulders independently can leave the
// cuff behind. Bend the elbow in its animated plane and preserve twist.
void FMovingCast::SupportGrip(const FModel& model){
    const int c=model.secondHand,b=model.bones[c].parent,a=model.bones[b].parent;
    const auto target=model.secondGrip*pose.delta[model.gripHand];
    const auto u=model.bones[a].pivot,v=model.bones[b].pivot,w=model.bones[c].pivot;
    const auto shoulder=pose.delta[a].TransformPosition(u);
    const auto elbow=pose.delta[b].TransformPosition(v);
    const auto wrist=pose.delta[c].TransformPosition(w);
    const auto delta=target.TransformPosition(w)-shoulder;
    const float upper=(elbow-shoulder).Size(),lower=(wrist-elbow).Size();
    const auto oldAxis=(wrist-shoulder).GetSafeNormal(),n=delta.GetSafeNormal();
    if(oldAxis.IsNearlyZero()||n.IsNearlyZero())return;
    const auto align=FQuat4f::FindBetweenNormals(oldAxis,n);
    const auto pole=FVector3f::VectorPlaneProject(align.RotateVector(elbow-shoulder),n).GetSafeNormal();
    if(pole.IsNearlyZero())return;
    const float d=FMath::Clamp(delta.Size(),FMath::Abs(upper-lower)+.0001f,upper+lower-.0001f);
    const float x=(upper*upper-lower*lower+d*d)/(2*d);
    const auto next=shoulder+x*n+pole*FMath::Sqrt(FMath::Max(0.f,upper*upper-x*x));
    const auto end=shoulder+n*d;
    auto place=[&](int bone,FVector3f previous,FVector3f direction,FVector3f point){
        auto& poseBone=pose.delta[bone];
        const auto turn=FQuat4f::FindBetweenVectors(previous,direction);
        poseBone.SetRotation((turn*poseBone.GetRotation()).GetNormalized());
        poseBone.AddToTranslation(point-poseBone.TransformPosition(model.bones[bone].pivot));
    };
    place(a,elbow-shoulder,next-shoulder,shoulder);
    place(b,wrist-elbow,end-next,next);
    const auto old=pose.delta[c];
    auto hand=target;
    hand.AddToTranslation(end-target.TransformPosition(w));
    pose.delta[c]=hand;
    for(int i=c+1;i<model.count;++i)
        if(model.bones[i].parent==c)pose.delta[i]=pose.delta[i].GetRelativeTransform(old)*hand;
}

#include "WeaponClearance.inl"

// Two-link inverse kinematics. Preserve the anatomical pole in bind space
// (front knees and rear hocks point in opposite directions). During stance
// lock position AND toe direction. A pivot too large for the limb starts a
// new step. Never drag an anchor across a teleport or turn a joint inside out.
void FMovingCast::Support(FTrack& track,const FInput& input,FVector p,float angle,float scale,float rate,uint64 uid){
    const FModel& model=*pose.model;
    if(!model.numFeet||input.death>=0||input.rise>=0||input.dodge>.05f||input.flying)return;
    const FQuat root=FRotator(0,angle,0).Quaternion();
    const FVector forward=track.heading;
    const float cycle=FMath::Lerp(model.stride[0],model.stride[1],rate);
    // H8 has a narrow travelling stance and a true flight phase. Its idle
    // ankle pivots are wider than the foot tracks in both locomotion clips.
    const bool veiled=track.model==8;
    const float stance=.5f-(veiled?.10f:.105f)*rate;
    const double reach=(veiled?.5*stance:.244)*cycle*scale;
    FVector3f goals[Feet];
    bool previous[Feet]{},fresh[Feet]{};
    float lower=0;
    for(int j=0;j<model.numFeet;++j){
        auto& pin=track.pins[j];
        const auto& foot=model.feet[j];
        const int ankle=foot.bone,shin=model.bones[ankle].parent,hip=model.bones[shin].parent;
        const FVector3f u=model.bones[hip].pivot,v=model.bones[shin].pivot,w=model.bones[ankle].pivot;
        const float phase=FMath::Frac(track.phase+float(j%2)*.5f);
        const bool still=track.pace<.05f;
        FVector lane(w);
        if(veiled)lane.Y=FMath::Lerp(w.Y,(j?1.f:-1.f)*FMath::Lerp(.132f,.121f,rate),track.pace);
        const FVector rest=p+root.RotateVector(lane)*scale;
        const bool displaced=pin.planted&&((pin.world-rest).Size2D()>reach*1.42+.06*scale||
            FMath::Abs(FMath::FindDeltaAngleDegrees(pin.angle,angle))>48.f);
        const auto lastPoint=pin.world;
        const float lastHeading=pin.angle;
        previous[j]=pin.planted;fresh[j]=pin.tickless;
        if(displaced){pin.planted=false;pin.from=pin.world;}
        const auto animated=pose.delta[ankle].TransformPosition(veiled?w:foot.heel);
        const float height=FMath::Max(0.f,animated.Z-(veiled?w.Z:0.f));
        if(!displaced&&(still||phase<stance)){
            if(!pin.planted){
                const float fraction=veiled?(still?0.f:1-2*phase/stance):1-4*phase;
                pin.world=rest+forward*(reach*fraction*track.pace);
                if(veiled)pin.toeYaw=(j?-12.f:12.f)*track.pace;
                pin.world.Z=p.Z+(w.Z-foot.heel.Z)*scale;
                pin.angle=angle;
            }
            pin.planted=true;
        }else{
            if(pin.planted)pin.from=pin.world;
            const float f=FMath::Clamp((phase-stance)/(1-stance),0.f,1.f);
            const auto goal=rest+forward*(reach*track.pace);
            if(pin.tickless)pin.from=rest-forward*(reach*track.pace);
            if(!displaced){
                // Follow the authored heel recovery in the direction of travel.
                // Keep the same reversal and teleport limits as the other heroes.
                pin.world=veiled ? rest+forward*double((animated.X-w.X)*scale)
                                 : FMath::Lerp(pin.from,goal,double(FMath::SmoothStep(0.f,1.f,f)));
                pin.world.Z=p.Z+(w.Z-foot.heel.Z+height)*scale;
                pin.angle=angle;
            }
            pin.planted=false;
        }
        if(track.model<Foe&&(!pin.tickless||pin.landing)&&(!previous[j]||!pin.planted)){
            // The direction of travel can reverse on the last frame of
            // the swing. Chase the new contact instead of teleporting the
            // boot across the other leg. Once planted, never slide it.
            const double flightStep=dt*scale*FMath::Lerp(6.f,16.f,rate);
            const FVector delta=pin.world-lastPoint;
            if(delta.SizeSquared()>flightStep*flightStep){
                pin.world=lastPoint+delta.GetSafeNormal()*flightStep;
                pin.planted=false;
            }
            // The torso turns first. Keep the toe from jumping to the
            // opposite side of the heel during a hard reversal. The boot
            // must catch up before taking another fixed ground contact.
            const float arc=2000.f*dt;
            const float bend=FMath::FindDeltaAngleDegrees(lastHeading,angle);
            pin.angle=FMath::UnwindDegrees(lastHeading+FMath::Clamp(bend,-arc,arc));
            if(FMath::Abs(bend)>arc)pin.planted=false;
        }
        pin.tickless=pin.landing=false;
        goals[j]=FVector3f(root.UnrotateVector(pin.world-p)/scale);
        if(!pin.planted){
            const auto boot=pose.delta[ankle].GetRotation();
            const float low=goals[j].Z+FMath::Min(boot.RotateVector(foot.toe-w).Z,boot.RotateVector(foot.heel-w).Z);
            if(low<0)goals[j].Z-=low;
        }
        const auto leg=pose.delta[hip].TransformPosition(u)-goals[j];
        const float span=(u-v).Size()+(v-w).Size()-.0008f;
        const float drop=leg.Z-FMath::Sqrt(FMath::Max(0.f,span*span-leg.SizeSquared2D()));
        lower=FMath::Max(lower,FMath::Min(.115f,drop));
    }
    if(lower>0)for(int i=0;i<model.count;++i)pose.delta[i].AddToTranslation(FVector3f(0,0,-lower));
    for(int j=0;j<model.numFeet;++j){
        const auto& sole=model.feet[j];
        const int c=sole.bone,b=model.bones[c].parent,a=model.bones[b].parent;
        const FVector3f u=model.bones[a].pivot,v=model.bones[b].pivot,w=model.bones[c].pivot;
        const FVector3f hip=pose.delta[a].TransformPosition(u),axis=goals[j]-hip;
        const float l=(v-u).Size(),r=(w-v).Size();
        const float d=FMath::Clamp(axis.Size(),FMath::Abs(l-r)+.0001f,l+r-.0001f);
        const float x=(l*l-r*r+d*d)/(2*d);
        const auto n=axis.IsNearlyZero()?-FVector3f::UpVector:axis.GetSafeNormal();
        if(FMath::Abs(d-axis.Size())>.00001f){
            // An abrupt course correction can put the pinned shoe beyond
            // the knee's reach. Release that single contact, never stretch.
            goals[j]=hip+n*d;
            auto& slipping=track.pins[j];
            slipping.planted=false;
            slipping.from=slipping.world=p+root.RotateVector(FVector(goals[j]))*scale;
        }
        // Bind triangles on the hind limbs may be mirrored or almost
        // straight. Keep the pole authored on the evaluated Blender chain.
        const auto animatedHip=pose.delta[a].TransformPosition(u);
        const auto animatedKnee=pose.delta[b].TransformPosition(v);
        const auto animatedAnkle=pose.delta[c].TransformPosition(w);
        const auto ref=FVector3f::VectorPlaneProject(animatedKnee-animatedHip,(animatedAnkle-animatedHip).GetSafeNormal()).GetSafeNormal();
        const FVector3f pole=FVector3f::VectorPlaneProject(ref.IsNearlyZero()?FVector3f::ForwardVector:ref,n).GetSafeNormal();
        const auto knee=hip+n*x+pole*FMath::Sqrt(FMath::Max(0.f,l*l-x*x));
        auto place=[&](int index,FQuat4f q,FVector3f base,FVector3f dest){
            pose.delta[index]=FTransform3f(q,dest-q.RotateVector(base));
        };
        place(a,FQuat4f::FindBetweenVectors(v-u,knee-hip),u,hip);
        place(b,FQuat4f::FindBetweenVectors(w-v,goals[j]-knee),v,knee);
        auto& pin=track.pins[j];
        const float toeOffset=veiled&&pin.planted?pin.toeYaw:0.f;
        const FQuat4f flat(FVector3f::UpVector,FMath::DegreesToRadians(pin.angle-angle+toeOffset));
        auto boot=pin.planted?flat:pose.delta[c].GetRotation();
        if(track.model<Foe&&!pin.planted)boot=flat*boot;
        place(c,boot,w,goals[j]);
        if(pin.planted&&!previous[j]&&!fresh[j]&&track.pace>.16f){
            pose.landed=true;
            if(sillage::probe::active)sillage::probe::Event(TEXT("plant"),uid,j);
        }
        if(owner->measure||sillage::probe::active){
            auto world=[&](FVector3f rest){return p+root.RotateVector(FVector(pose.delta[c].TransformPosition(rest)))*scale;};
            const auto toe=world(sole.toe);
            if(pin.planted&&previous[j]&&owner->measure){
                if((uid>>32)==3)owner->hostile.sample(pin.last,toe,dt);
                if((uid>>32)==2)owner->allied.sample(pin.last,toe,dt);
            }
            pin.last=toe;
            if(sillage::probe::active)sillage::probe::Foot(uid,j,world(sole.heel),toe,pin.planted,previous[j]);
        }
    }
}

bool FMovingCast::Draw(int index,uint64 uid,FVector p,float yaw,float scale,FLinearColor tint,FLinearColor bias,const FInput& input){
    if(index<0||index>=Ensemble||!models[index].batch.Mesh||scale<.0001f)return false;
    if(rows.Num()>=Width*Rows){++overflow;return false;}
    peakRows=FMath::Max(peakRows,rows.Num()/Width+1);
    if(sillage::probe::active)sillage::probe::Model(uid,index,p);
    FModel& model=models[index];
    auto& state=tracks.FindOrAdd(uid);
    FVector travel=p-state.last;
    const bool reset=input.reset||state.model!=index||state.tick+1!=frame||travel.SizeSquared2D()>2.25*scale*scale;
    if(reset){
        state={};state.model=index;state.angle=yaw;travel=FVector::ZeroVector;
        state.clock=.013f*(uid%137);
    }
    const bool resized=!FMath::IsNearlyEqual(state.scale,scale,.0001f);
    if(resized)for(auto& pin:state.pins)pin={};
    state.scale=scale;
    state.tick=frame;state.reaperSurface=false;
    const float turn=FMath::FindDeltaAngleDegrees(state.angle,yaw);
    const float distance=travel.Size2D()/scale;
    const float speed=dt>0?FMath::Min(14.f,distance/dt):0.f;
    const bool spirit=index==7&&reaper.IsValid();
    if(dt>0){
        const float target=FMath::SmoothStep(1.55f,4.7f,speed);
        state.rate=spirit?FMath::FInterpTo(state.rate,target,dt,8.f):target;
    }
    const float rate=state.rate;
    const float cycle=FMath::Max(.42f,FMath::Lerp(model.stride[0],model.stride[1],rate));
    const float activity=spirit?speed:FMath::Max(speed,FMath::Abs(turn)*.065f);
    state.pace=FMath::FInterpTo(state.pace,FMath::Clamp(activity*1.1f,0.f,1.f),dt,spirit?9.f:(activity>.02f?23.f:16.f));
    if(distance>.0001f)state.heading=travel.GetSafeNormal2D();
    if(activity>.01f)state.phase=FMath::Frac(state.phase+FMath::Min(dt*4.6f,(distance+FMath::Abs(turn)*.0026f)/cycle));
    state.clock+=dt;
    state.angle=yaw;state.last=p;
    // Semi-implicit damped response at a bounded timestep. The first bone
    // pivots on the seam. Its children inherit the lag and add a smaller curl.
    if(dt>0){
        const int steps=FMath::CeilToInt(dt*90);
        const float h=dt/steps;
        const float tail=FMath::Clamp(speed*.037f+input.dodge*.28f,0.f,.51f);
        const float side=FMath::Clamp(turn/dt*.00042f,-.22f,.22f);
        for(int i=0;i<steps;++i){
            state.velocity+=(165*(tail-state.lag)-22*state.velocity)*h;
            state.lag=FMath::Clamp(state.lag+h*state.velocity,0.f,.54f);
            state.turn+=(118*(side-state.sway)-19*state.turn)*h;
            state.sway=FMath::Clamp(state.sway+h*state.turn,-.24f,.24f);
        }
    }
    pose.model=&model;pose.landed=false;
    struct FBlend {const FTransform3f *from,*to;float weight,t;int clip;float upper;};
    TArray<FBlend,TInlineAllocator<10>> layers;
    auto layer=[&](int key,float t,float weight){
        if(weight<.0001f)return;
        const auto& clip=model.actions[key];
        if(!clip.samples)return;
        float at=FMath::Clamp(t,0.f,1.f)*(clip.samples-1);
        int lo=FMath::Min(clip.samples-2,int(at));
        const auto* a=clip.data.GetData()+lo*model.count;
        weight=FMath::Min(1.f,weight);
        layers.Add({a,a+model.count,weight,at-lo,key,weight});
    };
    const float idle=input.cycle>=0?FMath::Frac(input.cycle):FMath::Frac(state.clock/model.actions[Idle].duration);
    if(RequireMotionBase(state.pace,model.actions[Walk].samples,model.actions[Run].samples))layer(Idle,idle,1);
    if(rate<1.f||state.pace<1.f)layer(Walk,state.phase,state.pace);
    layer(Run,state.phase,state.pace*rate);
    // No partial blend may ever start on data from the previous actor.
    if(layers.IsEmpty()||layers[0].weight!=1.f){
        if(sillage::probe::active)++sillage::probe::active->invalid;
        layers.Reset();layer(Idle,idle,1);
    }
    // A manual ability can interrupt a long sweep on any frame. Sample
    // its contact immediately but admit the new pose over the first 45 ms.
    // The gesture clock, impact and traces still start on the command.
    auto enter=[](float remaining,float speed){
        return FMath::SmoothStep(-.02f,.045f,(1-remaining)/speed);
    };
    const float castIn=index<Foe?enter(input.cast,2.25f):1.f;
    const float skillIn=index<Foe?enter(input.skill,1.85f):1.f;
    // Limit a fully occupied arm once. Multiplying the authored exit
    // fade a second time can roll the Ironbreaker's barrel into his cuff.
    const float manual=index<Foe?input.timing.commandWeight:1.f;
    const bool lowering=input.prepare>0&&input.timing.intent==0;
    const float entry=index<Foe?state.lift.update(input.attack,input.prepare,dt,reset,lowering):1.f;
    if(input.guard>0)layer(Guard,.45f,input.guard*castIn);
    if(index<Foe){
        const auto& hero=input.timing;
        if(model.arrow<0)layer(Attack,hero.attackPhase,hero.attackWeight*entry);
        if(index==5){
            layer(hero.carnage?Carnage:Cast,hero.feastPhase,FMath::Min(manual,hero.feastWeight));
        }else if(input.cast>0)layer(Cast,1-.6f*input.cast,castIn*FMath::Min(manual,3*input.cast));
    }else if(index>=Guardians&&input.maneuver>=0&&input.maneuver<4){
        constexpr int gestures[]={Attack,Cast,Skill,Guard};
        layer(gestures[input.maneuver],input.gesturePhase,input.gestureWeight);
    }else{
        if(input.prepare>0&&!input.attack)layer(input.spell?Cast:Attack,input.prepare*.37f,input.prepare);
        if(input.attack>0)layer(input.spell?Cast:Attack,1-.6f*input.attack,FMath::Min(1.f,3*input.attack));
        if(input.cast>0)layer(Cast,1-.6f*input.cast,FMath::Min(1.f,3*input.cast));
    }
    if(input.skill>0)layer(Skill,1-.6f*input.skill,skillIn*FMath::Min(manual,3*input.skill));
    if(input.hit>0)layer(Hit,1-input.hit,.7f*input.hit);
    if(input.dodge>0)layer(Dodge,index==Toad?input.dodge:input.dodgePhase,index==Toad?1.f:input.dodge);
    // Archery is a two-handed constraint. A cast, dodge or hit may still
    // animate the lower body. Keep the arms and chest together during the
    // draw, then return to the concurrent action during recovery.
    if(model.arrow>=0)layer(Attack,input.timing.attackPhase,input.timing.attackWeight*entry);
    if(index==Crow&&input.flying)layer(Walk,idle,1);
    if(input.rise>=0)layer(Rise,input.rise,1.f);
    if(input.death>=0)layer(Death,input.death,1.f);
    const bool standing=input.death<0&&input.rise<0;
    if(standing&&index<Foe){
        float alpha[Clips]{};
        for(const auto& a:layers)alpha[a.clip]=a.weight;
        const int spell=alpha[Carnage]>0?Carnage:Cast;
        const auto parts=flight::upperCommands(alpha[spell],alpha[Skill],alpha[Hit],alpha[Dodge],manual);
        alpha[spell]=parts.cast;alpha[Skill]=parts.skill;
        alpha[Hit]=parts.hit;alpha[Dodge]=parts.dodge;
        for(auto& a:layers)a.upper=alpha[a.clip];
    }
    const int hinge=input.bend.IsZero()||!standing?-1:model.reactionHinge;
    const int bowHand=model.cord>=0?model.bones[model.cord].parent:-1;
    const float shotFrame=1.f+20*input.timing.attackPhase;
    for(int i=0;i<model.count;++i){
        const auto& bone=model.bones[i];
        auto& value=pose.delta[i];
        for(const auto& a:layers){
            if(bone.leg&&((a.clip>=Attack&&a.clip<=Guard)||a.clip==Carnage)&&state.pace>.1f)continue;
            if(model.arrow>=0&&a.clip==Attack&&!bone.upper)continue;
            FTransform3f local;
            local.Blend(a.from[i],a.to[i],a.t);
            if(i==model.arrow&&a.clip==Attack&&!input.attack&&input.prepare>=.25f){
                // During extraction the fingers let the shaft slide between
                // them. Retain the authored distance along the rotating axis.
                const float slide=FMath::Lerp(a.from[i].GetTranslation().Size(),a.to[i].GetTranslation().Size(),a.t);
                local.SetTranslation(-slide*local.TransformVector(model.shaft));
            }
            const float mix=bone.upper?a.upper:a.weight;
            if(mix>=1)value=local;
            else value.BlendWith(local,mix);
        }
        if(index<Foe){
            const auto at=model.anchor(i);
            value.AddToTranslation(at-value.TransformVector(at));
        }
        if(i==hinge){
            const FQuat4f q(input.bend.Quaternion());
            value=FTransform3f(q,bone.pivot-q.RotateVector(bone.pivot))*value;
        }
        if(bone.cloth&&input.death<0){
            const bool tip=bone.parent>=0&&model.bones[bone.parent].cloth;
            const float gain=bone.skirt?.11f:tip?.28f:.56f;
            if(!tip||quality>0){
                const FQuat4f q=FQuat4f(FVector3f::RightVector,state.lag*gain)*FQuat4f(FVector3f::ForwardVector,state.sway*gain);
                value=FTransform3f(q,bone.pivot-q.RotateVector(bone.pivot))*value;
            }
        }
        if(bone.parent>=0)value=value*pose.delta[bone.parent];
        if(!standing||index>=Foe)continue;
        // Rotate the entire branch about a point in the evaluated model.
        // Children inherit the new transform without moving a pinned foot.
        auto tilt=[&](FVector3f centre,FVector3f axis,float degrees){
            const FQuat4f q(axis,FMath::DegreesToRadians(degrees));
            value=value*FTransform3f(q,centre-q.RotateVector(centre));
        };
        if(i==bowHand&&state.pace>0&&input.timing.attackWeight>0){
            // Cant the bow away from the forward boot while reaching for
            // a shaft and when lowering the bow. Square it before nocking.
            const float bank=4.25f*(1-FMath::SmoothStep(5.f,6.8f,shotFrame))
                             +2.75f*(1-FMath::SmoothStep(6.76f,7.f,shotFrame))
                             +2.75f*FMath::SmoothStep(11.f,15.f,shotFrame);
            tilt(value.TransformPosition(bone.pivot),FVector3f::RightVector,
                -bank*input.timing.attackWeight*state.pace);
        }else if(i==model.arrow&&shotFrame>4.5f&&shotFrame<5.f){
            // The tip leaves the quiver between two samples. Roll it past
            // the outside of the forearm, keeping the shaft in the fingers.
            const float t=FMath::Min3(1.f,(shotFrame-4.5f)/.19f,(5.f-shotFrame)/.165f);
            const auto& pelvis=pose.delta[model.bones[model.reactionHinge].parent];
            tilt(pose.delta[bone.parent].TransformPosition(model.nock),
                pelvis.TransformVectorNoScale(FVector3f::RightVector),38.f*t*(2-t));
        }else if(index==7&&i==model.reactionHinge&&state.pace>0){
            // Lift the long two-handed shaft as one piece on the stride.
            // Release the adjustment during authored actions.
            const float carry=state.pace*(1-input.timing.attackWeight)*(1-input.dodge)*
                (1-FMath::Min(1.f,3*FMath::Max(input.cast,input.skill)));
            tilt(value.TransformPosition(bone.pivot),FVector3f::RightVector,-5.f*carry);
        }
    }
    if(model.secondHand>=0)SupportGrip(model);
    if(input.dodge>.05f||input.rise>=0||input.death>=0||input.flying)for(auto& f:state.pins)f={};
    if(standing&&index<Foe&&input.dodge>.05f){
        // A planted foot has no authority during a dodge. Remember the
        // airborne boot only as a starting point for the next landing.
        const FQuat facing=FRotator(0,yaw,0).Quaternion();
        for(int j=0;j<model.numFeet;++j){
            auto& pin=state.pins[j];
            const int boot=model.feet[j].bone;
            const auto local=pose.delta[boot].TransformPosition(model.bones[boot].pivot);
            pin.world=p+facing.RotateVector(FVector(local))*scale;
            pin.angle=yaw;pin.landing=true;
        }
    }
    Support(state,input,p,yaw,scale,rate,uid);
    if(standing&&index<Foe)ClearHands(model,index,input);
    if(model.arrow>=0){
        auto& arrow=pose.delta[model.arrow];
        auto& cord=pose.delta[model.cord];
        if(input.attack>0){
            // From contact on, only Flight draws the projectile. The other
            // arrows in the quiver are unaffected.
            arrow=FTransform3f(FQuat4f::Identity,FVector3f(0,0,1.1f),FVector3f::ZeroVector);
        }else if(!standing||input.prepare<.25f){
            arrow=model.quiver*pose.delta[model.reactionHinge];
        }else if(input.prepare>=.75f){
            // Frames 7..9. Correct the sub-frame interpolation of the string
            // centre only. Both bow tips stay attached to the other hand.
            cord.AddToTranslation(arrow.TransformPosition(model.nock)-cord.TransformPosition(model.knot));
        }
    }
    if(index<Foe&&sillage::probe::active&&!sillage::probe::active->team){
        // Record what was actually sampled at Draw, separately from the
        // FX and Action counters. No traces in performance or player runs.
        for(const auto& a:layers){
            const auto& clip=model.actions[a.clip];
            const float sample=float((a.from-clip.data.GetData())/model.count)+a.t;
            sillage::probe::Event(TEXT("pose"),uid,100*index+a.clip,1+sample);
        }
        if(model.arrow>=0&&(input.attack>0||input.prepare>=.25f)&&input.rise<0&&input.death<0){
            const auto& arrow=pose.delta[model.arrow];
            const auto nock=arrow.TransformPosition(model.nock);
            if(input.attack>0)sillage::probe::Event(TEXT("flight"),uid,2,arrow.GetScale3D().Size());
            else{
                const auto glove=pose.delta[model.bones[model.arrow].parent].TransformPosition(model.nock);
                const auto axis=arrow.TransformVector(model.shaft).GetSafeNormal();
                const float slide=FMath::Clamp(FVector3f::DotProduct(glove-nock,axis),0.f,.43f);
                sillage::probe::Event(TEXT("grip"),uid,2,(nock+slide*axis-glove).Size()*1000);
                if(input.prepare>=.75f){
                    const auto knot=pose.delta[model.cord].TransformPosition(model.knot);
                    sillage::probe::Event(TEXT("nock"),uid,2,(nock-knot).Size()*1000);
                }
            }
        }
    }
    if(input.poseOnly)return true; // Continue foot locks behind a local occlusion marker.
    if(watchInputs&&index<Foe&&uid==sillage::probe::Hero(0)){
        // Inspect the submitted layers, including interruptions. On the
        // upper body each successive layer blends with the previous result.
        // A zero remainder means an earlier action was fully overwritten.
        submitted={};
        submitted.tick=frame;
        submitted.offset=rows.Num();
        submitted.poseInfo=FVector4f(input.timing.intent,input.attack,input.dodge,state.pace);
        submitted.approach=input.prepare;
        // Metres, before conversion to UE centimetres. The two contact
        // bits follow .sole order. Do not carry a pin through a reset.
        const int flags=int(state.pins[0].planted)+2*int(state.pins[1].planted)+4*int(reset||resized);
        submitted.origin=FVector4f(float(p.X),float(p.Y),float(p.Z),float(flags));
        float left=1;
        for(int j=layers.Num()-1;j>=0;--j){
            const auto& a=layers[j];
            const auto& clip=model.actions[a.clip];
            const float sample=float((a.from-clip.data.GetData())/model.count)+a.t;
            const bool twice=(index==2&&a.clip==Attack)||a.clip==Carnage;
            submitted.key[a.clip]=1+sample*(twice?.5f:1.f);
            submitted.upper[a.clip]=a.upper*left;
            left*=1-a.upper;
        }
    }
    // Sampling, pins, IK, sockets and the movement probe above use the
    // actual origin. Only the render instance and the material palette are
    // placed nearer the camera. No additional draw, track or collision.
    const float drawScale6=scale*input.drawDepth6;
    const FVector drawOrigin6=owner->DrawPoint6(p,input.drawDepth6);
    auto& b=model.batch;
    const FQuat rot=FRotator(0,yaw,0).Quaternion();
    // Keep the rig available for attachment queries and motion traces.
    // The R3 surface replaces only the visible instance, including fall/rise.
    if(spirit){
        // Apply lift once, outside the action blend, even during a moving cast.
        // The collision point and the character's shadow stay on the ground.
        const float hover=standing?state.pace*(1-FMath::Clamp(input.dodge,0.f,1.f)):0.f;
        const float swell=owner->viewPrefs.reducedMotion?0.f:.024f*FMath::Sin(state.clock*2.1f);
        const float lift=hover*(.14f+.08f*rate+swell);
        state.reaperSurface=reaper->Draw(layers,model,drawOrigin6+FVector::UpVector*(drawScale6*lift),rot,drawScale6,tint,bias,*owner,quality);
    }
    if(!state.reaperSurface){
        b.Poses.Emplace(rot,drawOrigin6*100,FVector(drawScale6));
        const auto weapon=input.weapon.A>0?input.weapon:bias;
        b.Dye.Append({tint.R,tint.G,tint.B,bias.R,bias.G,bias.B,float(rows.Num()/Width),weapon.R,weapon.G,weapon.B});
    }
    if(owner->outliningFoe&&((index>=Foe&&index<=Rook)||index>=Guardians))b.Outline(owner->Camera,float(rows.Num()/Width));
    const FQuat4f orient(rot);
    const int start=rows.AddZeroed(Width);
    auto* row=rows.GetData()+start;
    for(int i=0;i<model.count;++i){
        const auto& d=pose.delta[i];
        const auto axis=[&](FVector3f v){return orient.RotateVector(d.TransformVector(v)-v)*(drawScale6*100);};
        const auto x=axis(FVector3f::ForwardVector),y=axis(FVector3f::RightVector),z=axis(FVector3f::UpVector);
        const auto t=orient.RotateVector(d.GetTranslation())*(drawScale6*100);
        for(int j=0;j<3;++j)row[3*i+j]=FVector4f(x[j],y[j],z[j],t[j]);
    }
    auto* study=sillage::probe::active;
    const bool report=watchInputs&&index<Foe&&uid==sillage::probe::Hero(0);
    if(report||(study&&study->skinHero==index)){
        // Full local-to-world basis, without actor translation. Adding a
        // material row to this basis reconstructs the visible skin in cm.
        const auto x=orient.RotateVector(FVector3f::ForwardVector)*(drawScale6*100);
        const auto y=orient.RotateVector(FVector3f::RightVector)*(drawScale6*100);
        const auto z=orient.RotateVector(FVector3f::UpVector)*(drawScale6*100);
        static_assert(sizeof(FVector4f)==16);
        FVector4f header[4];
        for(int j=0;j<3;++j)header[1+j]=FVector4f(x[j],y[j],z[j],0.f);
        if(report)for(int j=0;j<3;++j)submitted.axes[j]=header[j+1];
        if(study&&study->skinHero==index){
            header[0]=FVector4f(2101.f,float(study->frame),float(index),float(model.count));
            study->skin.Append(reinterpret_cast<const uint8*>(header),int32(sizeof(header)));
            study->skin.Append(reinterpret_cast<const uint8*>(row),3*model.count*16);
        }
    }
    return true;
}
