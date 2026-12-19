// Blender colours are already the authored light and shadow planes. Do not
// run the environmental sun ramp over them or brighten every face to yellow.
bool BakeAmber()
{
    TArray<FString> lines;
    TArray<Face> faces;
    if(!FFileHelper::LoadFileToStringArray(lines,*(FPaths::ProjectDir()/TEXT("Art/RawAmber.txt")))||
       lines.IsEmpty()||lines[0]!=TEXT("mesh fxRawAmber"))return false;
    for(int i=1;i<lines.Num();++i)if(!ReadFacet(lines[i],faces))return false;
    if(faces.Num()<20||faces.Num()>50)return false;
    auto* mat=Asset<UMaterial>(TEXT("M_RawAmber"));
    mat->SetShadingModel(MSM_Unlit);
    mat->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes,true);
    auto node=[mat]<typename T>(int x,int y){
        return CastChecked<T>(UMaterialEditingLibrary::CreateMaterialExpression(mat,T::StaticClass(),x,y));
    };
    auto parameter=[&](const TCHAR* name,float value,int y){
        auto* s=node.operator()<UMaterialExpressionScalarParameter>(-940,y);
        s->ParameterName=FName(name);s->DefaultValue=value;return s;
    };
    auto input=[](UMaterialExpressionCustom* op,const TCHAR* name,UMaterialExpression* expr){
        auto& arg=op->Inputs.AddDefaulted_GetRef();
        arg.InputName=FName(name);arg.Input.Connect(0,expr);
    };
    auto* cycle=node.operator()<UMaterialExpressionPerInstanceCustomData3Vector>(-940,-70);
    cycle->DataIndex=0;
    cycle->ConstDefaultValue=FLinearColor(0,0,1);
    auto* pulse=node.operator()<UMaterialExpressionPerInstanceCustomData3Vector>(-940,85);
    pulse->DataIndex=3;
    pulse->ConstDefaultValue=FLinearColor::Black;
    auto* planes=node.operator()<UMaterialExpressionCustom>(-520,-290);
    planes->OutputType=CMOT_Float3;planes->Inputs.Reset();
    planes->Description=TEXT("Amber facets and sparse glint");
    input(planes,TEXT("Pigment"),node.operator()<UMaterialExpressionVertexColor>(-940,-530));
    input(planes,TEXT("Glow"),parameter(TEXT("Emission"),.12f,-380));
    input(planes,TEXT("Gleam"),parameter(TEXT("Glint"),.46f,-240));
    input(planes,TEXT("CycleData"),cycle);
    input(planes,TEXT("PulseData"),pulse);
    planes->Code=TEXT(
        "float t=CycleData.x; float phase=CycleData.y;\n"
        "float f=1.0-abs(frac(t*.2+phase*.15915494)-.5)*2.0;\n"
        "float peak=smoothstep(.92,1.0,f)*PulseData.y*Gleam;\n"
        "float3 tone=Pigment.rgb*lerp(float3(1.0,.69,.50),float3(1.0,.94,.86),smoothstep(.57,.88,Pigment.g));\n"
        "return tone*(1.0+Glow+peak*smoothstep(.26,.74,Pigment.g));");
    auto* interp=node.operator()<UMaterialExpressionVertexInterpolator>(-260,-290);
    interp->Input.Connect(0,planes);
    UMaterialEditingLibrary::ConnectMaterialProperty(interp,TEXT(""),MP_EmissiveColor);
    auto* motion=node.operator()<UMaterialExpressionCustom>(-470,215);
    motion->Description=TEXT("World cm, uniform scale, no component rotation");
    motion->OutputType=CMOT_Float3;motion->Inputs.Reset();
    auto* z=node.operator()<UMaterialExpressionTextureCoordinate>(-940,380);
    z->CoordinateIndex=1;
    input(motion,TEXT("RestXY"),node.operator()<UMaterialExpressionTextureCoordinate>(-940,234));
    input(motion,TEXT("RestZ"),z);
    input(motion,TEXT("CycleData"),cycle);
    input(motion,TEXT("PulseData"),pulse);
    input(motion,TEXT("LiftCm"),parameter(TEXT("FloatHeightCm"),6.5f,530));
    input(motion,TEXT("Lean"),parameter(TEXT("TiltDegrees"),14.f,700));
    motion->Code=TEXT(
        "float3 p=float3(RestXY.xy,RestZ.x);\n"
        "float t=CycleData.x;float phase=CycleData.y;\n"
        "float s,c; sincos(t*.62831853+phase,s,c);\n"
        "float3 q=float3(c*p.x-s*p.y,s*p.x+c*p.y,p.z);\n"
        "sincos(radians(clamp(Lean,0.0,15.0)),s,c);\n"
        "float2 axis=float2(.8,.6); float along=dot(axis,q.xy);\n"
        "q.xy+=axis*((c-1.0)*along+s*q.z); q.z=c*q.z-s*along;\n"
        "return (q-p)*(CycleData.z*100.0)+float3(0,0,clamp(LiftCm,0.0,8.0)*PulseData.x*sin(2.0943951*t+phase));");
    UMaterialEditingLibrary::ConnectMaterialProperty(motion,TEXT(""),MP_WorldPositionOffset);
    mat->PostEditChange();
    if(!Store(mat)||!Bake(TEXT("fxRawAmber"),faces,mat))return false;
    // Fade to zero at the outer vertices. Reuse the existing additive floor
    // material without paying for a 384-triangle glimmer or a point light.
    auto* matPool=LoadObject<UMaterial>(nullptr,TEXT("/Game/Fleet/M_Glimmer.M_Glimmer"));
    if(!matPool)return false;
    faces.Reset();
    auto ring=[](int i,float radius){const float a=i*UE_TWO_PI/10;return FVector3f(radius*FMath::Cos(a),radius*FMath::Sin(a),0.f);};
    for(int i=0;i<10;++i){
        const auto a=ring(i,.42f),b=ring(i+1,.42f),c=ring(i,1),d=ring(i+1,1);
        faces.Add(Face{{FVector3f::ZeroVector,a,b},FColor::White,0});
        faces.Add(Face{{a,c,d},FColor::White,0});
        faces.Add(Face{{a,d,b},FColor::White,0});
    }
    return Bake(TEXT("fxEmberPool"),faces,matPool);
}
