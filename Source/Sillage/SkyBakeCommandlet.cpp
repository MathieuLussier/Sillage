#include "SkyBakeCommandlet.h"
#include "MarchRig.h"
#include "Misc/CommandLine.h"
#if WITH_EDITOR
#include "ImageUtils.h"
#include "ChapterWorkshop.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionTextureObjectParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Engine/Texture2D.h"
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
    UPackage* P=CreatePackage(*(sillage::workshop::fleet(Name)+Name));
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
UMaterial* Enamel(bool luminous=false,UTexture2D* veil=nullptr,FString variant={})
{
    UMaterial* M=Asset<UMaterial>(veil?variant:(luminous?TEXT("M_Glimmer"):TEXT("M_Enamel")));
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
    UMaterialExpression* colour=v;
    if(veil){
        auto* sample=node.operator()<UMaterialExpressionTextureSample>(-210,270);
        sample->Texture=veil;
        sample->SamplerType=veil->SRGB?SAMPLERTYPE_Color:SAMPLERTYPE_LinearColor;
        auto* mix=node.operator()<UMaterialExpressionMultiply>(40,80);
        mix->A.Connect(0,v);
        mix->B.Connect(0,sample);
        colour=mix;
    }
    if(variant==TEXT("M_Motion")){
        // UV6.y marks the named weapon group, independent of polygon order.
        auto* gear=node.operator()<UMaterialExpressionTextureCoordinate>(-1120,570);
        gear->CoordinateIndex=6;
        auto* mask=node.operator()<UMaterialExpressionComponentMask>(-935,570);
        mask->Input.Connect(0,gear);mask->G=true;mask->R=mask->B=mask->A=false;
        auto* metal=node.operator()<UMaterialExpressionPerInstanceCustomData3Vector>(-730,430);
        metal->DataIndex=7;metal->ConstDefaultValue=FLinearColor::Black;
        auto* dye=node.operator()<UMaterialExpressionLinearInterpolate>(-510,390);
        dye->A.Connect(0,plus);dye->B.Connect(0,metal);dye->Alpha.Connect(0,mask);
        add->B.Connect(0,dye);
        auto* glaze=node.operator()<UMaterialExpressionMultiply>(250,50);
        glaze->A.Connect(0,colour);glaze->ConstB=2;
        colour=glaze;
        auto* offset=node.operator()<UMaterialExpressionCustom>(-150,850);
        offset->OutputType=CMOT_Float3;
        offset->Description=TEXT("Skin in metres, displace in world centimetres");
        offset->Inputs.Reset();
        auto input=[offset](const TCHAR* name,UMaterialExpression* expr){
            auto& arg=offset->Inputs.AddDefaulted_GetRef();
            arg.InputName=FName(name);arg.Input.Connect(0,expr);
        };
        auto* rows=node.operator()<UMaterialExpressionTextureObjectParameter>(-650,520);
        rows->ParameterName=TEXT("BoneRows");rows->Texture=veil;
        rows->SamplerType=SAMPLERTYPE_LinearColor;
        input(TEXT("BonesTex"),rows);
        auto* index=node.operator()<UMaterialExpressionPerInstanceCustomData>(-650,780);
        index->DataIndex=6;
        input(TEXT("PaletteIndex"),index);
        const TCHAR* names[]={TEXT("J01"),TEXT("J23"),TEXT("W01"),TEXT("W23"),TEXT("PXY"),TEXT("PZ")};
        int channel=0;
        for(auto name:names){
            auto* uv=node.operator()<UMaterialExpressionTextureCoordinate>(-650,960+channel*170);
            uv->CoordinateIndex=++channel;
            input(name,uv);
        }
        offset->Code=TEXT(
            "float4 p=float4(PXY,PZ.x,1.0),j=float4(J01,J23),w=float4(W01,W23);\n"
            "float3 delta=0;\n"
            "[unroll] for(int i=0;i<4;i++) if(w[i]>0.000001){\n"
            " int3 at=int3(int(j[i])*3,int(PaletteIndex+0.5),0);\n"
            " delta+=w[i]*float3(dot(p,BonesTex.Load(at)),dot(p,BonesTex.Load(at+int3(1,0,0))),dot(p,BonesTex.Load(at+int3(2,0,0))));\n"
            "}\nreturn delta;\n");
        UMaterialEditingLibrary::ConnectMaterialProperty(offset,TEXT(""),MP_WorldPositionOffset);
    }
    UMaterialEditingLibrary::ConnectMaterialProperty(colour,TEXT(""),MP_EmissiveColor);
    M->PostEditChange();
    return Store(M)? M:nullptr;
}
struct Face
{
    FVector3f p[3];
    FColor srgb;
    float glow;
};
bool ReadFacet(const FString& line,TArray<Face>& faces)
{
    TArray<FString> cols;
    if(line.ParseIntoArrayWS(cols)!=13)return false;
    auto& f=faces.AddDefaulted_GetRef();
    for(int i=0;i<9;++i)f.p[i/3][i%3]=FCString::Atof(*cols[i]);
    f.srgb=FColor(FCString::Atoi(*cols[9]),FCString::Atoi(*cols[10]),FCString::Atoi(*cols[11]));
    f.glow=FCString::Atof(*cols[12]);
    return true;
}
struct FMotionUV { FVector2f uv[7]; };
bool Bake(const FString& name, const TArray<Face>& faces,UMaterial* mat,const FMotionUV* skin=nullptr)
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
    const bool amber=name==TEXT("fxRawAmber");
    uv.SetNumChannels(skin?7:amber?2:1);
    if(amber){
        // WPO rotates a centred crystal in world space and lifts it by up to 8 cm.
        mesh->SetPositiveBoundsExtension(FVector(58,58,22));
        mesh->SetNegativeBoundsExtension(FVector(58,58,22));
    }
    if(skin){
        src.BuildSettings.bUseFullPrecisionUVs=true;
        mesh->SetPositiveBoundsExtension(FVector(160));
        mesh->SetNegativeBoundsExtension(FVector(160));
    }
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
            if(name==TEXT("fxGlimmer")||name==TEXT("fxEmberPool")){
                const float fall=FMath::Clamp(1.f-f.p[j].Size(),0.f,1.f);
                colors[vi]=FVector4f(1,1,1,fall*fall*fall/6.f);
            }
            tangent[vi]=a;
            sign[vi]=1;
            if(amber){
                uv.Set(vi,0,FVector2f(f.p[j].X,f.p[j].Y));
                uv.Set(vi,1,FVector2f(f.p[j].Z,0));
            }else if(name==TEXT("fxSanctuary")){
                uv.Set(vi,0,FVector2f(.5f+f.p[j].Y,.5f-f.p[j].Z));
            }else if(skin){
                const auto& entry=skin[3*(&f-faces.GetData())+j];
                for(int k=0;k<7;++k)uv.Set(vi,k,entry.uv[k]);
            }else uv.Set(vi,0,name.StartsWith(TEXT("fxVeil"))?FVector2f(.5f+.5f*f.p[j].X,.5f+.5f*f.p[j].Y):FVector2f(j==1,j==2));
        }
        data->CreateTriangle(group,MakeArrayView(ids));
    }
    mesh->CommitMeshDescription(0);
    mesh->Build(true);
    UE_LOG(LogTemp,Display,TEXT("Silk %s : %d faces"),*name,faces.Num());
    return Store(mesh);
}
// A physical background behind the live rig, using the approved portrait framing.
bool BakeSanctuary(){
    FImage image;
    if(!FImageUtils::LoadImage(*(FPaths::ProjectDir()/TEXT("docs/art/alpha20/R2/Sanctuaire.png")),image))return false;
    image.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    auto* backdrop=Asset<UTexture2D>(TEXT("T_Sanctuary"));
    backdrop->Source.Init(image.SizeX,image.SizeY,1,1,TSF_BGRA8,image.RawData.GetData());
    backdrop->SRGB=true;
    backdrop->AddressX=TA_Clamp;backdrop->AddressY=TA_Clamp;
    backdrop->NeverStream=true;
    backdrop->PostEditChange();
    if(!Store(backdrop))return false;
    auto* mat=Enamel(false,backdrop,TEXT("M_Sanctuary"));
    const FVector3f a(0,-.5,.5),b(0,.5,.5),c(0,.5,-.5),d(0,-.5,-.5);
    return mat&&Bake(TEXT("fxSanctuary"),{Face{{a,b,c},FColor::White,0},Face{{c,d,a},FColor::White,0}},mat);
}
#include "ReaperBake.inl"
#include "AmberBake.inl"
#include "SpellInk.inl"
#include "MotionBake.inl"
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
    if(FParse::Param(FCommandLine::Get(),TEXT("ArcOnly"))||FParse::Param(FCommandLine::Get(),TEXT("ArcCheck"))){
        FString names;
        TArray<FString> list;
        if(!FParse::Value(FCommandLine::Get(),TEXT("ArcList="),names)||!names.ParseIntoArray(list,TEXT("+"),true))return 18;
        return (FParse::Param(FCommandLine::Get(),TEXT("ArcCheck"))?CheckMotion(&list):BakeMotion(false,nullptr,&list))?0:18;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("ReaperOnly")))return BakeReaperGalaxy()?0:17;
    if(FParse::Param(FCommandLine::Get(),TEXT("SanctuaryOnly")))return BakeSanctuary()?0:15;
    if(FParse::Param(FCommandLine::Get(),TEXT("AmberOnly")))return BakeAmber()?0:14;
    if(FParse::Param(FCommandLine::Get(),TEXT("MotionCheck")))return CheckMotion()?0:13;
    if(FParse::Param(FCommandLine::Get(),TEXT("HeroesOnly")))return BakeMotion(true)?0:16;
    if(FParse::Param(FCommandLine::Get(),TEXT("MotionOnly")))return BakeMotion()?0:12;
    if(FParse::Param(FCommandLine::Get(),TEXT("SpellsOnly")))return spellInk()?0:7;
    const bool marshOnly=FParse::Param(FCommandLine::Get(),TEXT("MarshOnly"));
    const bool reliefsOnly=FParse::Param(FCommandLine::Get(),TEXT("ReliefsOnly"));
    const bool fenOnly=FParse::Param(FCommandLine::Get(),TEXT("FenOnly"));
    const bool watchOnly=FParse::Param(FCommandLine::Get(),TEXT("WatchOnly"));
    const bool rigOnly=FParse::Param(FCommandLine::Get(),TEXT("MarchRigOnly"));
    const bool campOnly=FParse::Param(FCommandLine::Get(),TEXT("HavenOnly"));
    const bool vaultOnly=FParse::Param(FCommandLine::Get(),TEXT("VaultOnly"));
    auto* M=(marshOnly||reliefsOnly||fenOnly||campOnly||vaultOnly||rigOnly||watchOnly)?LoadObject<UMaterial>(nullptr,TEXT("/Game/Fleet/M_Enamel.M_Enamel")):Enamel();
    if(!M) return 1;
    if(marshOnly||!(watchOnly||campOnly||vaultOnly||rigOnly||fenOnly||reliefsOnly)){
        TArray<FString> marsh;
        if(!FFileHelper::LoadFileToStringArray(marsh,*(FPaths::ProjectDir()/TEXT("Art/Marsh.txt"))))return 8;
        FString part;
        TArray<Face> leaves;
        int count=0;
        for(const auto& row:marsh){
            if(row.StartsWith(TEXT("mesh "))){
                if(!leaves.IsEmpty()&&!Bake(part,leaves,M))return 9;
                part=row.Mid(5).TrimStartAndEnd();
                if(!part.StartsWith(TEXT("Marsh")))return 9;
                leaves.Reset();++count;
            }else if(!row.IsEmpty()&&!ReadFacet(row,leaves))return 9;
        }
        if(count!=8||leaves.IsEmpty()||!Bake(part,leaves,M))return 10;
        auto* mud=Asset<UMaterial>(TEXT("M_Tidelands"));
        mud->SetShadingModel(MSM_Unlit);mud->TwoSided=true;
        auto* color=UMaterialEditingLibrary::CreateMaterialExpression(mud,UMaterialExpressionVertexColor::StaticClass(),-200,0);
        // Repeatable, mipmapped silt, chips and leaf veins over the shoreline.
        constexpr int tile=256;
        FRandomStream pigment(11061);
        TArray<FColor> mudPixels;
        for(int y=0;y<tile;++y)for(int x=0;x<tile;++x){
            const float u=x*UE_TWO_PI/tile,v=y*UE_TWO_PI/tile;
            float streak=FMath::Sin(u*3+v*11+2*FMath::Sin(v*3-u*2));
            const float vein=FMath::Abs(FMath::Sin(7*u+FMath::Sin(5*v+2*u)*3)+.73f*streak);
            const int grit=pigment.RandRange(0,25)+(vein<.095f?26:0);
            const uint8 value=uint8(190+grit+9*streak);
            mudPixels.Emplace(value,value,value,255);
        }
        auto* clay=Asset<UTexture2D>(TEXT("T_Riverbed"));
        clay->Source.Init(tile,tile,1,1,TSF_BGRA8,reinterpret_cast<const uint8*>(mudPixels.GetData()));
        clay->SRGB=false;clay->AddressX=TA_Wrap;clay->AddressY=TA_Wrap;
        clay->PostEditChange();
        if(!Store(clay))return 11;
        auto* grain=CastChecked<UMaterialExpressionTextureSample>(UMaterialEditingLibrary::CreateMaterialExpression(mud,UMaterialExpressionTextureSample::StaticClass(),-420,220));
        grain->Texture=clay;grain->SamplerType=SAMPLERTYPE_LinearColor;
        auto* surface=CastChecked<UMaterialExpressionMultiply>(UMaterialEditingLibrary::CreateMaterialExpression(mud,UMaterialExpressionMultiply::StaticClass(),-80,0));
        surface->A.Connect(0,color);surface->B.Connect(0,grain);
        UMaterialEditingLibrary::ConnectMaterialProperty(surface,TEXT(""),MP_EmissiveColor);
        mud->PostEditChange();
        if(!Store(mud))return 11;
        if(marshOnly)return 0;
    }
    const bool fen=!reliefsOnly&&(fenOnly||!(watchOnly||rigOnly||vaultOnly||campOnly));
    UMaterial* mist=fen?Enamel(true):nullptr;
    if(fen&&!mist)return 1;
    if(fen&&!fenOnly&&!spellInk())return 7;
    // Sculpt accents directly into the old parts. They share transforms,
    // material slots and instancing, even on the low-quality profile.
    TMap<FString,TArray<Face>> reliefs;
    if(!(watchOnly||campOnly||vaultOnly)){
        TArray<FString> lines;
        if(!FFileHelper::LoadFileToStringArray(lines,*(FPaths::ProjectDir()/TEXT("Art/Reliefs.txt"))))return 2;
        FString target;
        for(const auto& line:lines){
            if(line.StartsWith(TEXT("mesh ")))target=line.Mid(5).TrimStartAndEnd();
            else if(!line.IsEmpty()&&(target.IsEmpty()||!ReadFacet(line,reliefs.FindOrAdd(target))))return 4;
        }
        if(!rigOnly&&!fenOnly){
            for(const auto& kv:reliefs)if(kv.Key.StartsWith(TEXT("Fen"))&&!Bake(kv.Key,kv.Value,M))return 3;
        }
    }
    TArray<Face> faces;
    FString name;
    int rigCount=0;
    const bool accentsOnly=FParse::Param(FCommandLine::Get(),TEXT("AccentsOnly"));
    const bool dynastyOnly=FParse::Param(FCommandLine::Get(),TEXT("DynastyOnly"));
    auto storePart=[&](){
        if(IsHeroPart(name))return true; // Dedicated sources also feed the five fallback pieces.
        if(accentsOnly&&name!=TEXT("FlightAxe")&&name!=TEXT("FlightQuarrel")&&name!=TEXT("HollowEyes"))return true;
        if(dynastyOnly&&!name.StartsWith(TEXT("Cache"))&&!name.StartsWith(TEXT("Regent")))return true;
        const bool torso=name.StartsWith(TEXT("Reach"))&&name.EndsWith(TEXT("_0"));
        const FString source=torso?FString(TEXT("foe"))+name.Mid(5,name.Len()-7):name;
        const auto* accent=reliefs.Find(source);
        if(reliefsOnly&&!accent)return true;
        const int baseCount=faces.Num();
        if(accent)faces.Append(*accent);
        if(!rigOnly&&!Bake(name,faces,name==TEXT("fxGlimmer")?mist:M))return false;
        if(!name.StartsWith(TEXT("foe")))return true;
        const int rig=MarchRig::index(FCString::Atoi(*name.Mid(3)));
        if(rig<0)return true;
        const auto& spec=MarchRig::rigs[rig];
        if(baseCount!=spec.faces)return false;
        TArray<Face> parts[3];
        for(int j=0;j<baseCount;++j)parts[spec.limb(j)].Add(faces[j]);
        if(accent)parts[0].Append(*accent);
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
        if(reliefsOnly&&FString(file)!=TEXT("Art/Fen.txt")&&FString(file)!=TEXT("Art/Fleet.txt"))continue;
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
            else if(!line.IsEmpty()&&!ReadFacet(line,faces))return 4;
        }
    }
    if(!faces.Num()||!storePart())return 5;
    if(reliefsOnly||fenOnly||campOnly||vaultOnly||watchOnly)return 0;
    if(rigCount!=MarchRig::Count)return 6;
    return rigOnly||accentsOnly||dynastyOnly||(BakeAmber()&&BakeReaperGalaxy()&&BakeMotion(false,M))?0:12;
#else
    return 1;
#endif
}

