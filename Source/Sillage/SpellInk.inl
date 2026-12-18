// Offline masks sampled once per fragment by an additive instanced material.
// A transparent centre, broad shapes and mipmaps keep the terrain readable.
bool spellInk(){
    constexpr int size=256;
    auto unit=[](float n){return FMath::Clamp(n,0.f,1.f);};
    auto strand=[&](float d,float width){return unit(1.f-FMath::Abs(d)/width);};
    const TCHAR* names[]={TEXT("Mist"),TEXT("Rime"),TEXT("Cinder"),TEXT("Oath"),TEXT("Warning")};
    for(int k=0;k<5;++k){
        FString name=names[k];
        TArray<FColor> pixels;
        pixels.Reserve(size*size);
        for(int v=0;v<size;++v)for(int u=0;u<size;++u){
            float x=(2.f*u+1)/size-1.f,y=(2.f*v+1)/size-1.f;
            float radius=FMath::Sqrt(x*x+y*y),a=FMath::Atan2(y,x);
            float value=0;
            if(k==0){
                // Four soft, curling banks of steam.
                float q=4*a-8*radius+.55f*FMath::Sin(7*y+4*x);
                float d=FMath::Sin(q)+.32f*FMath::Cos(3*q+5*radius)+.21f*FMath::Sin(15*x-9*y);
                value=(.11f+.43f*strand(d,.85f)+.25f*strand(d,.2f))*strand(radius-.47f,.54f);
            }else if(k==1){
                // Radial fractures, with a fork on either side of each spine.
                float theta=FMath::Abs(FMath::Fmod(a+PI*2+PI/7,2*PI/7)-PI/7);
                float cross=radius*FMath::Sin(theta);
                float n=.061f*FMath::Abs(FMath::Sin(11*radius))+.021f*FMath::Sin(26*radius);
                value=strand(cross-n,.019f)+.48f*strand(cross-n-.66f*(radius-.37f),.017f)+
                    .65f*strand(cross-n-.8f*(radius-.63f),.013f)+.31f*strand(radius-.79f+.12f*theta,.021f);
            }else if(k==2){
                float phi=5*a-6*radius+.49f*FMath::Sin(9*a-11*radius);
                float d=radius-.56f+.19f*FMath::Cos(phi)+.045f*FMath::Sin(3*phi);
                value=.83f*strand(d,.064f)+.39f*strand(d+.14f,.04f)+.18f*strand(d,.23f);
            }else if(k==3){
                // Broken inner halo and six nested diamonds.
                float t=FMath::Abs(FMath::Fmod(a+PI*2+PI/6,PI/3)-PI/6);
                float cut=FMath::Abs(radius-.65f)+.8f*t;
                value=.94f*strand(cut-.215f,.018f)+.53f*strand(radius-.68f,.015f)+
                    .8f*strand(radius-.87f,.021f)*unit((.44f-t)*21)+.35f*strand(radius-.36f,.075f);
            }else{
                value=.62f*strand(FMath::Sin((x+y)*20),.48f)*unit(9*(1-radius));
            }
            const auto b=uint8(FMath::RoundToInt(255*unit(value)*unit((1-radius)*9)*unit(radius*6)));
            pixels.Emplace(b,b,b,255);
        }
        UTexture2D* mask=Asset<UTexture2D>(TEXT("T_")+name);
        mask->Source.Init(size,size,1,1,TSF_BGRA8,reinterpret_cast<const uint8*>(pixels.GetData()));
        mask->SRGB=false;
        mask->AddressX=TA_Clamp;mask->AddressY=TA_Clamp;
        mask->LODGroup=TEXTUREGROUP_Effects;
        mask->PostEditChange();
        if(!Store(mask))return false;
        auto* material=Enamel(true,mask,TEXT("M_")+name);
        TArray<Face> plane;
        const FVector3f a(-1,-1,0),b(1,-1,0),c(1,1,0),d(-1,1,0);
        plane.Add(Face{{a,b,c},FColor::White,0});
        plane.Add(Face{{a,c,d},FColor::White,0});
        if(!material||!Bake(TEXT("fxVeil")+name,plane,material))return false;
    }
    return true;
}
