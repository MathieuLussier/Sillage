// Each solid shape is instanced with the same per-instance tint and emissive
// channels as the hero. Only ice needs a texture, shared by all spell sizes.
static bool spellSolids(){
    auto* solid=LoadObject<UMaterial>(nullptr,TEXT("/Game/Fleet/M_Enamel.M_Enamel"));
    if(!solid)return false;
    using P=FVector3f;
    TArray<Face> faces;
    auto tri=[&](P a,P b,P c,FColor hue,float gain=0.f){faces.Add(Face{{a,b,c},hue,gain});};
    auto facet=[](float a,float r,float h){return P(FMath::Cos(a)*r,FMath::Sin(a)*r,h);};
    // Frost veins in the XY projection. Distinct planes of the asymmetric
    // spear carry the fissure across the bevel and onto the front face.
    constexpr int n=128;
    TArray<FColor> fracture;
    fracture.Reserve(n*n);
    for(int j=0;j<n;++j)for(int i=0;i<n;++i){
        float x=(i+.5f)/n,y=(j+.5f)/n;
        float u=x+.48f*y+.031f*FMath::Abs(FMath::Sin(y*29.f));
        float v=y-.22f*x+.13f*FMath::Abs(u-.68f);
        float d=FMath::Min(FMath::Abs(u-.72f),FMath::Abs(v-.35f+.87f*FMath::Max(0.f,.62f-u)));
        float light=FMath::Clamp(1.f-28.f*d,0.f,1.f);
        float band=FMath::Frac(5.f*u-.3f*v);
        fracture.Emplace(uint8(147+92*light+15*band),uint8(181+54*light+16*band),uint8(226+29*light),255);
    }
    auto* frost=Asset<UTexture2D>(TEXT("T_FrostVeins"));
    frost->Source.Init(n,n,1,1,TSF_BGRA8,reinterpret_cast<const uint8*>(fracture.GetData()));
    frost->SRGB=false;
    frost->AddressX=TA_Clamp;frost->AddressY=TA_Clamp;
    frost->LODGroup=TEXTUREGROUP_Effects;
    frost->PostEditChange();
    if(!Store(frost))return false;
    auto* glass=Enamel(false,frost,TEXT("M_FrostVeins"));
    if(!glass)return false;
    // Base at Z=0, height and maximum radius both 1. The leaning tip
    // remains visible even from the high combat camera.
    const P point(.34f,-.35f,1.f);
    const FColor facesBlue[]={{109,185,254},{176,238,255},{86,154,239},{41,110,203},{91,224,251},{198,251,255}};
    auto lower=[&](int i){return facet(i*UE_PI/3,.76f,0);};
    auto waist=[&](int i){return facet(i*UE_PI/3+.16f,1,.29f+.12f*FMath::Sin(2*i*UE_PI/3));};
    auto shoulder=[&](int i){return facet(i*UE_PI/3+.23f,.74f,.69f+.11f*FMath::Cos(i*UE_PI/3));};
    for(int i=0;i<6;++i){
        const auto a=lower(i),b=lower(i+1),c=waist(i),d=waist(i+1),e=shoulder(i),f=shoulder(i+1);
        tri(P(0,0,0),b,a,FColor(24,75,144));
        tri(a,b,c,FColor(34,83,168));tri(b,d,c,facesBlue[i],-.34f);
        tri(c,d,e,facesBlue[i]);tri(d,f,e,facesBlue[i],.34f);
        // The highlight and main plane share an edge and never overlap.
        const auto bevel=e+(f-e)*.075f;
        tri(bevel,f,point,facesBlue[(i+1)%6],.74f);
        tri(e,bevel,point,FColor::White,1.43f);
    }
    if(!Bake(TEXT("fxVeilSpire"),faces,glass))return false;
    faces.Reset();
    for(int i=0;i<8;++i){
        const auto a=facet(i*UE_PI/4,.30f,.08f),b=facet((i+1)*UE_PI/4,.30f,.08f);
        const auto c=facet(i*UE_PI/4,.31f,.025f),d=facet((i+1)*UE_PI/4,.31f,.025f);
        const auto edge=FColor(255,228,151);
        tri(a,b,P(0,0,.52f),FColor::White,i%2?.63f:-.46f);
        tri(c,d,b,edge,.42f);tri(c,b,a,edge,.42f);
        tri(d,c,P(0,0,-.52f),FColor::White,i%2?-.62f:.14f);
    }
    if(!Bake(TEXT("fxReliquary"),faces,solid))return false;
    faces.Reset();
    // Plume or leaf, anchored at its stalk. A central fold catches light.
    const P root(0,0,0),ridge(-.11f,0,.49f),tip(-.33f,0,1);
    for(int side:{-1,1}){
        P barb(-.18f,.18f*side,.42f),comb(-.27f,.113f*side,.76f);
        tri(root,barb,ridge,FColor::White,side*.28f-.19f);
        tri(ridge,barb,comb,FColor::White,side*.24f);
        tri(ridge,comb,tip,FColor::White,.44f+side*.31f);
    }
    if(!Bake(TEXT("fxPlume"),faces,solid))return false;
    faces.Reset();
    // Curving black silk for spectral movement. A second, violet edge
    // preserves its silhouette against a dark bank.
    auto fold=[](float t,float side){
        return P(-t,.13f*FMath::Sin(7.f*t)+side*(1.f-t)*.16f,.13f*FMath::Sin(5.f*t)+.16f*t);
    };
    for(int i=0;i<9;++i){
        const float t=i/9.f,u=(i+1)/9.f;
        for(int j=0;j<2;++j){
            const float l=j?.73f:-1.f,h=j?1.f:.73f;
            const auto hue=j?FColor(189,124,255):FColor(25,14,42);
            tri(fold(t,l),fold(u,l),fold(t,h),hue);
            if(i<8)tri(fold(u,l),fold(u,h),fold(t,h),hue);
        }
    }
    if(!Bake(TEXT("fxSoulRibbon"),faces,solid))return false;
    faces.Reset();
    // Crescent blade around the origin, narrow incandescent cutting edge.
    auto blade=[&](float t,float band){
        const float breadth=FMath::Sin(t*UE_PI);
        return facet((t-.5f)*2.68f,1.f-band*.32f*breadth,t*.13f);
    };
    for(int i=0;i<16;++i){
        const float t=i/16.f,u=(i+1)/16.f;
        for(int j=0;j<2;++j){
            const float l=j?.21f:0.f,h=j?1.f:.21f;
            const auto hue=j?FColor(68,53,104):FColor::White;
            if(i)tri(blade(t,l),blade(u,l),blade(t,h),hue,j?0.f:1.21f);
            if(i<15)tri(blade(u,l),blade(u,h),blade(t,h),hue,j?-.33f:.63f);
        }
    }
    return Bake(TEXT("fxGlaive"),faces,solid);
}
// Cut each weapon together with the hand that holds it. Fleet.txt is emitted
// in primitive order by Art/Horde.py and Calamites.py. Reject topology drift
// rather than silently detaching a weapon after a sculpt change.
static bool championParts(){
    auto* solid=LoadObject<UMaterial>(nullptr,TEXT("/Game/Fleet/M_Enamel.M_Enamel"));
    if(!solid)return false;
    TMap<FString,TArray<Face>> models;
    for(auto source:{TEXT("Art/Fleet.txt"),TEXT("Art/Reliefs.txt")}){
        TArray<FString> rows;
        if(!FFileHelper::LoadFileToStringArray(rows,*(FPaths::ProjectDir()/source)))return false;
        FString key;
        for(const auto& row:rows){
            if(row.StartsWith(TEXT("mesh ")))key=row.Mid(5).TrimStartAndEnd();
            else if(!row.IsEmpty()&&key.StartsWith(TEXT("foe"))){
                FString dest=FString(source)+key;
                if(!ReadFacet(row,models.FindOrAdd(dest)))return false;
            }
        }
    }
    struct Cut{int foe,count;};
    constexpr Cut cast[]={{11,702},{15,2042},{16,978},{17,2486},{20,3068}};
    for(const auto& spec:cast){
        FString name=FString::Printf(TEXT("foe%d"),spec.foe);
        const auto* body=models.Find(FString(TEXT("Art/Fleet.txt"))+name);
        if(!body||body->Num()!=spec.count){
            UE_LOG(LogTemp,Error,TEXT("Recheck champion limb ranges for %s"),*name);
            return false;
        }
        TArray<Face> parts[3];
        int rig=MarchRig::index(spec.foe);
        for(int i=0;i<spec.count;++i){
            if(rig>=0&&MarchRig::rigs[rig].limb(i))continue; // existing planted feet
            auto between=[&](int a,int b){return i>=a&&i<b;};
            int socket=0;
            switch(spec.foe){
            case 11:socket=between(446,538)||between(630,654)?1:i>=538?2:0;break;
            case 15:socket=between(772,1262)?1:between(1472,1962)?2:0;break;
            case 16:socket=between(192,370)?1:between(562,740)?2:0;break;
            case 17:
                // Each digit is followed by a lock of hair attached to the head.
                if(between(1058,2018)){
                    int j=(i-1058)%480;
                    if(j<80||(j-80)%100<10)socket=i<1538?1:2;
                }
                break;
            case 20:socket=between(2464,2556)||i>=2788?1:i>=2556?2:0;break;
            }
            parts[socket].Add((*body)[i]);
        }
        if(auto* trim=models.Find(FString(TEXT("Art/Reliefs.txt"))+name))parts[0].Append(*trim);
        for(int j=0;j<3;++j)
            if(parts[j].IsEmpty()||!Bake(FString::Printf(TEXT("Cast%d_%d"),spec.foe,j),parts[j],solid))return false;
    }
    return true;
}
// Offline masks sampled once per fragment by an additive instanced material.
// A transparent centre, broad shapes and mipmaps keep the terrain readable.
bool spellInk(){
    if(!spellSolids()||!championParts())return false;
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
