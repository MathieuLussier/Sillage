// This file is compiled only in the editor. Keep all six skin channels
// independent of UV0. Never infer body parts from the triangle order.
bool BakeMotion(){
    const FString art=FPaths::ProjectDir()/TEXT("Art");
    TArray<uint8> bytes;
    if(!FFileHelper::LoadFileToArray(bytes,*(art/TEXT("MotionPaint.bgra")))||bytes.Num()!=512*512*4)return false;
    auto* paint=Asset<UTexture2D>(TEXT("T_MotionPaint"));
    paint->Source.Init(512,512,1,1,TSF_BGRA8,bytes.GetData());
    paint->SRGB=false;paint->AddressX=TA_Clamp;paint->AddressY=TA_Clamp;
    paint->NeverStream=true;
    paint->PostEditChange();
    if(!Store(paint))return false;
    auto* mat=Enamel(false,paint,TEXT("M_Motion"));
    if(!mat)return false;
    const FString folder=art/TEXT("Rigs");
    TArray<FString> files;
    IFileManager::Get().FindFiles(files,*(folder/TEXT("*.tri")),true,false);
    files.Sort();
    for(const FString& file:files){
        if(!FFileHelper::LoadFileToArray(bytes,*(folder/file))||bytes.Num()<12||FMemory::Memcmp(bytes.GetData(),"SKM1",4))return false;
        int32 bones,n;
        FMemory::Memcpy(&bones,bytes.GetData()+4,4);
        FMemory::Memcpy(&n,bytes.GetData()+8,4);
        if(bones<1||bones>64||n<1||n>200000||bytes.Num()!=12+128*n)return false;
        int blade=-1;
        if(file.StartsWith(TEXT("hero"))){
            TArray<uint8> motion;
            const auto clips=FPaths::ProjectContentDir()/TEXT("Motions")/FPaths::GetBaseFilename(file);
            if(!FFileHelper::LoadFileToArray(motion,*(clips+TEXT(".pose")))||motion.Num()<20+bones*76)return false;
            for(int i=0;i<bones;++i)
                if(!FMemory::Memcmp(motion.GetData()+20+i*76,"weapon.R",9))blade=i;
            if(blade<0)return false;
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
                    FVector2f(w[0],w[1]),FVector2f(w[2],w[3]),FVector2f(v[0],v[1]),FVector2f(v[2],p[20]==blade?1.f:0.f)}};
            }
        }
        if(!Bake(TEXT("P_")+FPaths::GetBaseFilename(file),faces,mat,uv.GetData()))return false;
    }
    return !files.IsEmpty();
}

// A fresh commandlet reloads serialized assets, with no geometry creation.
// Compare every UV, joint and weight against the corresponding Blender corner.
bool CheckMotion(){
    const FString folder=FPaths::ProjectDir()/TEXT("Art/Rigs");
    TArray<FString> files;
    IFileManager::Get().FindFiles(files,*(folder/TEXT("*.tri")),true,false);
    files.Sort();
    auto* mat=LoadObject<UMaterial>(nullptr,TEXT("/Game/Fleet/M_Motion.M_Motion"));
    auto* glaze=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Fleet/T_MotionPaint.T_MotionPaint"));
    if(!mat||!glaze||glaze->SRGB||glaze->Source.GetSizeX()!=512||glaze->Source.GetSizeY()!=512)return false;
    for(const auto& file:files){
        const FString name=TEXT("P_")+FPaths::GetBaseFilename(file);
        auto* mesh=LoadObject<UStaticMesh>(nullptr,*(TEXT("/Game/Fleet/")+name+TEXT(".")+name));
        if(!mesh||mesh->GetMaterial(0)!=mat||!mesh->GetSourceModel(0).BuildSettings.bUseFullPrecisionUVs)return false;
        auto* data=mesh->GetMeshDescription(0);
        if(!data)return false;
        FStaticMeshConstAttributes attrs(*data);
        const auto uv=attrs.GetVertexInstanceUVs();
        if(uv.GetNumChannels()!=7)return false;
        TArray<uint8> bytes;
        if(!FFileHelper::LoadFileToArray(bytes,*(folder/file))||bytes.Num()<12||(bytes.Num()-12)%128)return false;
        int index=0;
        float peak=0;
        for(int i=12;i<bytes.Num();i+=128){
            FVector3f pos[3];
            for(int j=0;j<3;++j)FMemory::Memcpy(&pos[j],bytes.GetData()+i+8+j*40,12);
            if(FVector3f::CrossProduct(pos[1]-pos[0],pos[2]-pos[0]).GetSafeNormal(1.e-15f).IsNearlyZero())continue;
            for(int j=0;j<3;++j){
                const auto* p=bytes.GetData()+i+8+40*j;
                float v[5],w[4];
                FMemory::Memcpy(v,p,20);FMemory::Memcpy(w,p+24,16);
                const FVertexInstanceID vi(index++);
                if(!data->VertexInstances().IsValid(vi))return false;
                const FVector2f cmp[]={{v[3],v[4]},{float(p[20]),float(p[21])},{float(p[22]),float(p[23])},
                    {w[0],w[1]},{w[2],w[3]},{v[0],v[1]},{v[2],uv.Get(vi,6).Y}};
                for(int channel=0;channel<7;++channel)
                    peak=FMath::Max(peak,(uv.Get(vi,channel)-cmp[channel]).Size());
            }
        }
        UE_LOG(LogTemp,Display,TEXT("MotionCheck %s corners=%d uvChannels=7 maxError=%.9f"),*name,index,peak);
        if(peak>.000001f||index!=data->VertexInstances().Num())return false;
    }
    return files.Num()==49;
}
