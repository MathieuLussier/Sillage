#include "FenShore.h"
void FWindStage::Wetlands(const flight::Run& r){
    using namespace flight;
    const auto& map=land(r.act);
    const bool wide=wideFen(r.act);
    auto up=FVector::UpVector;
    FRandomStream wind(r.seed^0x61dd2873u);
    auto draw=[&](float a,float b){return wind.FRandRange(a,b);};
    auto chance=[&](float weight){return wind.FRand()<weight;};
    auto inVault=[&](float x,float y,float extra){
        return inMarshHall(r.act,map,x,y,extra);
    };
    auto still=[&](FVector p,float extent){
        return !onTrail(r.act,{float(p.X),float(p.Y)},-extent);
    };
    // Irregular triangles, one common bank at all detail settings. Brown
    // silt under the reeds, green-black water under the diseased canopy.
    // Keep water beyond the furthest possible camera view, including a
    // lateral room and its edge when the player stands against the wall.
    const float step=wide?1.19f:1.07f;
    float x0=-207,y0=-154,x1=95,y1=154;
    if(wide){
        auto grow=[&](V at,float radius){
            const float apron=radius+34;
            x0=FMath::Min(x0,at.x-apron);x1=FMath::Max(x1,at.x+apron);
            y0=FMath::Min(y0,at.y-apron);y1=FMath::Max(y1,at.y+apron);
        };
        for(auto& v:map.node)grow(v,14);
        for(auto& l:map.sites)grow(l.p,l.radius);
        for(auto& l:map.annex)if(l.radius)grow(l.p,l.radius);
    }
    const int rows=wide?FMath::CeilToInt((x1-x0)/step)+1:283;
    const int cols=wide?FMath::CeilToInt((y1-y0)/step)+1:289;
    TArray<FVector> vertices;
    TArray<FColor> pigments;
    TArray<FVector2D> uv;uv.Reserve(rows*cols);
    TArray<int32> indices;
    vertices.Reserve(rows*cols);pigments.Reserve(rows*cols);
    indices.Reserve((rows-1)*(cols-1)*6);
    constexpr int soil[]={0x45513c,0x46532e,0x394f40,0x484743,0x36283e,0x563739,0x37374c,0x292640,0x3c4841};
    // Dusk reedbeds, the drowned wood, hot peat, copper orchards,
    // limestone sanctuaries and the last gate. Share water and sky hues
    // between adjacent sectors so no painted border bisects a junction.
    struct Bank { C deep,shoal,glint,low,high,trail,sedge; };
    const Bank pigment[RegionCount]={
        {ink(0x151f19),ink(0x414f2c),ink(0xc9aa5f),ink(0x305044),ink(0x756737),ink(0x9f784d),ink(0x999549)},
        {ink(0x0e1c19),ink(0x335231),ink(0x99c55c),ink(0x1b3124),ink(0x516236),ink(0x7d7653),ink(0x649442)},
        {ink(0x221e1a),ink(0x4e4427),ink(0xc78342),ink(0x372f39),ink(0x794337),ink(0x975d49),ink(0x98462c)},
        {ink(0x1c251e),ink(0x4c502c),ink(0xd79d51),ink(0x532e38),ink(0x8d5030),ink(0xac784d),ink(0xb35928)},
        {ink(0x101e1e),ink(0x304d34),ink(0x91af6b),ink(0x25364c),ink(0x4c6162),ink(0x787565),ink(0x57807a)},
        {ink(0x191c22),ink(0x3c4434),ink(0x9a8873),ink(0x29233c),ink(0x5b344e),ink(0x865768),ink(0x7c4c69)}
    };
    const float shift=draw(-155,155);
    auto noise=[&](float x,float y){return FMath::PerlinNoise2D(FVector2D(x+shift,y-shift));};
    for(int i=0;i<rows;++i)for(int j=0;j<cols;++j){
        const float x=i*step+x0+draw(-.28f,.28f),y=j*step+y0+draw(-.28f,.28f);
        auto field=sampleMarsh(map,x,y);
        const float swash=noise(.21f*x,.21f*y), cloud=noise(.096f*x,.096f*y);
        const float fold=noise(.49f*x,.38f*y);
        const float depth=field.shore+.65f*swash+.38f*fold;
        const float soft=FMath::SmoothStep(-.47f,.51f,depth);
        float height=FMath::Lerp(-.63f,-.124f,soft);
        height+=.035f*fold+.016f*swash;
        const float shallows=FMath::SmoothStep(-10.f,-.5f,depth+2.f*cloud);
        C water=FMath::Lerp(ink(0x23516d),ink(0x278989),shallows);
        // Long broken sky reflections at ground height. The shore distance
        // is the collision field, so no new surface can conceal a path.
        const float ripple=FMath::Sin(.51f*x+2.72f*y+2.3f*cloud+fold);
        water+=ink(0x449498)*FMath::Max(0.f,.21f+.68f*cloud+.24f*fold+.21f*ripple);
        water+=ink(0xffd9a8)*(.085f*FMath::SmoothStep(.56f,1.f,ripple));
        if(depth>-.97f)water+=ink(0x4ebfa1)*.32f;
        const float tread=field.road+2.8f*cloud+1.8f*swash+.51f*fold;
        const bool cellar=(field.site==6||field.site==7)&&FMath::Abs(y)>FMath::Abs(map.sites[field.site].p.y)-33;
        C earth=ink(soil[field.site]);
        earth=FMath::Lerp(earth,cellar?ink(0x584f60):ink(0x1c4741),FMath::Clamp(.45f+cloud,0.f,1.f));
        const float path=1-FMath::SmoothStep(.4f,4.4f,tread);
        earth=FMath::Lerp(earth,ink(cellar?0x706275:field.site==5?0x915343:0x887152),path*(.74f+.22f*fold));
        if(depth<1.43f)earth=FMath::Lerp(earth,ink(0x678044),.46f);
        if(wide){
            auto tint=[&](C Bank::* paint){
                return FMath::Lerp(pigment[sectorOf(field.site)].*paint,pigment[sectorOf(field.neighbour)].*paint,field.blend);
            };
            water=FMath::Lerp(tint(&Bank::deep),tint(&Bank::shoal),shallows);
            // Broken, two-tone reflections follow the bank contour.
            const float wave=.45f*swash+.3f*fold+.5f*ripple+.33f*cloud;
            // Mats of algae catch amber light in sheltered shallows. Keep
            // open channels significantly darker than any traversable path.
            const float algae=FMath::SmoothStep(.12f,.64f,cloud+.43f*swash+.39f*fold);
            water=FMath::Lerp(water,ink(0x75853c),algae*shallows*.69f);
            water+=tint(&Bank::glint)*(.11f*FMath::SmoothStep(.38f,.95f,wave));
            water+=tint(&Bank::glint)*(.12f*FMath::SmoothStep(-1.6f,-.24f,depth));
            earth=FMath::Lerp(tint(&Bank::low),tint(&Bank::high),FMath::SmoothStep(-.34f,.47f,cloud+.24f*fold));
            earth=FMath::Lerp(earth,tint(&Bank::sedge),.58f*(1-FMath::SmoothStep(.61f,2.6f,depth+swash)));
            earth=FMath::Lerp(earth,tint(&Bank::trail),path*(.83f+.18f*fold));
            // Strips of sunlight in the reeds. Keep the centre calm enough
            // to read the moving feet, projectiles and red telegraphs.
            const float stripe=noise(.108f*x+.038f*y,.17f*y-.09f*x);
            earth*=.83f+.43f*FMath::SmoothStep(-.29f,.34f,stripe+.25f*swash);
        }
        const float shade=FMath::Clamp(.92f+.55f*swash+.56f*fold+.39f*cloud+draw(-.15f,.15f),.33f,1.66f);
        // A warm diffuse floor on traversable ground prevents black pits
        // in overlapping shadows, without brightening the deep water.
        const float daylight=wide?FMath::Max(shade,.68f*soft):shade;
        C c=FMath::Lerp(water,earth,soft)*daylight;
        c*=1.23f;c.A=1;
        if(inVault(x,y,1.2f)||(field.shore<0&&inVault(x,y,14.f))){
            c=FMath::Lerp(ink(wide?0x141d19:0x182237),water*.68f,FMath::SmoothStep(1.f,7.f,-depth));height=-.36f;
        }
        uv.Emplace(x*.137f+swash*.07f,y*.137f+cloud*.08f);
        pigments.Add(c.ToFColor(false));
        vertices.Emplace(100*x,100*y,100*height);
        if(i&&j){
            const int t=i*cols+j;
            if(chance(.5f))indices.Append({t,t-1,t-cols,t-1,t-cols-1,t-cols});
            else indices.Append({t,t-1,t-cols-1,t,t-cols-1,t-cols});
        }
    }
    #include "VaultStone.inl"
    // Bake diffuse contact shadows into the uneven terrain. A flat black
    // disc used to turn each stilt or willow into a hole in the water.
    auto shadeBank=[&](FVector p,float depth,float width,float weight){
        const int a=FMath::RoundToInt((p.X-x0)/step),b=FMath::RoundToInt((p.Y-y0)/step);
        const int reach=FMath::CeilToInt(FMath::Max(depth,width)/step)+1;
        for(int i=FMath::Max(0,a-reach);i<=FMath::Min(rows-1,a+reach);++i)
            for(int j=FMath::Max(0,b-reach);j<=FMath::Min(cols-1,b+reach);++j){
                const int at=i*cols+j;
                const auto offset=vertices[at]*.01-p;
                const double d=FMath::Square(offset.X/depth)+FMath::Square(offset.Y/width);
                if(d>=1)continue;
                const float falloff=weight*(1-FMath::SmoothStep(.02f,1.f,float(d)));
                auto& pixel=pigments[at];
                pixel.R=uint8(pixel.R*(1-falloff));pixel.G=uint8(pixel.G*(1-falloff*.94f));
                pixel.B=uint8(pixel.B*(1-falloff*.68f));
            }
    };
    TArray<FVector> largeProps;
    if(wide){
        #include "FenBanks.inl"
    }


    // Keep the projected crown outside the playable surface. A low root
    // gets the near bank, tall trees lean away from the hero on the far bank.
    const C pool=ink(0x122535),lichen=ink(0x8ea465),wood=ink(0x71514a);
    const float spacing=quality?2.55f:3.46f;
    wind.Initialize(r.seed^0x3d2a8);
    for(float x=wide?x0+9:-195;x<(wide?x1-9:85);x+=spacing)for(float y=wide?y0+9:-137;y<(wide?y1-9:137);y+=spacing){
        const auto p=FVector(x+draw(-1,1),y+draw(-1,1),-.60);
        const auto sample=sampleMarsh(map,float(p.X),float(p.Y));
        const float d=sample.shore;
        if(d< -23.f||inVault(float(p.X),float(p.Y),2.4f)||
           (d<0&&inVault(float(p.X),float(p.Y),13.f)))continue;
        if(sample.site==4&&d>2.6f)continue;
        if(wide&&d<-.6f&&largeProps.ContainsByPredicate([&](FVector at){return (p-at).SizeSquared()<18.;}))continue;
        const int biome=sectorOf(sample.site);
        const float yaw=draw(0,360),scale=draw(.68f,1.25f);
        const auto rot=spin(yaw);
        const auto foot=p+up*.49;
        const bool orchard=sample.site==5;
        if((p-pt(map.solids[0].p)).SizeSquared()<32.|| (p-pt(map.solids[1].p)).SizeSquared()<11.)continue;
        if(d< -2.5f&&still(p+FVector(3.2*scale,0,0),3.1f*scale)&&chance(.62f)){
            const bool tall=chance(.63f);
            const C hue=orchard?ink(0xe3ab8e):chance(.36f)?ink(0xb4e6ff):ink(0x9ac2cd);
            if(wide){
                constexpr int tones[]={0xc6b36b,0xabc16c,0x9f6e64,0xd98453,0x8f9678,0x976c8d};
                // Blight moves in patches across the forest, thickening
                // towards the broken crown. Its signature is three twisted
                // thorns and a sick green seam in the bark.
                const float rotField=noise(.063f*p.X,.071f*p.Y)+.24f*noise(.22f*p.X,.22f*p.Y);
                const bool burnt=biome==Peat||biome==Heart||rotField>(biome==Weald?-.05f:.11f);
                const bool sick=burnt&&chance(.84f);
                Show(sick?Snag:tall?MarshCedar:Willow,p,scale,ink(tones[biome]),ink(0x080d0a),rot);
                if(d> -9.f){
                    // Low buttress roots taper into the mud, wholly off the road.
                    for(int j=0;j<(quality?4:2);++j){
                        const float az=yaw*.0174533f+j*2.4f;
                        const auto a=p+up*(.85*scale);
                        const auto elbow=p+radial(az,.55f*scale)+up*(.24*scale);
                        const auto toe=p+radial(az+.24f,1.16f*scale)-up*(.07*scale);
                        auto buttress=[&](FVector start,FVector end,double width){
                            const auto axis=end-start;
                            Show(Bolt,(start+end)*.5,FVector(width,width*.83,axis.Size()*.69),
                                sick?ink(0x634042):ink(0x765338),black,FRotationMatrix::MakeFromZ(axis).Rotator());
                        };
                        buttress(a,elbow,.266*scale);
                        buttress(elbow,toe,.156*scale);
                    }
                }
                if(sick&&d> -11.f){
                    Show(Briar,p+up*.27*scale,FVector(.77,.65,.71)*scale,ink(0x9a786c),ink(0x050f06),rot);
                    const auto wound=p+FVector(-.53,.04,1.22)*scale;
                    Show(Bolt,wound,FVector(.139,.093,.52)*scale,ink(0xabbc4a),black,FRotator(12,0,14));
                    if(rotField>.09f||biome==Heart){
                        bankLife.Add({wound,scale,yaw,Blight});
                        for(int k=-1;k<=1;++k){
                            const auto horn=p+FVector(-.47,k*.43,2.18-.39*k*k)*scale;
                            Show(Bolt,horn,FVector(.159,.163,.85)*scale,ink(0x6a4b58),ink(0x100411),FRotator(-11,0,k*24));
                            Show(Bolt,horn+FVector(-.112,k*.21,.49)*scale,FVector(.073,.084,.36)*scale,
                                ink(0xada258),black,FRotator(-11,0,k*24));
                        }
                    }
                }
                if(d> -9.f&&chance(.28f))bankLife.Add({p+up*1.42*scale,scale,yaw,Crow});
            }else Show(tall?MarshCedar:chance(.63f)?Willow:Snag,p,scale,hue,ink(0x06111e),rot);
            if(wide)shadeBank(p,2.92f*scale,2.18f*scale,.72f);
            else Show(Disc,p+up*.044,FVector(2.37,1.52,1)*scale,pool,black,rot);
            if(quality&&d> -8.f){
                Show(MarshRoot,p,scale,ink(0xd7b380),black,rot);
                Show(MarshRoot,p+up*.26,FVector(.74,.74,1.28)*scale,ink(0xc39069),black,spin(yaw+133));
                Show(Arc,p+up*.104,1.31*scale,ink(wide?0x8b864a:0x69c9bf,.82f),black,rot);
            }
        }else if(d<-.65f){
            if(d< -9.f)continue;
            if(wide){
                if(biome==Peat){
                    if(chance(.44f))bankLife.Add({p+up*.073,scale,yaw,Steam});
                }else if(chance(.54f)){
                    bankLife.Add({p+up*.067,scale,yaw,Pad});
                    if(d> -4.5f&&chance(.22f))bankLife.Add({p+up*.15,scale,yaw,Toad});
                }else if(chance(.42f))Show(FenReef,p+up*.053,scale,silk,black,rot);
            }else if(chance(.44f))Show(chance(.5f)?Lily:FenReef,p+up*.053,scale,silk,black,rot);
            if(d> -3.8f&&chance(.49f)){
                if(wide)bankLife.Add({p,scale*1.29f,yaw,Reed});
                else Show(MarshRush,p,scale*1.29,silk,black,rot);
                if(quality&&chance(.45f))Show(MarshOrchid,p+FVector(.5,-.19,.05),scale,silk,black,rot);
            }
            if(quality&&chance(.3f))Show(Needle,p+up*.077,FVector(.095,.68,1),ink(wide?0x808542:0x4b9993),black,spin(3));
        }else if(d<1.22f){
            const auto stone=foot-up*.33;
            Show(Grave,stone,FVector(.85,.67,.53)*scale,ink(0x79817c),ink(0x0d1523),rot);
            if(wide)bankLife.Add({foot-up*.2,scale*1.19f,yaw,Reed});
            else Show(chance(.48f)?MarshRush:FenStalk,foot-up*.2,scale*1.19,silk,black,rot);
            if(chance(.42f)){
                // Keep roots attached to actual trees. A half-buried root on
                // its own used to look like a row of broken fence stakes.
                Show(MarshRush,stone+up*.16,scale*.94,ink(0xc4d6a9),black,rot);
                if(quality)Show(Lily,p+up*.07,scale*.79,silk,black,rot);
            }
        }else if(sample.road>2.62f){
            const bool fringe=d<4.6f;
            if(fringe||chance(.38f)){
                constexpr int fern[]={0xb5bd62,0xa4c872,0xd2844c,0xed8e48,0x9ca873,0xb489ae};
                const auto tone=wide?ink(fern[biome]):orchard?ink(0xff9d72):ink(0x96b99e);
                Show(Mire,foot+up*.045,scale*(fringe?1.17:.78),tone,black,rot);
                if(wide&&chance(.31f))bankLife.Add({foot,.56f*scale,yaw,Reed});
                if(wide&&fringe&&chance(.62f))bankLife.Add({foot,.68f*scale,yaw,Reed});
                else if(fringe&&chance(.37f))Show(MarshRush,foot,.68*scale,silk,black,rot);
                if(quality&&chance(.14f)){
                    const auto cluster=foot+FVector(.42,.13,.08);
                    Show(orchard?MarshOrchid:MarshCap,cluster,scale*.71,silk,black,rot);
                    Show(Glimmer,cluster+up*.24,1.29,ink(orchard?0xe18e31:0x1aa779,.34f));
                }
            }
        }else if(quality&&chance(.39f)){
            // Fragments of the ruined road, fading into the mud.
            for(int k=0;k<4;++k){
                const auto tile=foot+FVector(draw(-1,1),draw(-1,1),.011+.004*k);
                if(wide){
                    const auto hue=ink(biome==Peat?0x4c3138:biome==Hamlet?0x91512e:biome==Weald?0x686341:0x806142);
                    Show(Needle,tile,FVector(draw(.14f,.43f),draw(.072f,.17f),1),hue,black,spin(draw(0,180)));
                }else Show(Disc,tile,FVector(draw(.14f,.64f),draw(.1f,.29f),1),ink(k?0x6b5940:0x96845a),black,spin(draw(0,180)));
            }
        }
    }
    // The gold route uses firelight instead of pavement. Side paths grow
    // blue mushroom clusters. No static chevrons or painted perimeter discs.
    for(int i=0;i<map.spanCount;++i){
        if(i>=30&&i<34)continue;
        const auto& edge=map.spans[i];
        FVector a=pt(map.node[edge.a]),b=pt(map.node[edge.b]);
        const FVector axis=(b-a).GetSafeNormal(),left(-axis.Y,axis.X,0);
        const int count=FMath::Max(1,int((b-a).Size()/8));
        for(int j=0;j<count;++j){
            const auto sign=(i+j)%2?1:-1;
            const auto p=a+(b-a)*((j+.42)/count)+left*sign*(edge.radius*.64)+up*(-.11);
            if(i<12){
                Show(MarshLantern,p,1,silk,black,spin(float(axis.Rotation().Yaw)+(sign>0?180:0)));
                if(wide)bankLife.Add({p+up*1.43-left*.45*sign,1,0,Candle});
                else Show(Glimmer,p+up*1.43-left*.45*sign,1.93,ink(0xffbb56,.62f));
                Show(Glimmer,p+up*.14,3.54,ink(0xff912a,.46f));
            }else{
                Show(MarshCap,p,1.13,silk);
                Show(Glimmer,p+up*.28,1.91,ink(0x24e1d2,.35f));
            }
        }
    }
    for(int j=0;j<supplyCount(r.act);++j){
        const FVector p=pt(supplyAt(r.act,j));
        for(int n=0;n<5;++n)Show(MarshRush,p+radial(2.35f+n*.42f,1.f)-up*.16,1.12,silk,black,spin(73*n));
        Show(MarshOrchid,p+FVector(.22,.65,-.02),.85,silk);
    }
    // The drowned keeper's stilt house. Cast shadows accent the scale of the
    // building, with the bridge and fire baskets sheltering the starting shore.
    auto haven=pt(map.sites[0].p);
    const auto& walls=map.solids[0];
    const auto hut=pt(walls.p)-up*.24;
    const auto front=pt(walls.axis);
    auto portal=[&](int first,auto mesh,double size,double h){
        const auto& post=map.solids[first];
        const FVector center=.5*(pt(post.p)+pt(map.solids[first+1].p));
        Show(mesh,center+up*h,size,silk,black,pt(post.axis).Rotation());
    };
    if(wide)shadeBank(hut,5.41f,5.16f,.74f);
    else Show(Disc,hut-up*.011,FVector(4.4,4.3,1),pool);
    Show(MarshLodge,hut,1.36,silk,ink(0x0a0a13),front.Rotation());
    Show(Glimmer,hut-front*2.86+up*1.96,3.4,ink(0xffa53f,.55f));
    for(int k=0;k<9;++k)Show(Ray,haven+FVector(-.81*k,.2*k,-.052+.002*k),FVector(.76,3.5,1),wood*(.77f+.18f*(k%3)),black,spin(-14));
    for(int side:{-1,1}){
        Show(Brazier,haven+FVector(2,3.4*side,-.14),.78,silk);
        Show(MarshRoot,haven+FVector(4,10.8*side,-.13),1.35,silk,black,spin(side*62));
    }
    // One ruined monument per clearing; keep the combat centre open.
    for(int site=1;site<=3;++site){
        const auto center=pt(map.sites[site].p);
        for(int i=0;i<6;++i){
            const auto lamp=marchLamp(r,site,i);
            Show(Spire,lamp-up*.09,FVector(.38,.38,.17),ink(0xcaa777));
        }
        if(site==1){
            portal(1,WatchTower,.84,-.84);
        }
        for(int sign:{-1,1})for(int j=0;j<5;++j){
            // The silhouette of the forest and the ruins stays on the far
            // side of the bank. Never cross another road or a forking path.
            const auto foot=center+FVector(9.2-j*3.25,sign*(map.sites[site].radius+2.25+.23*j),-.46);
            if(!still(foot,1.6f)|| (site==1&&(foot-pt(map.solids[1].p)).Size()<5))continue;
            if(site==1)Show(j%2?Snag:Willow,foot,.82,silk,black,spin(j*31));
            if(site==2)Show(Ruin,foot,.64+j*.096,ink(0xdbd39f),black,spin(sign*84));
            if(site==3)Show(j%2?FenGrave:MarshRoot,foot,.98,silk,black,spin(sign*56));
        }
    }
    int jamb=3;
    for(int site:{6,7}){
        const bool open=dungeon(r.act,site);
        const auto end=pt(map.sites[site].p);
        if(!open){
            for(int j=0;j<7;++j)Show(MarshRoot,end+radial(j*.86f,4.2f)-up*.19,1.03,silk,black,spin(j*41));
            continue;
        }
        portal(jamb+2,MarshGate,1.1,-.11);jamb+=4;
        if(site==7)for(int n=0;n<3;++n){
            const auto trap=pt(cryptTrap(r.act,n));
            for(int j=-3;j<=3;++j)Show(Ray,trap+FVector(0,j*.29,-.036),FVector(2.1-.09*j*j,.1,1),lichen);
        }
    }
    for(int j=0;j<14;++j){
        const auto side=radial(j*.41f,wide?map.sites[5].radius+1.85f:16.85f);
        const auto orchard=pt(map.sites[5].p)+side;
        if(still(orchard,1.2f))Show(Snag,orchard-up*.41,1.19,ink(0xffba81),black,spin(77*j));
        Show(MarshOrchid,orchard*.96+pt(map.sites[5].p)*.04-up*(wide?.53:0.),1.38,silk);
        const auto stone=pt(map.sites[8].p)+side-up*.2;
        if(!still(stone,1.18f))continue;
        Show(FenGrave,stone,1.44,silk,black,spin(83*j));
        Show(MarshRush,stone+up*.11,1.12,silk,black,spin(j*31));
    }
    for(int sign:{-1,1}){
        for(int j=0;j<3;++j){
            const auto p=pt(Portcullis)+FVector(0,sign*(GateHalfWidth+2+j*4),-.23);
            Show(Rampart,p,FVector(.91,.68,.49),ink(0xbaabab));
            Show(Standard,p+up*2.55,.84,silk,black,spin(21*sign));
        }
        Show(Keep,pt(Portcullis)+FVector(0,sign*13.42,-2.66),.63,ink(0x7c748a));
    }
    const auto throne=pt(map.sites[4].p);
    Show(Rift,throne-up*.05,FVector(.76,.76,1),ink(0xab6a46),ink(0x241628));
    Show(Archway,throne+FVector(17.85,0,-.5),2.35,ink(0xffd292));
    Show(Keep,throne+FVector(24,0,-3.42),1.25,ink(0x4c425c),ink(0x251d36));
    for(int j=-9;j<=9;++j){
        auto p=throne+radial(j*.247f,18.4f)-up*.4;
        if(!still(p,1.1f))continue;
        Show(Ruin,p,.93,ink(0xb29689),black,spin(91.f*j));
        if(j%2)Show(Brazier,p+up*.7,1.33,silk);
    }
    loam->CreateMeshSection(0,vertices,indices,{},uv,pigments,{},false);
}
