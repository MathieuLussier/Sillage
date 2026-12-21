// R3 skin for hero 7. Keep MotionSkin's action mixer and network timing.
// Positions are local Blender metres until the final conversion to UE cm.
struct FVoidReaper {
    struct FPoint { FVector3f rest; FColor dye; uint8 fabric=0,joint=0; };
    struct FKey { FVector3f origin; FQuat4f rotation; float size; };
    struct FFrame { TArray<FKey> joints; TArray<FVector3f> cloth; };
    TArray<FPoint> points;
    TArray<int32> triangles;
    TArray<FIntPoint> edges;
    TArray<int32> dust;
    TArray<FFrame> frames;
    int32 start[FMovingCast::Carnage]{},counts[FMovingCast::Carnage]{};
    TArray<UProceduralMeshComponent*> pool;
    TArray<FVector> vertices;
    TArray<FColor> colors;
    TArray<FVector2D> clothXY,clothZMask;
    TStrongObjectPtr<UMaterialInterface> low;
    TStrongObjectPtr<UMaterialInstanceDynamic> galaxy;
    int activeQuality=-1;
    float materialTime=-1,materialGlow=-1;
    TArray<FVector3f> local;
    TArray<FLinearColor> dye;
    TArray<FKey> bones;
    AActor* scene=nullptr;
    int32 used=0;
    double elapsed=0;
    float paintedAt=-1;
    TArray<int32> sleeves[2][4];

    bool Load(AActor* actor,const FMovingCast::FModel& model){
        TArray<uint8> data;
        if(!FFileHelper::LoadFileToArray(data,*(FPaths::ProjectContentDir()/TEXT("Motions/hero7.vr3")))||
           data.Num()<68||FMemory::Memcmp(data.GetData(),"VR03",4))return false;
        FMemoryReader file(data);
        file.Seek(4);
        int32 n,cloth,groups,faces,extra;
        file<<n<<cloth<<groups<<faces<<extra;
        if(n<1||n>12000||cloth<1||cloth>n||groups<2||groups>64||
           faces<1||faces>30000||extra<0||extra>10000)return false;
        int32 total=0;
        for(int k=0;k<FMovingCast::Carnage;++k){
            file<<counts[k];
            if(counts[k]<2||counts[k]!=model.actions[k].samples)return false;
            start[k]=total;total+=counts[k];
        }
        if(file.TotalSize()!=file.Tell()+17*n+12*faces+8*extra+int64(total)*(groups*32+cloth*6))return false;
        points.Reserve(n+extra);
        for(int i=0;i<n;++i){
            FPoint v;
            file<<v.rest.X<<v.rest.Y<<v.rest.Z<<v.dye.R<<v.dye.G<<v.dye.B<<v.fabric<<v.joint;
            v.dye.A=255;
            const int sleeve=v.fabric>>2;
            if(sleeve){
                if(sleeve>8||i>=cloth)return false;
                sleeves[(sleeve-1)/4][(sleeve-1)%4].Add(i);
                v.fabric&=3;
            }
            if(v.rest.ContainsNaN()||v.fabric>3||(i<cloth?v.joint!=255:v.joint>=groups))return false;
            points.Add(v);
        }
        for(auto& arm:sleeves)if(arm[3].Num()!=8)return false;
        triangles.SetNumUninitialized(3*faces);
        file.Serialize(triangles.GetData(),12*faces);
        for(int i:triangles)if(i<0||i>=n+extra)return false;
        for(int i=0;i<extra;++i){
            int32 a,b;file<<a<<b;
            if(!points.IsValidIndex(a)||!points.IsValidIndex(b)||points[a].fabric!=1||points[b].fabric!=1)return false;
            edges.Emplace(a,b);
            FPoint v=points[a];v.rest=(v.rest+points[b].rest)*.5f;points.Add(v);
        }
        frames.SetNum(total);
        for(auto& sample:frames){
            sample.joints.SetNum(groups);
            for(auto& key:sample.joints){
                auto& q=key.rotation;auto& p=key.origin;
                file<<p.X<<p.Y<<p.Z<<q.X<<q.Y<<q.Z<<q.W<<key.size;
                if(!q.IsNormalized()||p.ContainsNaN()||!(key.size>=0&&key.size<4))return false;
            }
            sample.cloth.SetNum(cloth);
            for(auto& p:sample.cloth){
                int16 x,y,z;file<<x<<y<<z;p=FVector3f(x,y,z)*(1.f/8192);
            }
        }
        if(file.IsError()||file.Tell()!=file.TotalSize())return false;
        scene=actor;
        // Low quality pins glints directly to the folded skirt. Skip the
        // duplicate closing seam and the underside of the tucked hem.
        for(int i=0;i<cloth;++i){
            if(points[i].fabric!=1||points[i].rest.Z>1.24f||points[i].rest.Z<.14f||
               i%145==144||((uint32(i)*2654435761u)>>26)>2)continue;
            const int j=n+extra+4*dust.Num();
            dust.Add(i);
            triangles.Append({j,j+1,j+2,j+2,j+3,j});
        }
        vertices.SetNum(n+extra+4*dust.Num());colors.SetNum(vertices.Num());local.SetNum(n+extra);
        dye.SetNum(n+extra);bones.SetNum(groups);
        clothXY.SetNumZeroed(vertices.Num());
        clothZMask.SetNumZeroed(vertices.Num());
        low.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Fleet/M_Tidelands.M_Tidelands")));
        if(!low.IsValid())return false;
        if(auto* parent=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Fleet/M_ReaperGalaxy.M_ReaperGalaxy")))
            galaxy.Reset(UMaterialInstanceDynamic::Create(parent,actor));
        if(!galaxy.IsValid())UE_LOG(LogTemp,Warning,TEXT("H7 galaxy unavailable, using vertex colours."));
        return true;
    }

    // Local coordinates prevent texture swimming. Independent evolving noise
    // fields replace Cycles' W input. One evaluation shared by all four seats.
    void Paint(float t){
        paintedAt=t;
        for(int i=0;i<points.Num();++i){
            const auto& v=points[i];
            FLinearColor c=v.dye.ReinterpretAsLinear();
            if(v.fabric==1||v.fabric==2){
                const float x=v.rest.X,y=v.rest.Y,z=v.rest.Z;
                const float slope=z+.58f*x*(2*FMath::SmoothStep(-.28f,.28f,y)-1)+.21f*y;
                auto noise=[](float a,float b,float d){
                    return .5f+.5f*FMath::PerlinNoise3D(FVector(a,b,d));
                };
                const float slow=noise(x*1.65f-t*.103f,y*1.65f+t*.17f,3+z*1.65f);
                const float eddy=noise(x*2.95f+t*.21f,y*2.95f+19,z*2.95f-t*.209f);
                const float band=slope+.62f*slow+.21f*eddy;
                const float u=.43f*x-.104f*t+.14f*eddy;
                const float wind=noise(u*3.18f,7+1.78f*y+.19f*t,band*3.18f);
                const float cloud=noise(u*8.4f,38+4.7f*y-.32f*t,band*8.4f);
                const float curl=noise(1.92f*x+.244f*t,64+4*y+.26f*t,4*slope+1.48f*eddy);
                const float ridge=FMath::Abs(wind-.56f+.13f*(cloud-.5f));
                const float gas=FMath::SmoothStep(.48f,.76f,wind)*FMath::SmoothStep(.22f,.59f,eddy);
                const float thread=(1-FMath::SmoothStep(0.f,.065f,ridge))*FMath::SmoothStep(.37f,.66f,cloud);
                const float far=FMath::SmoothStep(.54f,.76f,curl)*FMath::SmoothStep(.27f,.62f,slow);
                const float field=(.61f*gas+.32f*thread+.47f*far)*(v.fabric==1?.61f:.095f);
                c+=FLinearColor(.36f+.13f*cloud,.01f+.042f*cloud,.55f+.54f*cloud)*field;
            }
            dye[i]=c;
        }
    }
    static FKey Mix(const FKey& a,const FKey& b,float t){
        return {FMath::Lerp(a.origin,b.origin,t),FQuat4f::Slerp(a.rotation,b.rotation,t),FMath::Lerp(a.size,b.size,t)};
    }
    template<class Layers>
    bool Draw(const Layers& layers,const FMovingCast::FModel& model,FVector p,const FQuat& rot,float size,
              FLinearColor tint,FLinearColor bias,const FWindStage& stage,int quality){
        // FMovingCast::Begin receives the current menu quality even in camp.
        const bool pixel=quality>0&&galaxy.IsValid();
        const float t=stage.viewPrefs.reducedMotion?0.f:float(elapsed);
        UMaterialInterface* mat=low.Get();
        if(pixel){
            mat=galaxy.Get();
            const float glow=stage.viewPrefs.reducedFlash?.65f:1.f;
            if(materialTime!=t)galaxy->SetScalarParameterValue(TEXT("VeilSeconds"),t);
            if(activeQuality!=quality)galaxy->SetScalarParameterValue(TEXT("VeilOctaves"),quality==1?2.f:5.f);
            if(materialGlow!=glow)galaxy->SetScalarParameterValue(TEXT("VeilGlow"),glow);
            materialTime=t;materialGlow=glow;
        }else if(paintedAt!=t)Paint(t);
        activeQuality=pixel?quality:0;
        if(used==pool.Num()){
            auto* part=NewObject<UProceduralMeshComponent>(scene);
            part->SetMobility(EComponentMobility::Movable);
            part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            part->SetCanEverAffectNavigation(false);part->SetCastShadow(false);
            part->SetMaterial(0,mat);
            scene->AddInstanceComponent(part);part->RegisterComponent();pool.Add(part);
        }
        auto* mesh=pool[used++];
        if(mesh->GetMaterial(0)!=mat)mesh->SetMaterial(0,mat);
        bool first=true;
        for(const auto& a:layers){
            const int k=a.clip;
            if(k>=FMovingCast::Carnage||a.upper<=0)continue;
            // Cloth drifts in seconds, independently of distance and stride.
            const bool glide=k==FMovingCast::Walk||k==FMovingCast::Run;
            const float at=glide?FMath::Frac(t/3.2f)*(counts[k]-1):
                float((a.from-model.actions[k].data.GetData())/model.count)+a.t;
            const int lo=FMath::Min(counts[k]-2,int(at));
            const float blend=at-lo;
            const int index=start[k]+lo;
            const auto& from=frames[index];const auto& to=frames[index+1];
            for(int j=0;j<bones.Num();++j){
                const auto key=Mix(from.joints[j],to.joints[j],blend);
                bones[j]=first?key:Mix(bones[j],key,a.upper);
            }
            for(int j=0;j<from.cloth.Num();++j){
                const auto q=FMath::Lerp(from.cloth[j],to.cloth[j],blend);
                local[j]=first?q:FMath::Lerp(local[j],q,a.upper);
            }
            first=false;
        }
        // A linear cross-fade of sleeve positions follows a chord while
        // the rigid pole follows an arc. Restore the grip during interruptions.
        const auto& staff=bones.Last(1);
        constexpr float follow[]={.18f,.46f,.83f,1.f};
        for(int arm=0;arm<2;++arm){
            FVector3f cuff=FVector3f::ZeroVector;
            for(int j:sleeves[arm][3])cuff+=local[j]*.125f;
            const FVector3f socket(arm?.108f:-.108f,.015f,arm?.965f:1.53f);
            const auto delta=staff.origin+staff.rotation.RotateVector(socket)-cuff;
            for(int r=0;r<4;++r)for(int j:sleeves[arm][r])local[j]+=delta*follow[r];
        }
        const int count=points.Num()-edges.Num();
        for(int i=0;i<edges.Num();++i){
            const auto& e=edges[i];local[count+i]=(local[e.X]+local[e.Y])*.5f;
        }
        // Face the seven stars towards the actual camera around the moving hood.
        const auto face=rot.Inverse()*(stage.Camera-p*100).Rotation().Quaternion();
        auto axis=[](FVector3f v){return FVector(-v.Y,-v.X,v.Z);};
        const auto head=axis(bones.Last().origin);
        for(int i=0;i<points.Num();++i){
            const auto& point=points[i];
            if(point.joint==255)vertices[i]=axis(local[i]);
            else{
                const auto& key=bones[point.joint];
                const auto v=axis(key.origin+key.rotation.RotateVector(point.rest*key.size));
                vertices[i]=point.fabric==3?head+face.RotateVector(v):v;
            }
            // UV0 stays fixed for Low. UV1/2 follow the deformed cloth in
            // local metres, before world yaw, scale or floating translation.
            if(pixel){
                const auto& q=vertices[i];
                clothXY[i]=FVector2D(-q.Y,-q.X);
                clothZMask[i]=FVector2D(q.Z,point.fabric);
            }
            FLinearColor c=(pixel?point.dye.ReinterpretAsLinear():dye[i])*tint+bias;c.A=1;
            colors[i]=c.ToFColor(false);
        }
        for(int i=0;i<dust.Num();++i){
            const int j=points.Num()+4*i;
            if(pixel){
                // The fragment shader supplies stars. Keep topology stable
                // across live quality switches without drawing both sets.
                for(int h=0;h<4;++h){vertices[j+h]=FVector::ZeroVector;colors[j+h]=FColor::Black;}
                continue;
            }
            const auto centre=vertices[dust[i]];
            const auto normal=centre.GetSafeNormal2D();
            const auto at=centre+normal*.009;
            const float r=.008f+.004f*FMath::Sin(2.73f*t+i*41.f);
            const auto side=FVector::CrossProduct(normal,FVector::UpVector)*(.72*r);
            vertices[j]=at+side;vertices[j+1]=at+FVector::UpVector*r;
            vertices[j+2]=at-side;vertices[j+3]=at-FVector::UpVector*r;
            for(int h=0;h<4;++h)colors[j+h]=FColor(244,83,255);
        }
        mesh->SetWorldTransform(FTransform(rot,p*100,FVector(100*size)));
        if(!mesh->GetNumSections())mesh->CreateMeshSection(0,vertices,triangles,{}, {},clothXY,clothZMask,{},colors,{},false);
        else if(pixel)mesh->UpdateMeshSection(0,vertices,{}, {},clothXY,clothZMask,{},colors,{});
        else mesh->UpdateMeshSection(0,vertices,{}, {},colors,{});
        mesh->SetVisibility(true);
        return true;
    }
    void End(){
        for(int j=used;j<pool.Num();++j)pool[j]->SetVisibility(false);
        used=0;
    }
};
