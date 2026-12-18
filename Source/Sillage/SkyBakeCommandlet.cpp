#include "SkyBakeCommandlet.h"
#include "MarchRig.h"
#include "Misc/CommandLine.h"
#if WITH_EDITOR
#include "Materials/Material.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionPerInstanceCustomData.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionVertexInterpolator.h"
#include "MaterialEditingLibrary.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "Engine/StaticMesh.h"
#include "UObject/SavePackage.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/PackageName.h"

namespace
{
template<typename T> T* Asset(const FString& Name)
{
    UPackage* P=CreatePackage(*(TEXT("/Game/Fleet/")+Name));
    P->FullyLoad();
    T* Obj=NewObject<T>(P,FName(*Name),RF_Public|RF_Standalone);
    FAssetRegistryModule::AssetCreated(Obj);
    return Obj;
}
bool Store(UObject* Obj)
{
    UPackage* P=Obj->GetOutermost();
    P->MarkPackageDirty();
    const FString Path=FPackageName::LongPackageNameToFilename(P->GetName(),FPackageName::GetAssetPackageExtension());
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    Args.SaveFlags=SAVE_NoError;
    bool ok=UPackage::SavePackage(P,Obj,*Path,Args);
    if(!ok) UE_LOG(LogTemp,Error,TEXT("Save failed %s"),*Path);
    return ok;
}
UMaterial* Enamel(bool luminous=false)
{
    UMaterial* M=Asset<UMaterial>(luminous?TEXT("M_Glimmer"):TEXT("M_Enamel"));
    if(luminous)M->BlendMode=BLEND_Additive;
    M->SetShadingModel(MSM_Unlit);
    M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes,true);
    M->TwoSided=true;
    auto node=[M]<typename T>(int x,int y)->T* {
        return CastChecked<T>(UMaterialEditingLibrary::CreateMaterialExpression(M,T::StaticClass(),x,y));
    };
    auto* base=node.operator()<UMaterialExpressionVertexColor>(-1320,-210);
    auto* light=node.operator()<UMaterialExpressionMultiply>(-1100,-20);
    light->A.Connect(4,base);
    light->ConstB=6;
    auto* enamel=node.operator()<UMaterialExpressionMultiply>(-920,-210);
    enamel->A.Connect(0,base);
    enamel->B.Connect(0,light);
    auto* tint=node.operator()<UMaterialExpressionPerInstanceCustomData3Vector>(-930,170);
    tint->ConstDefaultValue=FLinearColor::White;
    tint->DataIndex=0;
    auto* mul=node.operator()<UMaterialExpressionMultiply>(-680,-70);
    mul->A.Connect(0,enamel);
    mul->B.Connect(0,tint);
    auto* plus=node.operator()<UMaterialExpressionPerInstanceCustomData3Vector>(-710,360);
    plus->DataIndex=3;
    plus->ConstDefaultValue=FLinearColor::Black;
    auto* add=node.operator()<UMaterialExpressionAdd>(-480,20);
    add->A.Connect(0,mul);
    add->B.Connect(0,plus);
    auto* v=node.operator()<UMaterialExpressionVertexInterpolator>(-240,20);
    v->Input.Connect(0,add);
    UMaterialEditingLibrary::ConnectMaterialProperty(v,TEXT(""),MP_EmissiveColor);
    M->PostEditChange();
    return Store(M)? M:nullptr;
}
struct Face
{
    FVector3f p[3];
    FColor srgb;
    float glow;
};
bool Bake(const FString& name, const TArray<Face>& faces,UMaterial* mat)
{
    UStaticMesh* mesh=Asset<UStaticMesh>(name);
    mesh->GetStaticMaterials().Add(FStaticMaterial(mat,TEXT("Silk"),TEXT("Silk")));
    auto& src=mesh->AddSourceModel();
    src.BuildSettings.bRecomputeNormals=false;
    src.BuildSettings.bRecomputeTangents=false;
    src.BuildSettings.bGenerateLightmapUVs=false;
    src.BuildSettings.bRemoveDegenerates=true;
    FMeshDescription* data=mesh->CreateMeshDescription(0);
    FStaticMeshAttributes attrs(*data);
    attrs.Register();
    FPolygonGroupID group=data->CreatePolygonGroup();
    attrs.GetPolygonGroupMaterialSlotNames()[group]=TEXT("Silk");
    auto pos=attrs.GetVertexPositions();
    auto normals=attrs.GetVertexInstanceNormals();
    auto colors=attrs.GetVertexInstanceColors();
    auto uv=attrs.GetVertexInstanceUVs();
    uv.SetNumChannels(1);
    auto tangent=attrs.GetVertexInstanceTangents();
    auto sign=attrs.GetVertexInstanceBinormalSigns();
    for (const Face& f:faces)
    {
        const FVector3f n=FVector3f::CrossProduct(f.p[1]-f.p[0],f.p[2]-f.p[0]).GetSafeNormal(1.e-15f);
        if(n.IsNearlyZero()) continue;
        FVector3f a,b;
        n.FindBestAxisVectors(a,b);
        const float sun=FVector3f::DotProduct(n,FVector3f(.4f,-.48f,.78f));
        const float value=(name.StartsWith(TEXT("fx"))?1.f:(.72f+.52f*sun+.08f*n.Z))+f.glow;
        const FLinearColor rgb=FLinearColor::FromSRGBColor(f.srgb);
        FVertexInstanceID ids[3];
        for(int j=0;j<3;++j)
        {
            auto id=data->CreateVertex();
            pos[id]=f.p[j]*100;
            auto vi=data->CreateVertexInstance(id);
            ids[(3-j)%3]=vi;
            normals[vi]=n;
            colors[vi]=FVector4f(rgb.R,rgb.G,rgb.B,FMath::Clamp(value/6.f,.02f,1.f));
            if(name==TEXT("fxGlimmer")){
                const float fall=FMath::Clamp(1.f-f.p[j].Size(),0.f,1.f);
                colors[vi]=FVector4f(1,1,1,fall*fall*fall/6.f);
            }
            tangent[vi]=a;
            sign[vi]=1;
            uv.Set(vi,0,FVector2f(j==1,j==2));
        }
        data->CreateTriangle(group,MakeArrayView(ids));
    }
    mesh->CommitMeshDescription(0);
    mesh->Build(true);
    UE_LOG(LogTemp,Display,TEXT("Silk %s : %d faces"),*name,faces.Num());
    return Store(mesh);
}
}
#endif

USkyBakeCommandlet::USkyBakeCommandlet()
{
    IsClient=false;
    IsServer=false;
    IsEditor=true;
    LogToConsole=true;
}
int32 USkyBakeCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
    const bool fenOnly=FParse::Param(FCommandLine::Get(),TEXT("FenOnly"));
    const bool watchOnly=FParse::Param(FCommandLine::Get(),TEXT("WatchOnly"));
    const bool rigOnly=FParse::Param(FCommandLine::Get(),TEXT("MarchRigOnly"));
    const bool campOnly=FParse::Param(FCommandLine::Get(),TEXT("HavenOnly"));
    const bool vaultOnly=FParse::Param(FCommandLine::Get(),TEXT("VaultOnly"));
    auto* M=(fenOnly||campOnly||vaultOnly||rigOnly||watchOnly)?LoadObject<UMaterial>(nullptr,TEXT("/Game/Fleet/M_Enamel.M_Enamel")):Enamel();
    if(!M) return 1;
    const bool fen=fenOnly||!(watchOnly||rigOnly||vaultOnly||campOnly);
    UMaterial* mist=fen?Enamel(true):nullptr;
    if(fen&&!mist)return 1;
    TArray<Face> faces;
    FString name;
    int rigCount=0;
    auto storePart=[&](){
        if(!rigOnly&&!Bake(name,faces,name==TEXT("fxGlimmer")?mist:M))return false;
        if(!name.StartsWith(TEXT("foe")))return true;
        const int rig=MarchRig::index(FCString::Atoi(*name.Mid(3)));
        if(rig<0)return true;
        const auto& spec=MarchRig::rigs[rig];
        if(faces.Num()!=spec.faces)return false;
        TArray<Face> parts[3];
        for(int j=0;j<faces.Num();++j)parts[spec.limb(j)].Add(faces[j]);
        for(int j=0;j<3;++j){
            float floor=100.f;
            for(const auto& face:parts[j])for(auto vertex:face.p)floor=FMath::Min(floor,vertex.Z);
            if((j==0)==(floor<.001f))return false;
            if(!Bake(FString::Printf(TEXT("Stride%d_%d"),spec.foe,j),parts[j],M))return false;
        }
        ++rigCount;
        return true;
    };
    for(auto file:{TEXT("Art/Fleet.txt"),TEXT("Art/Effects.txt"),TEXT("Art/Realm.txt"),TEXT("Art/Haven.txt"),TEXT("Art/Vault.txt"),TEXT("Art/Watch.txt"),TEXT("Art/Fen.txt")})
    {
        if(fenOnly&&FString(file)!=TEXT("Art/Fen.txt"))continue;
        if(watchOnly&&FString(file)!=TEXT("Art/Watch.txt"))continue;
        if(rigOnly&&FString(file)!=TEXT("Art/Fleet.txt"))continue;
        if(vaultOnly&&FString(file)!=TEXT("Art/Vault.txt"))continue;
        if(campOnly&&FString(file)!=TEXT("Art/Haven.txt"))continue;
        TArray<FString> lines;
        if(!FFileHelper::LoadFileToStringArray(lines,*(FPaths::ProjectDir()/file))) return 2;
        for(const auto& line:lines)
        {
            if (line.StartsWith(TEXT("mesh ")))
            {
                if(faces.Num() && !storePart()) return 3;
                name=line.Mid(5).TrimStartAndEnd();
                faces.Reset();
            }
            else if(!line.IsEmpty())
            {
                TArray<FString> cols;
                if(line.ParseIntoArrayWS(cols)!=13) return 4;
                auto& f=faces.AddDefaulted_GetRef();
                for(int i=0;i<9;++i) f.p[i/3][i%3]=FCString::Atof(*cols[i]);
                f.srgb=FColor(FCString::Atoi(*cols[9]),FCString::Atoi(*cols[10]),FCString::Atoi(*cols[11]));
                f.glow=FCString::Atof(*cols[12]);
            }
        }
    }
    if(!faces.Num()||!storePart())return 5;
    return fenOnly||campOnly||vaultOnly||watchOnly||rigCount==MarchRig::Count?0:6;
#else
    return 1;
#endif
}

