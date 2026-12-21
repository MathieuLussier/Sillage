// The commandlet embeds the shader in the asset. Shipping needs no source file.
bool BakeReaperGalaxy()
{
    FString functions;
    if(!FFileHelper::LoadFileToString(functions,*(FPaths::ProjectDir()/TEXT("Art/ReaperGalaxy.ush")))||
       !functions.Contains(TEXT("float3 shadeGalaxy(")))return false;
    auto* mat=Asset<UMaterial>(TEXT("M_ReaperGalaxy"));
    mat->SetShadingModel(MSM_Unlit);
    mat->TwoSided=true;
    auto node=[mat]<typename T>(int x,int y){
        return CastChecked<T>(UMaterialEditingLibrary::CreateMaterialExpression(mat,T::StaticClass(),x,y));
    };
    auto* op=node.operator()<UMaterialExpressionCustom>(-360,0);
    op->OutputType=CMOT_Float3;
    op->Description=TEXT("H7 local four-dimensional nebula");
    op->Inputs.Reset();
    auto input=[op](const TCHAR* name,UMaterialExpression* value){
        auto& arg=op->Inputs.AddDefaulted_GetRef();
        arg.InputName=FName(name);arg.Input.Connect(0,value);
    };
    input(TEXT("Pigment"),node.operator()<UMaterialExpressionVertexColor>(-880,-400));
    for(int i=1;i<=2;++i){
        auto* uv=node.operator()<UMaterialExpressionTextureCoordinate>(-880,-390+150*i);
        uv->CoordinateIndex=i;
        input(i==1?TEXT("ClothXY"):TEXT("ClothZMask"),uv);
    }
    auto scalar=[&](const TCHAR* name,int y,float initial){
        auto* value=node.operator()<UMaterialExpressionScalarParameter>(-880,y);
        value->ParameterName=FName(name);value->DefaultValue=initial;input(name,value);
    };
    scalar(TEXT("VeilSeconds"),80,0.f);
    scalar(TEXT("VeilOctaves"),240,5.f);
    scalar(TEXT("VeilGlow"),400,1.f);
    op->Code=FString(TEXT("struct FVeilNoise {\n"))+functions+
        TEXT("\n};\nFVeilNoise N;\nreturn N.shadeGalaxy(Pigment.rgb,float3(ClothXY,ClothZMask.x),ClothZMask.y,VeilSeconds,int(VeilOctaves),VeilGlow);\n");
    if(!UMaterialEditingLibrary::ConnectMaterialProperty(op,TEXT(""),MP_EmissiveColor))return false;
    mat->PostEditChange();
    return Store(mat);
}
