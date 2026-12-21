// This file is compiled only in the editor. Keep all six skin channels
// independent of UV0. Never infer body parts from the triangle order.
constexpr const TCHAR* HeroParts[]={TEXT("body"),TEXT("left"),TEXT("right"),TEXT("sword"),TEXT("guard")};
bool IsHeroPart(const FString& name){
    for(const auto* prefix:HeroParts){
        if(name.Len()==FCString::Strlen(prefix)+1&&name.StartsWith(prefix)&&name[name.Len()-1]>='0'&&name[name.Len()-1]<='8')return true;
    }
    return false;
}
struct FHeroSource {
    int blade=-1,second=-1;
    TArray<FTransform3f> idle;
    bool load(const FString& code,int bones);
    bool pose(const uint8* face,FVector3f (&placed)[3])const{
        for(int j=0;j<3;++j){
            const auto* corner=face+8+40*j;
            FVector3f point;FMemory::Memcpy(&point,corner,12);
            placed[j]=FVector3f::ZeroVector;
            for(int k=0;k<4;++k){
                float weight;FMemory::Memcpy(&weight,corner+24+k*4,4);
                const int bone=corner[20+k];
                if(!idle.IsValidIndex(bone)||!FMath::IsFinite(weight))return false;
                placed[j]+=idle[bone].TransformPosition(point)*weight;
            }
        }
        return true;
    }
    float mask(int bone)const{return bone==blade||bone==second?1.f:0.f;}
};
bool FHeroSource::load(const FString& code,int bones){
    TArray<uint8> motion;
    const FString path=FPaths::ProjectContentDir()/TEXT("Motions")/(code+TEXT(".pose"));
    if(!FFileHelper::LoadFileToArray(motion,*path)||motion.Num()<20+bones*76||FMemory::Memcmp(motion.GetData(),"SKA1",4))return false;
    int32 n;FMemory::Memcpy(&n,motion.GetData()+4,4);
    // The bind pose is not the idle pose. In particular the two staves
    // extend below zero there and the Ranger holds her display arrow.
    const int at=20+bones*76;
    if(n!=bones||motion.Num()<at+32+40*n||FMemory::Memcmp(motion.GetData()+at,"idle",5))return false;
    for(int i=0;i<bones;++i){
        const auto* joint=motion.GetData()+20+i*76;
        int32 parent;FMemory::Memcpy(&parent,joint+48,4);
        if(parent>=i||parent< -1)return false;
        float f[10];FMemory::Memcpy(f,motion.GetData()+at+32+40*i,40);
        const FTransform3f local(FQuat4f(f[3],f[4],f[5],f[6]),FVector3f(f[0],f[1],f[2]),FVector3f(f[7],f[8],f[9]));
        if(!local.IsValid())return false;
        idle.Add(parent<0?local:local*idle[parent]);
        if(!FMemory::Memcmp(joint,"weapon.R",9))blade=i;
        if(code==TEXT("hero5")&&!FMemory::Memcmp(joint,"weapon.L",9))second=i;
    }
    return blade>=0&&(code!=TEXT("hero5")||second>=0);
}
// For a new chapter only ever bake the explicit changed list. The historical
// 49 actor pass keeps its own source directory and exact coverage threshold.
bool SelectArcSources(const TArray<FString>& requested,TArray<FString>& files){
    if(requested.IsEmpty())return false;
    for(const auto& key:requested){
        if(key.Len()<6||key.Len()>24||!key.StartsWith(TEXT("arc"),ESearchCase::CaseSensitive))return false;
        for(int i=3;i<key.Len();++i)if(!FChar::IsAlnum(key[i]))return false;
        const FString path=key+TEXT(".tri");
        if(files.Contains(path))return false;
        files.Add(path);
    }
    return true;
}
bool FixedArc(const FString& code){return code.StartsWith(TEXT("arcF"))||code.StartsWith(TEXT("arcD"));}
bool BakeMotion(bool heroesOnly=false,UMaterial* original=nullptr,const TArray<FString>* arc=nullptr){
    // Share the glaze with the bestiary. A hero-only pass never rewrites it.
    if(!original)original=LoadObject<UMaterial>(nullptr,TEXT("/Game/Fleet/M_Enamel.M_Enamel"));
    if(!original)return false;
    const FString art=(arc?sillage::workshop::root():FPaths::ProjectDir())/TEXT("Art");
    TArray<uint8> bytes;
    UMaterial* mat=nullptr;
    if(heroesOnly||arc)mat=LoadObject<UMaterial>(nullptr,TEXT("/Game/Fleet/M_Motion.M_Motion"));
    else{
        if(!FFileHelper::LoadFileToArray(bytes,*(art/TEXT("MotionPaint.bgra")))||bytes.Num()!=512*512*4)return false;
        auto* paint=Asset<UTexture2D>(TEXT("T_MotionPaint"));
        paint->Source.Init(512,512,1,1,TSF_BGRA8,bytes.GetData());
        paint->SRGB=false;paint->AddressX=TA_Clamp;paint->AddressY=TA_Clamp;
        paint->NeverStream=true;
        paint->PostEditChange();
        if(!Store(paint))return false;
        mat=Enamel(false,paint,TEXT("M_Motion"));
    }
    if(!mat)return false;
    const FString folder=art/(arc?TEXT("Phase6/Rigs"):TEXT("Rigs"));
    TArray<FString> files;
    if(arc){if(!SelectArcSources(*arc,files))return false;}
    else if(heroesOnly){
        int32 mask=511;
        FParse::Value(FCommandLine::Get(),TEXT("HeroMask="),mask);
        if(mask<=0||mask>511)return false;
        for(int i=0;i<9;++i)if(mask&(1<<i))files.Add(FString::Printf(TEXT("hero%d.tri"),i));
    }else IFileManager::Get().FindFiles(files,*(folder/TEXT("*.tri")),true,false);
    files.Sort();
    for(const FString& file:files){
        if(!FFileHelper::LoadFileToArray(bytes,*(folder/file))||bytes.Num()<12||FMemory::Memcmp(bytes.GetData(),"SKM1",4))return false;
        int32 bones,n;
        FMemory::Memcpy(&bones,bytes.GetData()+4,4);
        FMemory::Memcpy(&n,bytes.GetData()+8,4);
        if(bones<1||bones>64||n<1||n>200000||bytes.Num()!=12+128*n)return false;
        FHeroSource body;
        const FString code=FPaths::GetBaseFilename(file);
        const bool hero=code.StartsWith(TEXT("hero"));
        TArray<uint8> pieces;
        if(hero){
            if(code.Len()!=5||code[4]<'0'||code[4]>'8'||!body.load(code,bones))return false;
            if(!FFileHelper::LoadFileToArray(pieces,*(folder/(code+TEXT(".parts"))))||pieces.Num()!=n)return false;
        }
        TArray<Face> faces;faces.SetNum(n);
        TArray<FMotionUV> uv;uv.SetNum(3*n);
        for(int i=0;i<n;++i){
            const uint8* p=bytes.GetData()+12+128*i;
            faces[i].srgb=FColor(p[0],p[1],p[2],255);
            FMemory::Memcpy(&faces[i].glow,p+4,4);
            p+=8;
            for(int j=0;j<3;++j,p+=40){
                float v[5],w[4];
                FMemory::Memcpy(v,p,20);FMemory::Memcpy(w,p+24,16);
                faces[i].p[j]=FVector3f(v[0],v[1],v[2]);
                if(faces[i].p[j].ContainsNaN()||!FMath::IsNearlyEqual(w[0]+w[1]+w[2]+w[3],1.f,.0001f))return false;
                for(int k=0;k<4;++k)if(p[20+k]>=bones||w[k]<0)return false;
                uv[3*i+j]={{FVector2f(v[3],v[4]),FVector2f(p[20],p[21]),FVector2f(p[22],p[23]),
                    FVector2f(w[0],w[1]),FVector2f(w[2],w[3]),FVector2f(v[0],v[1]),FVector2f(v[2],body.mask(p[20]))}};
            }
        }
        if(hero){
            // The emergency renderer still uses five rigid pieces. Their
            // actual triangles now come from the same authored body.
            TArray<Face> split[UE_ARRAY_COUNT(HeroParts)];
            for(int j=0;j<n;++j){
                if(pieces[j]>=UE_ARRAY_COUNT(HeroParts))return false;
                auto& idle=split[pieces[j]].Add_GetRef(faces[j]);
                if(!body.pose(bytes.GetData()+12+j*128,idle.p))return false;
            }
            for(int part=0;part<int(UE_ARRAY_COUNT(HeroParts));++part){
                if(!split[part].Num()||!Bake(FString(HeroParts[part])+code.Right(1),split[part],original))return false;
            }
        }
        if(!Bake(TEXT("P_")+code,faces,arc&&FixedArc(code)?original:mat,uv.GetData()))return false;
    }
    return !files.IsEmpty();
}

// A fresh commandlet reloads serialized assets, with no geometry creation.
// Compare every UV, joint and weight against the corresponding Blender corner.
bool CheckMotion(const TArray<FString>* arc=nullptr){
    const FString folder=(arc?sillage::workshop::root():FPaths::ProjectDir())/(arc?TEXT("Art/Phase6/Rigs"):TEXT("Art/Rigs"));
    TArray<FString> files;
    if(arc){if(!SelectArcSources(*arc,files))return false;}
    else IFileManager::Get().FindFiles(files,*(folder/TEXT("*.tri")),true,false);
    auto* enamel=LoadObject<UMaterial>(nullptr,TEXT("/Game/Fleet/M_Enamel.M_Enamel"));
    if(arc&&!enamel)return false;
    files.Sort();
    auto* mat=LoadObject<UMaterial>(nullptr,TEXT("/Game/Fleet/M_Motion.M_Motion"));
    auto* glaze=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Fleet/T_MotionPaint.T_MotionPaint"));
    if(!mat||!glaze||glaze->SRGB||glaze->Source.GetSizeX()!=512||glaze->Source.GetSizeY()!=512)return false;
    for(const auto& file:files){
        const FString name=TEXT("P_")+FPaths::GetBaseFilename(file);
        auto* mesh=LoadObject<UStaticMesh>(nullptr,*(sillage::workshop::fleet(name)+name+TEXT(".")+name));
        if(!mesh||mesh->GetMaterial(0)!=(arc&&FixedArc(file)?enamel:mat)||!mesh->GetSourceModel(0).BuildSettings.bUseFullPrecisionUVs)return false;
        auto* data=mesh->GetMeshDescription(0);
        if(!data)return false;
        FStaticMeshConstAttributes attrs(*data);
        const auto uv=attrs.GetVertexInstanceUVs();
        if(uv.GetNumChannels()!=7)return false;
        TArray<uint8> bytes;
        if(!FFileHelper::LoadFileToArray(bytes,*(folder/file))||bytes.Num()<12||(bytes.Num()-12)%128)return false;
        const FString code=FPaths::GetBaseFilename(file);
        const bool hero=code.StartsWith(TEXT("hero"));
        FHeroSource body;
        int32 joints;FMemory::Memcpy(&joints,bytes.GetData()+4,4);
        if(joints<1||joints>64)return false;
        TArray<uint8> pieces;
        const FMeshDescription* legacy[5]{};
        int next[5]{};
        if(hero){
            if(!body.load(code,joints))return false;
            if(!FFileHelper::LoadFileToArray(pieces,*(folder/(code+TEXT(".parts"))))||
                pieces.Num()!=(bytes.Num()-12)/128)return false;
            for(int k=0;k<5;++k){
                const FString part=FString(HeroParts[k])+code.Right(1);
                auto* cut=LoadObject<UStaticMesh>(nullptr,*(TEXT("/Game/Fleet/")+part+TEXT(".")+part));
                if(!cut||!(legacy[k]=cut->GetMeshDescription(0)))return false;
            }
        }
        const auto positions=attrs.GetVertexPositions();
        const auto colors=attrs.GetVertexInstanceColors();
        int index=0;
        float peak=0;
        for(int i=12;i<bytes.Num();i+=128){
            FVector3f pos[3];
            for(int j=0;j<3;++j)FMemory::Memcpy(&pos[j],bytes.GetData()+i+8+j*40,12);
            const auto* facet=bytes.GetData()+i;
            float glow;FMemory::Memcpy(&glow,facet+4,4);
            const auto rgb=FLinearColor::FromSRGBColor(FColor(facet[0],facet[1],facet[2],255));
            auto shade=[&](FVector3f n){
                const float light=.72f+.52f*FVector3f::DotProduct(n,FVector3f(.4f,-.48f,.78f))+.08f*n.Z+glow;
                return FVector4f(rgb.R,rgb.G,rgb.B,FMath::Clamp(light/6.f,.02f,1.f));
            };
            if(hero){
                const int part=pieces[(i-12)/128];
                FVector3f placed[3];
                if(part>=5||!body.pose(facet,placed))return false;
                const auto normal=FVector3f::CrossProduct(placed[1]-placed[0],placed[2]-placed[0]).GetSafeNormal(1.e-15f);
                if(!normal.IsNearlyZero()){
                    const auto* cut=legacy[part];
                    const FStaticMeshConstAttributes detail(*cut);
                    for(int j=0;j<3;++j){
                        const FVertexInstanceID id(next[part]++);
                        if(!cut->VertexInstances().IsValid(id)||
                           !detail.GetVertexPositions()[cut->GetVertexInstanceVertex(id)].Equals(placed[j]*100,.0001f)||
                           !detail.GetVertexInstanceColors()[id].Equals(shade(normal),.00001f))return false;
                    }
                }
            }
            const auto normal=FVector3f::CrossProduct(pos[1]-pos[0],pos[2]-pos[0]).GetSafeNormal(1.e-15f);
            if(normal.IsNearlyZero())continue;
            const auto color=shade(normal);
            for(int j=0;j<3;++j){
                const auto* p=bytes.GetData()+i+8+40*j;
                float v[5],w[4];
                FMemory::Memcpy(v,p,20);FMemory::Memcpy(w,p+24,16);
                const FVertexInstanceID vi(index++);
                if(!data->VertexInstances().IsValid(vi))return false;
                if(hero||arc){
                    if(!positions[data->GetVertexInstanceVertex(vi)].Equals(pos[j]*100,.0001f)||
                       !colors[vi].Equals(color,.00001f))return false;
                }
                const FVector2f cmp[]={{v[3],v[4]},{float(p[20]),float(p[21])},{float(p[22]),float(p[23])},
                    {w[0],w[1]},{w[2],w[3]},{v[0],v[1]},{v[2],body.mask(p[20])}};
                for(int channel=0;channel<7;++channel)
                    peak=FMath::Max(peak,(uv.Get(vi,channel)-cmp[channel]).Size());
            }
        }
        if(hero){
            for(int k=0;k<5;++k)if(!next[k]||next[k]!=legacy[k]->VertexInstances().Num())return false;
            UE_LOG(LogTemp,Display,TEXT("HeroCheck %s pieces=5 positions colors masks ok"),*name);
        }
        UE_LOG(LogTemp,Display,TEXT("MotionCheck %s corners=%d uvChannels=7 maxError=%.9f"),*name,index,peak);
        if(peak>.000001f||index!=data->VertexInstances().Num())return false;
    }
    return files.Num()==(arc?arc->Num():49);
}
