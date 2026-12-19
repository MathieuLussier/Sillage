#include "MotionSkin.h"
#include "MotionProbe.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Actor.h"
#include "Serialization/MemoryReader.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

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
bool FMovingCast::FModel::load(const FString& file){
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
    static const ANSICHAR* names[]={"idle","walk","run","attack","cast","skill","guard","dodge","hit","death","rise"};
    for(int j=0;j<clips;++j){
        if(r.Tell()+32>r.TotalSize())return false;
        ANSICHAR tag[25]{};r.Serialize(tag,24);
        int k=0;
        while(k<Clips&&FCStringAnsi::Strcmp(names[k],tag))++k;
        if(k==Clips||actions[k].samples)return false;
        auto& a=actions[k];
        r<<a.samples<<a.duration;
        if(a.samples<2||a.samples>49||!(a.duration>0)||r.Tell()+40*count*a.samples>r.TotalSize())return false;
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
    if(numFeet<0||numFeet>Feet||contact.Num()!=12+28*numFeet)return false;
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
    int loaded=0;
    for(int i=0;i<Total;++i){
        const FString code=i<Foe?FString::Printf(TEXT("hero%d"),i):
            i<Regent?FString::Printf(TEXT("foe%d"),i-Foe):i==Regent?FString(TEXT("regent")):
            i<Iron?FString::Printf(TEXT("breed%d"),1+i-Breed):FString(i==Iron?TEXT("ironmask"):i==Rook?TEXT("rook"):i==Moth?TEXT("moth"):i==Toad?TEXT("toad"):i==Crow?TEXT("crow"):TEXT("wisp"));
        auto& model=models[i];
        if(!model.load(FPaths::ProjectContentDir()/TEXT("Motions")/code)){
            UE_LOG(LogTemp,Warning,TEXT("Motion data unavailable %s"),*code);
            continue;
        }
        const FString name=TEXT("P_")+code;
        auto* asset=LoadObject<UStaticMesh>(nullptr,*(TEXT("/Game/Fleet/")+name+TEXT(".")+name));
        if(!asset)continue;
        auto* m=NewObject<UInstancedStaticMeshComponent>(scene);
        m->SetMobility(EComponentMobility::Movable);m->SetStaticMesh(asset);
        m->SetCanEverAffectNavigation(false);m->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        m->SetCastShadow(false);m->SetNumCustomDataFloats(10);
        m->SetMaterial(0,mat);
        scene->AddInstanceComponent(m);m->RegisterComponent();
        model.batch.Mesh=m;++loaded;
    }
    UE_LOG(LogTemp,Display,TEXT("Motion: %d/%d rigs, palette %dx%d"),loaded,int(Total),Width,Rows);
    if(!loaded)palette=nullptr;
}
void FMovingCast::Begin(float step,int level,int key){
    dt=FMath::Clamp(step,0.f,.1f);quality=level;++frame;
    if(key!=sceneKey){tracks.Reset();sceneKey=key;}
    rows.Reset();
}
void FMovingCast::End(){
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
    const double reach=.244*cycle*scale;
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
        const float stance=.5f-.105f*rate;
        const FVector rest=p+root.RotateVector(FVector(w))*scale;
        const bool displaced=pin.planted&&((pin.world-rest).Size2D()>reach*1.42+.06*scale||
            FMath::Abs(FMath::FindDeltaAngleDegrees(pin.angle,angle))>48.f);
        previous[j]=pin.planted;fresh[j]=pin.tickless;
        if(displaced){pin.planted=false;pin.from=pin.world;}
        const float height=FMath::Max(0.f,pose.delta[ankle].TransformPosition(foot.heel).Z);
        if(!displaced&&(still||phase<stance)){
            if(!pin.planted){
                pin.world=rest+forward*(reach*(1-4*phase)*track.pace);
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
                pin.world=FMath::Lerp(pin.from,goal,double(FMath::SmoothStep(0.f,1.f,f)));
                pin.world.Z=p.Z+(w.Z-foot.heel.Z+height)*scale;
                pin.angle=angle;
            }
            pin.planted=false;
        }
        pin.tickless=false;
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
        const FQuat4f flat(FVector3f::UpVector,FMath::DegreesToRadians(pin.angle-angle));
        const auto boot=pin.planted?flat:pose.delta[c].GetRotation();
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
    if(index<0||index>=Total||!models[index].batch.Mesh||scale<.0001f)return false;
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
    if(!FMath::IsNearlyEqual(state.scale,scale,.0001f))for(auto& pin:state.pins)pin={};
    state.scale=scale;
    state.tick=frame;
    const float turn=FMath::FindDeltaAngleDegrees(state.angle,yaw);
    const float distance=travel.Size2D()/scale;
    const float speed=dt>0?FMath::Min(14.f,distance/dt):0.f;
    if(dt>0)state.rate=FMath::SmoothStep(1.55f,4.7f,speed);
    const float rate=state.rate;
    const float cycle=FMath::Max(.42f,FMath::Lerp(model.stride[0],model.stride[1],rate));
    const float activity=FMath::Max(speed,FMath::Abs(turn)*.065f);
    state.pace=FMath::FInterpTo(state.pace,FMath::Clamp(activity*1.1f,0.f,1.f),dt,activity>.02f?23.f:16.f);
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
    struct FBlend {const FTransform3f *from,*to;float weight,t;int clip;};
    TArray<FBlend,TInlineAllocator<10>> layers;
    auto layer=[&](int key,float t,float weight){
        if(weight<.0001f)return;
        const auto& clip=model.actions[key];
        if(!clip.samples)return;
        float at=FMath::Clamp(t,0.f,1.f)*(clip.samples-1);
        int lo=FMath::Min(clip.samples-2,int(at));
        const auto* a=clip.data.GetData()+lo*model.count;
        layers.Add({a,a+model.count,FMath::Min(1.f,weight),at-lo,key});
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
    if(input.guard>0)layer(Guard,.45f,input.guard);
    if(input.prepare>0&&!input.attack)layer(input.spell?Cast:Attack,input.prepare*.37f,input.prepare);
    if(input.attack>0)layer(input.spell?Cast:Attack,1-.6f*input.attack,FMath::Min(1.f,3*input.attack));
    if(input.cast>0)layer(Cast,1-.6f*input.cast,FMath::Min(1.f,3*input.cast));
    if(input.skill>0)layer(Skill,1-.6f*input.skill,FMath::Min(1.f,3*input.skill));
    if(input.hit>0)layer(Hit,1-input.hit,.7f*input.hit);
    if(input.dodge>0)layer(Dodge,index==Toad?input.dodge:.42f,index==Toad?1.f:input.dodge);
    if(index==Crow&&input.flying)layer(Walk,idle,1);
    if(input.rise>=0)layer(Rise,input.rise,1.f);
    if(input.death>=0)layer(Death,input.death,1.f);
    const int hinge=input.bend.IsZero()||input.death>=0||input.rise>=0?-1:model.reactionHinge;
    for(int i=0;i<model.count;++i){
        const auto& bone=model.bones[i];
        auto& value=pose.delta[i];
        for(const auto& a:layers){
            if(bone.leg&&a.clip>=Attack&&a.clip<=Guard&&state.pace>.1f)continue;
            FTransform3f local;
            local.Blend(a.from[i],a.to[i],a.t);
            if(a.weight>=1)value=local;
            else value.BlendWith(local,a.weight);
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
    }
    if(input.dodge>.05f||input.rise>=0||input.death>=0||input.flying)for(auto& f:state.pins)f={};
    Support(state,input,p,yaw,scale,rate,uid);
    if(input.poseOnly)return true; // Continue foot locks behind a local occlusion marker.
    auto& b=model.batch;
    const FQuat rot=FRotator(0,yaw,0).Quaternion();
    b.Poses.Emplace(rot,p*100,FVector(scale));
    const auto weapon=input.weapon.A>0?input.weapon:bias;
    b.Dye.Append({tint.R,tint.G,tint.B,bias.R,bias.G,bias.B,float(rows.Num()/Width),weapon.R,weapon.G,weapon.B});
    const FQuat4f orient(rot);
    const int start=rows.AddZeroed(Width);
    auto* row=rows.GetData()+start;
    for(int i=0;i<model.count;++i){
        const auto& d=pose.delta[i];
        const auto axis=[&](FVector3f v){return orient.RotateVector(d.TransformVector(v)-v)*(scale*100);};
        const auto x=axis(FVector3f::ForwardVector),y=axis(FVector3f::RightVector),z=axis(FVector3f::UpVector);
        const auto t=orient.RotateVector(d.GetTranslation())*(scale*100);
        for(int j=0;j<3;++j)row[3*i+j]=FVector4f(x[j],y[j],z[j],t[j]);
    }
    return true;
}
