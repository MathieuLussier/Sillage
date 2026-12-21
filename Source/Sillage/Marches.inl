// The Amber Marches. Every causeway and island follows the same capsule or
// disk as onTrail(r.act,). All positions are world-space metres. The walking plane
// stays at z=0 so the controller's screen-to-ground ray remains exact.
// Place the six lamps in the spaces BETWEEN the actual road mouths.
// Both the fixed plinths and their animated flames use these bearings.
static FVector marchLamp(const flight::Run& r,int site,int index){
    constexpr float degrees[][6]={
        {-161,-108,-63,-14,54,123},
        {-127,-94,-53,18,87,121},
        {-152,-112,-51,42,76,131}
    };
    return pt(flight::land(r.act).sites[site].p)+radial(degrees[site-1][index]*(UE_PI/180.f),flight::actRadius(site)+.37f);
}

#include "FenAtmosphere.h"
#include "Wetlands.inl"
#include "LivingFen.inl"
void FWindStage::Marches(const flight::Run& r)
{
    using namespace flight;
    bankLife.Reset();wetPrints.Reset();outerBank6.Reset();
    skyGain=FVector4(1,1,1,1);
    lastPrint=pt(r.p);leftFoot=false;outdoors=1;
    if(wildFen(r.act)){Wetlands(r);return;}
    const FVector up=FVector::UpVector;
    const C bronze=ink(0x986440), chalk=ink(0xb1a378), basalt=ink(0x223644);
    const C clay=ink(0x59484a), slate=ink(0x47616a);
    FRandomStream wind(r.seed^0x749c3a);
    auto range=[&](float a,float b){return wind.FRandRange(a,b);};
    auto wet=[&](FVector p,float room){
        return !onTrail(r.act,{float(p.X),float(p.Y)},-room);
    };
    // Keep rocks, grass and rubble off every adjacent pavement, including
    // where a spur enters a different road's scenery band.
    constexpr double apron[SiteCount]={7.07,5.47,10.34,6.25,15.70,2.1,5.59,5.46,4.94};
    auto paved=[&](FVector point,double pad){
        point.Z=0;
        for(int i=0;i<SiteCount;++i){
            if((pt(land(r.act).sites[i].p)-point).SizeSquared()<FMath::Square(apron[i]+pad))return true;
        }
        for(const auto& road:land(r.act).paths){
            const FVector a=pt(land(r.act).sites[road.a].p),axis=pt(land(r.act).sites[road.b].p)-a;
            const double t=FMath::Clamp(FVector::DotProduct(point-a,axis)/axis.SizeSquared(),0.,1.);
            const double halfWidth=(road.a<4&&road.b<=4?2.75:1.4)+pad;
            if((point-a-axis*t).SizeSquared()<halfWidth*halfWidth)return true;
        }
        return false;
    };
    auto plate=[&](FVector p,double l,double w,float yaw,C pigment){
        Show(Ray,p,FVector(l,w,1),pigment,black,spin(yaw));
    };

    // A flooded forest floor, only forty centimetres below the walking plane.
    // Dark stems behind the first row recede into a blue-grey mist.
    plate(-up*.79,480,480,0,ink(0x102637));
    for(int x=-5;x<=5;++x)for(int y=-3;y<=3;++y)
        Show(FenWater,FVector(x*16,y*16,-.63),1,silk);
    const float spacing=quality==0?5.6f:4.25f;
    for(float x=-82;x<84;x+=spacing)for(float y=-53;y<54;y+=spacing){
        const FVector p(x+range(-1.7f,1.7f),y+range(-1.7f,1.7f),-.6);
        if(!wet(p,.86f))continue;
        const float tall=range(.65f,1.32f);
        const bool room=wet(p,2.2f)&&wet(p+FVector(tall*2.1,0,0),2.55f)&&wet(p+FVector(tall*4.9,0,0),2.5f);
        if(room&&range(0,1)<.78f){
            const bool living=range(0,1)<(x<8?.72f:.28f);
            Show(living?Willow:Snag,p,tall,ink(0xb5e3de),ink(0x0b1627),spin(range(0,360)));
            Show(Disc,p+up*.066,FVector(1.92,1.57,1)*tall,ink(0x122633));
        }else if(!wet(p,4.f)){
            const bool pads=tall>1.f&&quality;
            Show(pads?FenReef:Lily,p+up*.064,tall,pads?silk:ink(0xb1e8d8),black,spin(range(0,360)));
            if(quality&&range(0,1)<.7f)Show(Sedge,p+FVector(.56,.6,.14),1.4,silk);
        }
    }
    wind.Initialize(r.seed^0x81452);
    // Stagger z for intersections of coplanar rings, in the same order for
    // every client and quality level. The thin brass lip marks the exact edge.
    auto foundation=[&](int id,FVector center,float length,float radius,float yaw,C top){
        auto deck=[&](double z,float border,C pigment){
            const auto p=center+up*(z+.00048*id);
            if(length>0)plate(p,length,2*(radius+border),yaw,pigment);
            else Show(Disc,p,FVector(radius+border,radius+border,1),pigment);
        };
        deck(-.59,.62f,ink(0x255153));
        deck(-.53,.39f,ink(0x18323e));
        deck(-.41,.28f,ink(0x214044));
        deck(-.29,.19f,ink(0x34514a));
        deck(-.21,.07f,ink(0x46614c));
        deck(-.18,-.06f,top);
    };
    int pathId=0;
    for(const auto& path:land(r.act).paths){
        const FVector a=pt(land(r.act).sites[path.a].p),b=pt(land(r.act).sites[path.b].p);
        foundation(pathId++,(a+b)*.5,float((b-a).Size()),path.radius,float((b-a).Rotation().Yaw),ink(0x263e40));
    }
    // A washed-out millrace. Its two elbows are broad enough to turn
    // around on. No brass rim, torches, arrows or map link on this spur.
    for(int j=1;j<4;++j){
        const FVector a=pt(Backwater[j-1]),b=pt(Backwater[j]);
        const auto axis=(b-a).GetSafeNormal(),normal=FVector(-axis.Y,axis.X,0);
        const float yaw=float(axis.Rotation().Yaw);
        const double n=(b-a).Size();
        for(int layer=0;layer<4;++layer){
            const auto lift=up*(-1.94+layer*.548+j*.004);
            const auto stone=layer==3?ink(0x374944):ink(0x1a303b);
            const double rad=FordRadius+(3-layer)*.26;
            plate((a+b)*.5+lift,n,rad*2,yaw,stone);
            Show(Disc,b+lift,rad,stone);
        }
        for(int k=0;k<int(n);++k){
            const auto step=a+axis*(k+.58)-up*(.17+.006*(k%3));
            plate(step+normal*(.25*FMath::Sin(float(k))),.97,2.74+.58*FMath::Cos(float(k)),yaw+2*k%7,
                k%3?ink(0x50635a):ink(0x646855));
            if(k%3==1)Show(Moss,step+normal*1.31,.84,ink(0xb5ac61),black,spin(k*31));
            if(k%2==0)Show(Grave,step-normal*2.12-up*.75,FVector(.72,.92,.62),slate,black,spin(32*k));
        }
    }
    constexpr int grass[SiteCount]={0x283c41,0x25373b,0x20373d,0x2c343e,0x282338,0x393441,0x253740,0x24253b,0x363044};
    for(int i=0;i<SiteCount;++i){
        const auto& site=land(r.act).sites[i];
        foundation(pathId+i,pt(site.p),0,site.radius,0,ink(grass[i]));
        Show(Winter,pt(site.p)-up*(.154-.001*i),FVector(.043*site.radius,.043*site.radius,1),
            ink(grass[i],1.37f),ink(0x1a2628),spin(51.f*i));
    }
    // Fractured cliff faces, moss and fire-warmed crowns. Tall objects only
    // grow where their projected tops cannot stand between camera and road.
    auto bank=[&](FVector p,FVector out,int region,int step){
        if(!wet(p+out*.15f,0))return;
        const float facing=float(out.Rotation().Yaw);
        const float h=range(.36f,.83f);
        Show(Grave,p+out*.24-up*.43,FVector(.69,1.06,h),ink(0x69878a),ink(0x0b1325),spin(facing+23));
        const bool rush=region!=4&&(step+region)%(quality?3:7)==1;
        Show(rush?FenStalk:Sedge,p-out*.16-up*.16,range(.68f,1.33f),
             rush?ink(0xc5e3bf):ink(0xbdcebc),black,spin(facing+29));
        if(quality||step%3==0)Show(Mire,p-out*1.01-up*.142,.72,ink(0xaeceb7),black,spin(facing));
        if(step%3==0&&wet(p+out*1.7,.84f)){
            const bool lotus=step%(quality?9:21)==0;
            Show(lotus?FenReef:Lily,p+out*1.76-up*.55,.74,silk,black,spin(facing+31));
        }
        if(step%4||region==4)return;
        auto foot=p+out*1.22;
        if(!wet(foot,.72f))return;
        const float k=range(.61f,1.06f);
        if(wet(foot+FVector(k*2.27,0,0),1.9f*k)&&wet(foot+FVector(k*4.8,0,0),2.3f*k))
            Show(step%8||region==7?Snag:Willow,foot-up*.58,k,silk,black,spin(range(0,360)));
        else Show(FenGrave,foot-up*.56,.78,ink(0x96aba7),black,FRotator(-7,facing,9));
    };
    for(int i=0;i<SiteCount;++i){
        const auto& site=land(r.act).sites[i];
        const int pieces=FMath::CeilToInt(site.radius*3.35f);
        for(int j=0;j<pieces;++j){
            const auto normal=radial(j*UE_TWO_PI/pieces,1);
            bank(pt(site.p)+normal*site.radius,normal,i,j);
        }
    }
    for(const auto& path:land(r.act).paths){
        const FVector a=pt(land(r.act).sites[path.a].p),b=pt(land(r.act).sites[path.b].p);
        const FVector d=(b-a).GetSafeNormal(),normal(-d.Y,d.X,0);
        int n=FMath::CeilToInt(float((b-a).Size())*.55f);
        for(int j=1;j<n;++j)for(int hand:{-1,1})
            bank(a+(b-a)*(double(j)/n)+normal*(path.radius*hand),normal*hand,path.b,j);
    }

    // The old highway is paved in two colours of limestone with a gilded
    // guide. The side routes are darker, irregular stepping stones. Preserve
    // this distinction even on the lowest preset or without colour vision.
    pathId=0;
    for(const auto& path:land(r.act).paths){
        const bool highway=path.a<4&&path.b<=4;
        const auto& from=land(r.act).sites[path.a];
        const auto& to=land(r.act).sites[path.b];
        const FVector a=pt(from.p),b=pt(to.p);
        const FVector d=(b-a).GetSafeNormal(),side(-d.Y,d.X,0);
        const float yaw=float(d.Rotation().Yaw);
        const double length=(b-a).Size(),wide=highway?4.65:2.23;
        const double depth=-.132+pathId++*.0013;
        const FVector mid=(a+b)*.5+up*depth;
        const C road=highway?clay:slate;
        // Tuck the last full row beneath the round apron. A squared-off
        // road that stops at the island radius leaves a visible strip of grass.
        constexpr double inset[SiteCount]={4.6,3.32,8.24,4.1,13.28,1.38,0,3.74,3.04};
        const double begin=inset[path.a],end=length-inset[path.b];
        if(highway)plate(mid,length,wide+.78,yaw,ink(0x513e3e));
        else plate(a+d*((begin+end)*.5)+up*depth,end-begin,wide+.52,yaw,ink(0x243d44));
        if(highway)for(int s:{-1,1}){
            const auto trim=mid+side*(s*(wide*.5+.22));
            plate(trim+up*.001,length,.116,yaw,bronze);
            plate(trim+up*.001+side*(s*.10),length,.036,yaw,chalk);
        }
        const int n=FMath::Max(2,FMath::CeilToInt(float(end-begin)*(highway?1.19f:.92f)));
        const double stepLength=(end-begin)/n;
        for(int j=0;j<n;++j){
            const auto p=a+d*(begin+stepLength*(j+.5))+up*(depth+.003);
            const int columns=highway?3+(j%2):2;
            double y=-wide*.5;
            for(int k=0;k<columns;++k){
                const double span=k==columns-1?wide*.5-y:wide/columns*range(.78f,1.18f);
                const auto tile=p+side*(y+span*.5);
                const auto shade=road*range(.72f,1.17f)+ink(0x213538);
                plate(tile,stepLength-.039,span-.049,yaw,shade);
                if(quality>0)plate(tile+d*(.45*stepLength)+up*.0004,.044,span-.077,yaw,shade*1.24f);
                y+=span;
            }
            // Inlays end before each curved border, even on the shortest road.
            const double along=begin+stepLength*(j+.5);
            if(j%4==2&&along>apron[path.a]+.79&&length-along>apron[path.b]+.79){
                const auto rune=p+up*.025;
                if(highway){
                    for(int s:{-1,1}){
                        plate(rune+side*(s*.34),.91,.134,yaw-51*s,ink(0xffc675));
                        plate(rune+side*(s*.34)-d*.28,.91,.065,yaw-51*s,bronze);
                    }
                }else Show(Needle,rune,FVector(.36,.16,1),ink(0x78d4c0),black,spin(yaw));
            }
            if(quality>0||j%2==0)for(int s:{-1,1}){
                const auto base=p+side*(s*range(float(wide)*.5f+.52f,path.radius-.41f));
                if(paved(base,.53))continue;
                if(j%3)Show(Moss,base,range(.48f,1.09f),j%4?ink(0xa7d09e):ink(0xffce76),black,spin(j*37.f));
                else if((base-a).Size()>from.radius*.62&&(base-b).Size()>to.radius*.62)
                    Show(Grave,base,FVector(.49,.35,.29),ink(0x86939f),black,spin(yaw));
            }
        }
        for(int s:{-1,1}){
            const auto foot=mid+side*(s*(path.radius-.72))-d*(path.b==4?2.8:0.);
            if(path.b==4||paved(foot,.87))continue;
            Show(Disc,foot+up*.051,FVector(.84,.61,1),basalt);
            if(highway){
                Show(Brazier,foot,.79,silk);
                Show(Standard,foot+d*1.44,.73,silk,black,spin(yaw));
            }else Show(Obelisk,foot,.4,ink(0xacebd5));
        }
    }

    // Broken graves face the causeway. Keep cover and the action plane separate.
    for(int site=0;site<SiteCount;++site){
        const auto& l=land(r.act).sites[site];
        FRandomStream scatter(r.seed+site*277);
        for(int k=0;k<(quality?44:17);++k){
            float a=scatter.FRand()*UE_TWO_PI;
            auto p=pt(l.p)+radial(a,l.radius*scatter.FRandRange(.49f,.94f));
            if(paved(p,.62))continue;
            Show(Mire,p-up*(.14+double(k)*.0002),scatter.FRandRange(.56f,1.16f),silk,black,spin(133*k));
            if(k%6==1)Show(Sedge,p-up*.12,.82,silk,black,spin(k*37));
            if(k%10==0&&site!=4){
                Show(FenGrave,p-up*.21,.77,ink(0xadc2c4),black,FRotator(-8,scatter.FRandRange(-38,38),12));
                Show(Glimmer,p+up*.84,1.43,ink(0x34dbb9,.45f));
            }
        }
    }
    // Inlays mark the first approach. Only the crypt requires holding ground.
    auto mosaic=[&](int index,float radius,int rays,C body,C trim){
        const FVector center=pt(land(r.act).sites[index].p);
        Show(Disc,center-up*.081,radius+.42,basalt);
        Show(Disc,center-up*.073,radius,body);
        Show(Edge,center-up*.061,radius+.18,trim);
        Show(Edge,center-up*.06,radius*.92,trim*.72f);
        for(int i=0;i<rays;++i){
            const float a=i*UE_TWO_PI/rays;
            const auto axis=radial(a,1);
            const auto rot=spin(a*57.29578f);
            // Separate tesserae in depth, including the central overlap.
            const double width=FMath::Min(.168,1.96/rays)*radius;
            Show(Needle,center+axis*(radius*.57)-up*(i%2?.056:.052),FVector(.34*radius,width,1),
                i%2?body*1.42f:body*.81f,black,rot);
            Show(Needle,center+axis*(radius*.83)-up*.049,FVector(.079*radius,.14,1),trim,black,rot);
            if(quality){
                const auto bar=center+axis*(radius*.596)-up*.048;
                Show(Needle,bar,FVector(.17*radius,.047,1),i%2?trim*.42f:body*1.6f,black,rot);
            }
        }
        Show(Seal,center-up*.046,radius*.42,body*.73f);
        Show(Edge,center-up*.045,radius*.76,body*.72f);
        Show(Disc,center-up*.041,radius*.33,body*.63f);
        Show(Edge,center-up*.036,radius*.33,trim);
        Show(Seal,center-up*.031,radius*.25,trim*.91f);
    };
    mosaic(0,6.65f,16,ink(0x446364),ink(0xe2b157));
    for(int i=1;i<=3;++i){
        const C surface[]={black,ink(0x6b5945),ink(0x456059),ink(0x515465)};
        mosaic(i,i==1?4.7f:i==2?3.85f:5.45f,8+4*i,surface[i],ink(0xdaa860));
        for(int j=0;j<6;++j){
            const auto p=marchLamp(r,i,j);
            Show(Disc,p-up*.029,FVector(.54,.47,1),basalt);
            Show(Spire,p-up*.06,FVector(.39,.39,.17),chalk);
        }
    }
    // The watch: warm braziers and an old rectangular parade ground.
    // The road was surveyed from an old meridian court. The colonnades
    // break on the axes of the gold road, keeping the centre open.
    const auto watch=pt(land(r.act).sites[1].p),crossing=pt(land(r.act).sites[2].p),ramp=pt(land(r.act).sites[3].p);
    // A circular threshold for each real exit. The legacy Bastion mesh
    // contains a four-way street and created phantom paths on the island.
    for(int id:{1,3}){
        const auto centre=pt(land(r.act).sites[id].p);
        const float radius=float(apron[id]);
        Show(Disc,centre-up*.092,radius,basalt);
        Show(Edge,centre-up*.091,radius-.08,bronze);
        for(int k=0;k<36;++k){
            const float a=k*UE_PI/18;
            const auto block=centre+radial(a,radius-.26f)-up*.085;
            plate(block,.26,radius*.145,a*57.29578f,k%3?slate:chalk);
        }
    }
    const C lapis=ink(0x30485d),ivory=ink(0xd1b17a);
    Show(Disc,crossing-up*.111,10.34,ink(0x3c4e59));
    Show(Disc,crossing-up*.108,9.85,lapis);
    Show(Edge,crossing-up*.101,10.18,bronze);
    Show(Edge,crossing-up*.099,9.66,ivory);
    Show(Edge,crossing-up*.094,6.84,bronze);
    for(int k=0;k<48;++k){
        const float a=k*UE_TWO_PI/48.f;
        const bool hour=(k%4)==0;
        const auto axis=radial(a,1);
        const auto spoke=crossing+axis*(hour?8.28:9.24);
        plate(spoke-up*.086,hour?2.44:.49,hour?.094:.061,a*57.29578f,hour?bronze:ivory);
        if(hour){
            Show(Disc,spoke-up*.078,.32,basalt);
            Show(Edge,spoke-up*.074,.31,bronze);
            Show(Needle,spoke-up*.061,FVector(.21,.12,1),ivory,black,spin(45+a*57.29578f));
        }
    }
    for(int hand:{-1,1}){
        for(int k=-2;k<=2;++k){
            const float a=hand*(UE_PI*.5f+.258f*k);
            const auto axis=radial(a,1);
            const auto foot=crossing+axis*13.68-up*.21;
            if(!wet(foot+axis*1.7,.2f))continue;
            const float yaw=a*57.29578f;
            Show(Disc,foot+up*.11,1.16,basalt);
            Show(Ruin,foot,FVector(.9,.9,.48+.21*(k+2)),ink(0xc1a788),black,spin(yaw));
            Show(Spire,foot+axis*.81,FVector(.68,.68,.29+.055*(k+2)),ivory,black,spin(yaw));
            if(k%2==0)Show(Archway,foot+axis*1.86-up*.66,1.13,ink(0xcbbaa1),black,spin(yaw));
        }
    }
    for(int s:{-1,1}){
        for(int hand:{-1,1}){
            const bool fork=s==1&&hand==-1;
            auto post=watch+FVector(fork?9.9:s*7.1,fork?-4.7:hand*6.64,-.09);
            if(!paved(post,1.02)){
                Show(Disc,post+FVector(-.31,.29,.053),FVector(1.01,.63,1),ink(0x2e3037),black,spin(-29));
                Show(Brazier,post,.69,silk);
                Show(Standard,post+FVector(-.55*s,.77*hand,0),.51,silk,black,spin(s*18.f));
            }
            if(s<0){
                const auto flank=ramp+FVector(-9.31,hand*8.35,-.26);
                Show(Ruin,flank,FVector(.82,1,.41),ink(0xb59286),black,spin(-hand*38.f));
            }
        }
        const auto footing=pt(Portcullis)+FVector(0,s*(WallSpan-1.08),-2.82);
        Show(Keep,footing,.55,ink(0x98949b),ink(0x242133),spin(24*s));
        for(int n=0;n<3;++n){
            const auto block=pt(Portcullis)+FVector(0,s*(GateHalfWidth+2+n*4),-.16);
            Show(Rampart,block-up*2.86,FVector(.89,.668,.55),slate);
            Show(Rampart,block,FVector(.88,.667,n==0?.53:n==1?.42:.61),ink(0xb3a097));
            if(n!=1)Show(Standard,block+up*(n?2.84:2.31),.85,silk,black,spin(s*12));
            if(n==0)Show(Brazier,block+FVector(-.58,-s*1.21,1.87),.69,silk);
        }
    }
    // Ruined cloister in the willows.
    for(int sign:{-1,1}){
        // Leave the orchard spur clear in projection, including the arch crown.
        const auto wood=watch+FVector(sign>0?10.4:4,sign*10.9,-.17);
        for(int j=0;j<4;++j){
            const auto base=wood+FVector(2.75*j-5.6,sign*(.88*j),-.11*j);
            if((sign<0&&j>=2)||paved(base,1.33))continue; // Keep the inside of the bend visible.
            Show(Ruin,base,FVector(.72,.86,.42+j*.16),ink(0xbaa193),black,spin(sign*13*j));
            if(sign>0&&(j==1||j==3))Show(Snag,base+FVector(.45,sign*1.4,-.32),.57+.094*j,
                silk,black,spin(73*j));
            if(j==0||(sign>0&&j==2))Show(Archway,base+FVector(.7,sign*1.16,-.68),.91,ink(0xffce95),black,spin(92));
        }
        for(int k=0;k<(quality?27:9);++k){
            const auto base=watch+FVector(range(-8.f,8.f),sign*range(5.42f,10.3f),-.089);
            if(paved(base,1.03))continue;
            Show(Moss,base,range(.53f,1.23f),ink(k%3?0x648557:0x327767),black,spin(43*k));
            if(k%5==0)Show(Grave,base-up*.26,FVector(.44,.32,.39),ink(0xbba78e),black,spin(k*72));
        }
    }
    // A circle of amber lanterns frames the first fork and a series of
    // receding towers draws the eye from the quay to the cliff-top gate.
    const FVector quay=pt(land(r.act).sites[0].p);
    for(int sign:{-1,1}){
        const auto foot=quay+FVector(5.64,sign*8.62,-.11);
        Show(Brazier,foot,.94,silk);
        Show(Standard,foot+FVector(.64,sign*1.24,0),.78,silk,black,spin(-14));
        Show(Grave,foot+FVector(-.78,sign*1.16,-.21),.84,slate);
        const auto tree=quay+FVector(2.95,sign*14.6,-1.2);
        Show(Willow,tree,1.34,silk,black,spin(43.f*sign));
        Show(Grave,tree-up*1.07,FVector(2.04,2,1.76),ink(0x788b89));
        Show(Keep,quay+FVector(10.4,sign*16.7,-2.38),.42,ink(0xb7b6c6),ink(0x243246));
        Show(Rampart,quay+FVector(10.8,sign*20.6,-2.54),1.2,ink(0x978998));
    }
    // The northern orchard, the reliquary and the open-air crypt each have
    // distinct ground language so a room is identifiable without a HUD.
    const auto orchard=pt(land(r.act).sites[5].p);
    Show(Rift,orchard-up*.061,FVector(.51,.51,1),ink(0xedac5a));
    // A trail of windblown leaves climbs the broken stairs beyond the red wall.
    const auto pathIn=orchard-watch;
    for(int i=0;i<53;++i){
        const float k=(i+.5f)/53.f;
        const auto spot=watch+pathIn*k+FVector(1.4*FMath::Sin(k*11)+range(-.7f,.7f),0,.021);
        if(k<.22f||k>.68f||paved(spot,-.59))continue;
        Show(Needle,spot,FVector(.154,.066,1),ink(i%2?0xd6631c:0xef9b38),black,spin(i*71.f));
    }
    for(int i=0;i<8;++i){
        const auto top=orchard+FVector(7.4+i*.69,-1.35,-.14+i*.14);
        Show(Ray,top+up*.19,FVector(.74,3.16,1),ink(0xa78c78));
        for(int sign:{-1,1})Show(Grave,top+FVector(0,sign*2,-.31),FVector(.61,.49,.56),slate,black,spin(i*65.f));
    }
    Show(Briar,orchard+FVector(11.5,-1.35,.74),.73,silk);
    Show(Snag,orchard+FVector(10.59,8.1,-1.5),1.54,ink(0xf2ceba),black,spin(27));
    Show(Snag,orchard+FVector(6.4,11.3,-1.12),1.09,ink(0xe5b5d4),black);
    // Two matching stones, one worn flat: the only trace of the mill path.
    for(int sign:{-1,1}){
        const auto lintel=pt(Backwater[0])+FVector(sign*2.67,-3,-.32);
        Show(Ruin,lintel,FVector(.81,.71,sign>0?.7:.28),ink(0xaa9b81),black,spin(93));
        Show(Moss,lintel+up*.2,1.31,ink(0xc09651));
    }
    const auto vault=pt(land(r.act).sites[6].p);
    mosaic(6,5.17f,8,ink(0x365961),ink(0x8cd5bd));
    for(int s:{-1,1}){
        Show(Spire,vault+FVector(5.4,s*8.8,-.35),FVector(.55,.55,.31),silk);
        Show(Archway,vault+FVector(s*4.21,-10.82,-1.4),1.02,silk,black,spin(-90));
    }
    if(drownedVault(r.act))for(int j=0;j<8;++j){
        const float a=j*UE_PI/4;
        const auto post=vault+radial(a,9.54f);
        if(!paved(post,1.5)&&j!=4&&j!=5)Show(j%2?Ruin:Archway,post-up*.17,.79,ink(0x6b829e),black,spin(45*j));
    }
    const auto well=pt(land(r.act).sites[7].p);
    mosaic(7,5.04f,12,ink(0x24354c),ink(0x6c99aa));
    Show(Crypt,well-up*.065,FVector(.68,.68,1),ink(0x70cbde));
    for(int j=0;j<12;++j){
        const float a=j*UE_PI/6;
        const auto axis=radial(a,1);
        const auto p=well+axis*14.16-up*.14;
        if(paved(p,1.68))continue;
        if(j<=3)Show(Archway,p,.97,ink(0x98c5ec),black,FRotator(5,a*57.29578f,2*j));
        else Show(Ruin,p,1.16,ink(0xbfcadf),black,spin(41.f*j));
        Show(Grave,p+axis*1.11-up*.2,1.25,ink(0x949bc7),black,spin(31.f*j));
    }
    for(int j=0;j<3;++j){
        const auto p=pt(cryptTrap(r.act,j));
        Show(Disc,p-up*.044,1.17,ash);
        Show(Edge,p-up*.04,1.19,bronze);
        for(int s=-3;s<=3;++s)plate(p+FVector(0,s*.29,-.031),1.99-.083*s*s,.087,0,slate);
    }
    const auto spears=pt(land(r.act).sites[8].p);
    mosaic(8,4.52f,9,ink(0x424154),ink(0x988978));
    for(int j=0;j<11;++j){
        const float a=(j-5)*.204f;
        const auto p=spears+radial(a,10.91f);
        Show(Grave,p-up*.51,1.48,slate,black,spin(j*36.f));
        Show(GreatBlade,p+up*range(1.17f,3.09f),range(2.45f,3.6f),silk,black,FRotator(161,j*31,9));
    }

    // The final dais is embedded in the cliff. Follow radial cracks to the
    // broken crown, leaving the entry causeway entirely unobstructed.
    const auto crown=pt(land(r.act).sites[4].p);
    mosaic(4,15.28f,28,ink(0x4e414e),ink(0xb98650));
    Show(Rift,crown-up*.021,FVector(.76,.76,1),ink(0xb2684a),ink(0x1f1421));
    for(int j=0;j<26;++j){
        const float angle=j*UE_TWO_PI/26;
        if(j>=11&&j<=15)continue;
        Show(Ruin,crown+radial(angle,16.51f)-up*.08,.85,ink(0xb29689),black,spin(91.f*j));
    }
    for(int s:{-1,1}){
        Show(Keep,crown+FVector(17.9,s*8.9,-2.2),.88,ink(0x81869d),ink(0x201b34));
        Show(Keep,crown+FVector(14.1,s*14.54,-2.5),.62,ink(0xb2a49b));
        Show(Rampart,crown+FVector(18.62,s*5.28,-1.86),1.15,ink(0xc8987c));
        for(int j=0;j<5;++j){
            const auto pedestal=crown+radial(s*(.41f+j*.34f),17.5)-up*.32;
            Show(Brazier,pedestal,1.16,silk);
            Show(Standard,pedestal+FVector(.58,s*.98,0),1,silk,black,spin(12.f*s*j));
        }
    }
    Show(Archway,crown+FVector(17.85,0,-.5),2.35,ink(0xffd292));
    Show(Keep,crown+FVector(24,0,-3.42),1.25,ink(0x4c425c),ink(0x251d36));

    // Fallen leaves collect in the lee of each island. They stay below
    // combat footprints and do not consume the spell-effect budget.
    wind.Initialize(r.seed^0xe120);
    for(int i=0;i<SiteCount;++i){
        if(i==7||i==4)continue;
        const auto& site=land(r.act).sites[i];
        for(int j=0;j<(quality==2?21:quality?12:5);++j){
            const FVector drift=pt(site.p)+radial(range(0,UE_TWO_PI),site.radius*range(.49f,.92f));
            if(paved(drift,1.17))continue;
            const C leaf=i==8?ink(0xadb0b0):i==2?ink(0xc8bf62):ink(i==5?0xe98938:0xc69a50);
            for(int k=0;k<(i==5?14:6);++k){
                const auto pos=drift+FVector(range(-.86f,.81f),range(-1.41f,1.2f),-.012+.00045*k);
                Show(Needle,pos,FVector(range(.077f,.245f),range(.036f,.101f),1),
                    leaf*range(.37f,1.15f),black,spin(range(-75,106)));
            }
        }
    }
}

void FWindStage::Beacons(const flight::Run& r,float effects)
{
    using namespace flight;
    const auto& act=r.act;
    const auto up=FVector::UpVector;
    const auto eye=pt(r.p);
    const C lit=ink(0x66ebc6,1.34f),unlit=ink(0x918172),amber=ink(0xffc963,1.54f);
    // The first brazier breaks the lintel. Keep the two solid jambs
    // visible at the exact same anchors without masking the ambush.
    if(wildFen(act)){
        const auto& map=land(act);
        int first=3;
        for(int site:{6,7})if(dungeon(act,site)){
            const auto& post=map.solids[first];
            const auto centre=(pt(post.p)+pt(map.solids[first+1].p))*.5;
            if(AvailableLand(terrainStudy(r))){first+=4;continue;}
            if((centre-eye).SizeSquared()<40*40){
                if(braidedFen(act)){
                    // Each threshold wears the same crest as its inner
                    // reward. Keep the centre of the arch unobstructed.
                    const bool clear=(act.done&(1<<site))!=0;
                    constexpr int hues[]={0x97cafa,0xc0ec80,0x66f4e9,0xff9760};
                    const auto crest=clear?gold:ink(hues[hallFamily(act,site)],1.6f);
                    for(int j=first;j<first+2;++j){
                        const auto anchor=pt(map.solids[j].p,3.12f);
                        Show(clear?Diadem:WardenMask,anchor,.85,silk,crest*.27f,spin(180));
                        Show(Glimmer,anchor,1.95,crest*.39f);
                    }
                }
                if(!hallStep(act,site)){
                    Show(MarshGate,centre-up*.11,1.23,silk,black,pt(post.axis).Rotation());
                    for(int k=first;k<first+2;++k){
                        const auto root=pt(map.solids[k].p);
                        const auto glow=ink(0x72fcdd,1.4f);
                        Show(Cairn,root-up*.22,.72,ink(0x98c5b6),black,pt(post.axis).Rotation());
                        Show(Glimmer,root+up*1.6,3.72,glow*.39f);
                        if(quality)Show(SoulRibbon,root+up*(1.66+.17*FMath::Sin(time*2+k)),FVector(.39,.43,.93),glow,black,spin(117*k));
                    }
                }else for(int k=first;k<first+2;++k){
                    const auto base=pt(map.solids[k].p);
                    Show(Obelisk,base-up*.16,FVector(1.08,1.08,.56),silk,lit*.06f,pt(post.axis).Rotation());
                    Show(Glimmer,base+up*1.49,1.86,lit*.61f);
                }
            }
            first+=4;
        }
    }
    // Swim trails and small rings never share the red attack geometry.
    if(wildFen(act)&&!wideFen(act)&&quality){
        const int wx=FMath::FloorToInt(eye.X/4.),wy=FMath::FloorToInt(eye.Y/4.);
        for(int x=wx-3;x<=wx+4;++x)for(int y=wy-5;y<=wy+5;++y){
            const auto p=FVector(4*x+1.47*FMath::Sin(2.5*y),4*y+.56*FMath::Cos(5.1*x),-.56);
            const float phase=FMath::Frac(time*.22f+.49f*x+.37f*y+220.f);
            const float sun=FMath::Sin(phase*UE_PI);
            const float wind=FMath::Sin(time*1.77f+x*.73f+y);
            const bool water=!onTrail(act,{float(p.X),float(p.Y)},-1.f);
            if(water){
                if(quality>1)Show(Glimmer,p+up*.032,FVector(1.21,3.76,1),ink(0x92ffed,.135f*sun),black,spin(wind*6));
                if((x+y)%3==0)Show(Edge,p+up*.02,FVector(.52,1.03,1)*(.12+phase),ink(0x59cfd0,.51f*sun));
                for(int k=0;k<3;++k)Show(Needle,p+FVector(.22*k,.34*wind+.27*k,.03),
                    FVector(.023,(.23+.17*k)*sun+.04,1),ink(0x73ddd4,(.36f+.15f*k)*sun),black,spin(8*wind));
            }else if((x+3*y)%5==0&&effects>.12f){
                const auto light=p+FVector(1.3*wind,.86*FMath::Sin(2*phase*UE_PI),1.28+sun);
                Show(Glimmer,light,.66,ink(0xffde63,.42f*sun));
                Show(Gem,light,.18,ink(0xffeca6,1.3f*sun));
            }
        }
    }
    // Low ground fog stretches across the inlets. Lantern and moon pools
    // are additive so a silhouette can still occlude a pool of light.
    Show(Glimmer,eye+up*.028,FVector(6.1,5.8,1),ink(0xffdc96,.32f));
    Show(Glimmer,eye+up*.041,2.1,ink(0xc3f6ed,.085f));
    if(quality&&!wideFen(act))for(int x=-2;x<=2;++x)for(int y=-3;y<=3;++y){
        const int a=FMath::FloorToInt(eye.X/8.)+x,b=FMath::FloorToInt(eye.Y/8.)+y;
        float ph=.42f*time+a*2.35f+b*5.62f;
        FVector q(a*8.+2.7*FMath::Sin(ph*.51f),b*8.+2.4*FMath::Cos(ph),.54+.21*FMath::Sin(ph));
        const float strength=onTrail(r.act,{float(q.X),float(q.Y)})?.021f:.091f;
        Show(Glimmer,q,FVector(4.15,10.7,1),ink(0x79d4dc,strength*2.3f),black,spin(17));
        if(strength>.04f){
            Show(Glimmer,q+up*.56,1.3,ink(0x3bffc7,.35f+.21f*FMath::Sin(ph)));
            Show(Gem,q+up*.58,.37,ink(0x84ffdc,2));
        }
    }
    for(int i=1;i<=3;++i)for(int j=0;j<6;++j){
        const auto p=marchLamp(r,i,j);
        if((p-eye).SizeSquared()>470)continue;
        Show(Glimmer,p+up*.014,3.3,ink(0xff993f,.42f));
    }
    // Follow the replicated site flags. Effects do not decide when a road opens.
    const auto door=pt(Portcullis);
    const float lift=act.done&8?1.f-FMath::SmoothStep(0.f,GateLift,act.next[3]):0.f;
    for(int sign:{-1,1}){
        const auto post=door+FVector(0,sign*(GateHalfWidth+.77),0);
        Show(Obelisk,post,FVector(.94,.94,1.18),silk,lift*lit*.08f);
        for(int n=0;n<3;++n){
            const C hue=act.done&(2<<n)?lit:unlit;
            Show(Gem,post+FVector(-.63,0,1.09+.54*n),1.29,hue,hue*.18f);
        }
    }
    if(lift<1)Show(IronGate,door-up*(lift*3.8),1,silk);
    const auto court=pt(land(r.act).sites[2].p);
    if((court-eye).SizeSquared()<29*29){
        for(int j=0;j<12;++j){
            const float a=j*UE_TWO_PI/12;
            const auto stone=court+radial(a,8.28f)+up*.02;
            const bool kindled=act.done&4||act.beat[2]>=2+(j/4)*6+j%4;
            if(kindled)Show(Needle,stone,FVector(.23,.09,1),lit,black,spin(45+a*57.29578f));
        }
    }
    for(int j=0;j<r.nEnemies;++j){
        const auto& foe=r.enemies[j];
        const int site=act.origins[j];
        if(!watchLeader(site,foe.type))continue;
        const auto origin=pt(foe.p);
        if(foe.type==15)Show(Edge,origin+up*.036,1.29,amber*.73f);
        else Show(Diadem,origin+up*(2.72+.13*FMath::Sin(4*time)),.89,silk,amber*.28f,spin(time*45));
        if(site==2){
            Show(Arc,origin+up*.034,1.46,amber*.65f,black,spin(-time*36));
            Show(Edge,origin+up*.035,1.19,amber*.55f);
        }
    }
    for(int j=0;j<r.nEnemies;++j)if(r.enemies[j].type==20&&r.enemies[j].age<2.6f){
        const float age=r.enemies[j].age;
        const auto boss=pt(r.enemies[j].p);
        const float wave=FMath::SmoothStep(0.f,1.26f,age);
        Show(Seal,boss+up*.14,1.43+wave*4.8,amber*(1-.35f*wave),black,spin(86*age));
        for(int k=0;k<9;++k){
            const float a=k*UE_TWO_PI/9;
            const auto start=boss+radial(a,2.8f+wave*5.42f);
            if(age<1.5f)Show(GreatBlade,start+up*(1+3*wave),2.1*(1-wave)+.18,amber,black,FRotator(150,a*57,0));
            if(quality&&effects>.1f){
                const auto bird=boss+radial(a,3+age*(3+k%4))+up*(1.2+age*(2.1+.28*k));
                FMovingCast::FInput wing;wing.cycle=(17*age+k)/UE_TWO_PI;
                if(castRig->Draw(FMovingCast::Rook,0x600000000ull+k,bird,a*57.29578f,1,silk,black,wing))continue;
                for(int side:{-1,1})Show(RookWing,bird,FVector(1,side,1),silk,black,
                    FRotator(7,a*57.29578f,side*51*FMath::Sin(17*age+k)));
            }
        }
    }
    for(int i=1;i<SiteCount;++i){
        const int bit=1<<i;
        const auto center=pt(land(r.act).sites[i].p);
        if((center-eye).SizeSquared()>(dungeon(act,i)?64*64:52*52))continue;
        const bool finished=(act.done&bit)!=0;
        const bool opened=objectiveOpen(act,i);
        const bool awake=(act.started&bit)!=0;
        const float reach=fenRadius(act,i);
        const float phase=time*1.81f+i;
        if(dungeon(act,i)){
            if(braidedFen(act)&&finished&&act.next[i]>0){
                const auto treasure=pt(act.cache[i],.17f);
                const float age=5.f-act.next[i];
                const auto flare=gold*FMath::Min(1.f,act.next[i]);
                for(int j=1;j<7;++j){
                    const auto stone=center+(treasure-center)*(j/7.);
                    Show(Gem,stone+up*(.28+.14*FMath::Sin(age*5-j)),.66,flare);
                }
                Show(Diadem,treasure+up*(2.75+.2*FMath::Sin(age*3)),1.1,silk,flare*.38f,spin(age*44));
                Show(Glimmer,treasure+up*2.65,3.4,flare*.44f);
            }
            for(int hall=0;hall<2;++hall){
                const auto lamp=pt(chamber(act,i,hall));
                const bool raised=hallStep(act,i)>hall;
                const C tint=raised?lit:hallStep(act,i)==hall?amber:unlit;
                Show(Brazier,lamp,.85,silk,tint*.12f);
                Show(Glimmer,lamp+up*1.12,2.43,tint*.68f);
                if(!raised&&hallStep(act,i)==hall){
                    // Match the exact trigger in MarchCombat. Two nested pennants
                    // remain legible over wall caps even without particles.
                    const float breath=.5f+.5f*FMath::Sin(phase*2);
                    const auto flame=ink(0xffdf82,1.84f);
                    Show(Edge,lamp+up*.102,5.3,amber*.78f);
                    Show(Arc,lamp+up*.12,1.34+.24*breath,flame,black,spin(time*32));
                    Show(Glimmer,lamp+up*1.75,4.1+breath,amber*.49f);
                    Show(Reliquary,lamp+up*(2.06+.12*breath),.77,silk,flame*.38f,spin(54*time));
                    for(int tier=0;tier<2;++tier)for(int sign:{1,-1}){
                        const auto a=lamp+up*(2.94+.32*tier+.23*breath);
                        const auto shaft=FVector(0,.46*sign,.43);
                        Show(Ray,a+shaft*.5,FVector(shaft.Size(),.125,.16),tier?amber:flame,black,shaft.Rotation());
                    }
                    if(quality)for(int spark=0;spark<7;++spark){
                        const float t=FMath::Frac(time*.43f+spark*.143f);
                        const auto at=lamp+radial(spark*2.4f+t,.97f-.53f*t)+up*(1.13+t*2);
                        Show(Bolt,at,FVector(.05,.05,.115)*FMath::Sin(UE_PI*t),flame);
                    }
                }
            }
            if(hallStep(act,i)<2)continue;
        }
        // Warm entry circle, then the actual area that keeps the encounter alive.
        // Inner ticks turn mint with progress. Never give away the hidden crossing.
        if(i==6&&drownedVault(act)&&!finished&&(center-eye).SizeSquared()<144){
            Show(Edge,center+up*.081,reach,lit);
            for(int j=0;j<3;++j){
                const auto seal=center+radial(UE_TWO_PI*(j+.25f)/3.f,4.7f);
                const bool locked=j>=act.beat[i]||(j==act.beat[i]-1&&act.live[i]);
                Show(Cairn,seal,.9,locked?silk:ink(0x395a73));
                Show(Edge,seal+up*.07,.95,locked?amber:lit);
                if(locked)Show(Glimmer,seal+up*1.42,2.7,lit*.41f);
            }
        }
        if(opened&&!finished&&i!=6&&(!awake||i<=3||i==7)){
            const float boundary=awake?marchReach(act,i):reach;
            const auto rim=(i<=4?amber:lit)*(.88f+.12f*FMath::Cos(phase));
            if(!wildFen(act)||i==7)Show(Edge,center+up*.094,boundary,rim*1.34f);
            if(!wildFen(act))Show(Edge,center+up*.093,boundary-.115,rim*.58f);
            for(int n=0;n<24;++n){
                const float a=n*UE_TWO_PI/24;
                const bool majorTick=n%3==0;
                const auto light=act.progress[i]*24>=n+1?lit:rim;
                auto point=center+radial(a,boundary-(majorTick?.38f:.25f))+up*.105;
                Show(Needle,point,FVector(majorTick?.39:.16,majorTick?.118:.069,1),light,black,spin(a*57.296f));
                if(majorTick&&effects>.1f){
                    const float k=FMath::Frac(phase*.38f+n*.367f);
                    Show(Bolt,point+up*(.12+1.45*k),FVector(.051,.051,.23)*(1-k),light,light*.14f);
                }
            }
            if(!awake){
                float liftMark=2.17f+.16f*FMath::Sin(phase*1.7f);
                Show(Gem,center+up*liftMark,1.83,rim,rim*.36f,spin(time*40));
                for(int j=0;j<3;++j)Show(Edge,center+up*(.09+.01*j),.55f+.21f*j,rim*(1-.24f*j));
            }
        }
        if(i<=3||i==7){
            const auto hue=finished?lit:opened?(i==7?ink(0x90cfff):amber):unlit;
            if(i==7)Show(Edge,center+up*.016,reach,hue);
            if(i<4&&finished&&!wildFen(act)){
                const auto road=pt(land(r.act).sites[i+1].p)-center;
                for(int k=1;k<8;++k){
                    const auto mark=center+road*(k*.115);
                    const auto tint=lit*(.59f+.22f*FMath::Cos(time*3-k));
                    for(int sign:{-1,1})
                        Show(Needle,mark+spin(road.Rotation().Yaw).RotateVector(FVector(0,sign*.24,.06)),
                            FVector(.41,.07,1),tint,black,spin(road.Rotation().Yaw-sign*44));
                }
            }
            const float progress=FMath::Clamp(act.progress[i],0.f,1.f);
            if(i==7&&!finished&&opened){
                Show(Seal,center+up*.008,reach+.22,hue*.57f,black,spin(time*5));
                for(int k=0;k<36;++k){
                    const float a=k*(UE_TWO_PI/36);
                    const C tooth=progress*36>=k+1?lit:unlit*.76f;
                    Show(Needle,center+up*.025+radial(a,reach-.21f),FVector(k%3?.135:.22,.087,1),
                        tooth,black,spin(57.29578f*a));
                }
            }
            if(i<=3){
                for(int j=0;j<6;++j){
                    const float a=j*UE_PI/3;
                    const auto p=marchLamp(r,i,j);
                    const bool kindle=finished||progress*6>=j+1;
                    const float flame=kindle?.25f:.11f;
                    Show(Bolt,p+up*(1.09+flame),FVector(.14,.14,flame),kindle?lit:hue*.73f);
                    if(kindle&&effects>.12f){
                        for(int k=0;k<2;++k){
                            const float v=FMath::Frac(phase*.42f+k*.55f+a);
                            Show(Gem,p+radial(phase+3*k,.24f)+up*(1.16+1.14*v),.45,lit*(1-v));
                        }
                    }
                }
            }
            if(!awake||finished){
                Show(Ring,center+up*.045,1.34,hue*.75f);
                Show(Arc,center+up*.055,1.59,hue*.82f,black,spin(22*time));
                // MotionScene starts on this completed site. Its floating
                // marker hides the wrists in the side study at eye level.
                if(!(i==1&&finished&&sillage::probe::active&&sillage::probe::active->combatProfile))
                    Show(Gem,center+up*(1.11+.12*FMath::Sin(phase)),FVector(3.2,3.2,5.74),hue,black,spin(24*time));
                if(opened&&!finished)for(int side:{-1,1})
                    Show(Slash,center+up*.64,1.05,hue,black,FRotator(90,0,time*27+side*90));
            }
        }else if(i==4){
            // The gate remembers all three fires. Its full-size vertical
            // orrery hangs beyond the cliff, outside the playable surface.
            const auto gate=center+FVector(16.72,0,4.53);
            const C halo=finished?lit:opened?amber:unlit*.61f;
            Show(Edge,gate,3.16,halo,black,FRotator(90,0,0));
            Show(Seal,gate-up*.04,2.86,halo,black,FRotator(90,0,time*13));
            Show(GreatBlade,gate+up*1.38,3.4,silk,halo*.53f,FRotator(180,0,0));
            for(int j=0;j<3;++j){
                const float a=(j-1)*.84f;
                const auto light=gate+FVector(-.1,FMath::Sin(a)*3.16,FMath::Cos(a)*3.16);
                const C flame=act.done&(2<<j)?lit:unlit;
                Show(Gem,light,4.2,flame,black,spin(19*time));
            }
            if(!awake){
                Show(Edge,center+up*.016,reach,halo);
                Show(Diadem,center+up*(.86+.19*FMath::Sin(phase)),1.67,silk,halo*.38f,spin(20*time));
            }
        }else if(i==6&&twinsDen(act)&&!finished){
            if(!awake&&(center-eye).SizeSquared()<17*17){
                const auto aura=ink(0xf26b80,1.75f);
                Show(Edge,center+up*.1,2.65,aura);
                Show(Coffer,center,1.12,silk,aura*.09f);
                for(int sign:{-1,1}){
                    const auto mask=center+FVector(0,.81*sign,1.62+.17*FMath::Sin(phase*2+sign));
                    Show(WardenMask,mask,.94,silk,aura*.3f,spin(180+sign*22));
                    Show(Glimmer,mask,2.21,aura*.38f);
                }
            }
        }else if(i==6&&!drownedVault(act)&&!finished&&(center-eye).SizeSquared()<(wildFen(act)?18.:64.)){
            Show(Coffer,center,1.22,silk,amber*.062f);
            Show(Edge,center+up*.016,reach,amber);
            Show(Gem,center+up*(1.71+.14*FMath::Sin(phase)),2.21,amber,black,spin(time*40));
        }else if(!awake&&(i==5||i==8)){
            if(!wildFen(act))Show(Seal,center+up*.016,reach,ink(0xb9996f));
            Show(GreatBlade,center+up*1.77,2.12,silk,amber*.34f,FRotator(156,time*26,0));
        }
    }
    for(int j=0;j<supplyCount(act);++j){
        if(act.beat[0]&(1<<j))continue;
        const auto root=pt(supplyAt(act,j));
        const bool hollow=glade(act,j);
        const auto range2=(eye-root).SizeSquared();
        if(hollow&&range2<93.){
            // Tiny moving points reveal the hollow from the reeds. Leave the
            // reward concealed until the same distance as all other caches.
            for(int n=0;n<3+quality;++n){
                const float phase=time*(1.17f+.08f*n)+2.4f*n;
                const auto fly=root+radial(phase,1.19f+.28f*FMath::Sin(phase*2))+up*(1.17+.48*FMath::Cos(phase));
                Show(Gem,fly,.78,lit,black,spin(phase*57));
                if(quality)Show(Glimmer,fly,.67,lit*.52f);
            }
        }
        if(range2>(wildFen(act)?4.25*4.25:289.))continue;
        const bool danger=haunted(act,j)&&!(act.beat[8]&(1<<j));
        const C tone=danger?ink(0xd486fa):lit;
        if(hollow){
            const float flower=1-FMath::SmoothStep(3.f,18.f,float(range2));
            for(int petal=0;petal<5;++petal){
                const float theta=petal*UE_TWO_PI/5;
                const int sector6=terrainStudy(r);
                if(sector6>=3&&AvailableLand(sector6))
                    Landmark(sector6,6,root+radial(theta,.36f+.33f*flower),FVector(.68+.47*flower),spin(petal*72),silk);
                else Show(MarshOrchid,root+radial(theta,.36f+.33f*flower),.68+.47*flower,silk,tone*.13f,spin(petal*72));
            }
        }else Show(Coffer,root,.62,silk,tone*.15f);
        Show(Glimmer,root+up*.2,1.83,tone*.63f);
        Show(Edge,root+up*.046,1.65,tone*.62f);
        if(danger)Show(WardenMask,root+up*(1.1+.13*FMath::Sin(time*3)),.72,silk,tone*.29f,spin(180));
        else Show(Gem,root+up*(1.08+.09*FMath::Sin(time*3)),1.91,tone,black,spin(time*70));
    }
    // Side-route treasure stays at its replicated position until this player
    // claims it. One to five floating facets encode rarity without colour.
    for(int i=1;i<SiteCount;++i){
        const int bit=1<<i;
        const bool dropped=(r.loot.dropped&bit)!=0;
        if(!dropped&&!(act.loot&bit))continue;
        const int gradeIndex=FMath::Clamp(act.quality[i],0,4);
        constexpr int hues[]={0xf6ebcf,0x56f6ac,0x63caff,0xc18aff,0xffba39};
        const auto hue=ink(hues[gradeIndex],1.55f);
        const auto root=pt(dropped?r.loot.ground[i-1]:act.cache[i]);
        if(dropped){
            Show(CacheWood+gradeIndex,root,.55,silk,hue*.03f);
            Show(Edge,root+up*.052,.91,hue*.72f);
            continue;
        }
        if(i==6&&!dungeon(act,i)&&(root-eye).SizeSquared()>64)continue;
        const float phase=time*(1.95f+gradeIndex*.31f)+i;
        if(dungeon(act,i)){
            Show(Glimmer,root+up*.34,3.7,hue*.6f);
            Show(Bolt,root+up*1.89,FVector(.072,.072,2.1),hue);
        }
        Show(CacheWood+gradeIndex,root,.88,silk,hue*.029f);
        Show(Ring,root+up*.058,1.01,hue);
        Show(Edge,root+up*.036,2.5,hue*.64f);
        Show(Reliquary,root+up*(1.42+.11*FMath::Sin(phase)),1.14,hue,black,spin(phase*42));
        for(int j=0;j<=gradeIndex;++j){
            const float a=(j-gradeIndex*.5f)*.39f;
            Show(Bolt,root+up*(1.98+.14*FMath::Cos(a))+FVector(0,a,0),FVector(.101,.101,.18),hue);
        }
    }
    if(effects<.04f||!quality)return;
    // A drifting shower of amber leaves over fixed world cells. A stationary
    // observer and a runner see the same wind, with no camera-locked sprites.
    constexpr float cell=7.f;
    int x0=FMath::FloorToInt(r.p.x/cell),y0=FMath::FloorToInt(r.p.y/cell);
    for(int x=x0-3;x<=x0+3;++x)for(int y=y0-4;y<=y0+4;++y){
        FRandomStream breeze(r.seed^(uint32(x)*0xfd391u)^(uint32(y)*0x22bc7u));
        const auto p=FVector((x+breeze.FRand())*cell,(y+breeze.FRand())*cell,0);
        const float u=FMath::Frac(time*breeze.FRandRange(.09f,.18f)+breeze.FRand());
        const float v=FMath::Sin(UE_PI*u);
        const float k=v*effects;
        if(k<.033f)continue;
        if(!onTrail(r.act,{float(p.X),float(p.Y)},-1.25f)){
            if(!wideFen(act))Show(Needle,p+FVector(.24*u,.84*u,-.51),FVector(k*1.5,.05,1),ink(0x70c4bd),black,spin(82));
            continue;
        }
        const auto leaf=p+FVector(2.3*u,.76*FMath::Sin(u*10+x),.11+4.85*(1-u));
        Show(Needle,leaf,FVector(.14*k,.07*k,1),ink(wideFen(act)?0xc9ab59:0x97efb9),black,FRotator(u*220,u*480,21));
        if(quality>1)
            Show(Gem,p+FVector(.4,.3*FMath::Sin(11*u),.19+1.68*u),.38*v,amber*k);
    }
}

// Keep the most audible source per family each frame, independent of array order.
void FWindStage::cueAt(int id,FVector at,float radius,float pitch,float loudness,bool personal){
    if(!audible)return;
    const auto d=at-listener;
    const float gain=loudness*(1-FMath::SmoothStep(1.f,radius,float(d.Size())));
    if(gain<.035f)return;
    Sound next{id,pitch,gain,FMath::Clamp(float(d.Y/radius),-.68f,.68f),personal};
    for(auto& sound:sounds)if(sound.id==id){
        if(personal!=sound.personal?personal:gain>sound.gain)sound=next;
        return;
    }
    sounds.Add(next);
}

void FWindStage::MarchLife(const flight::Run& r,float dt,float effects){
    using namespace flight;
    const auto up=FVector::UpVector;
    if(wideFen(r.act)){
        LivingFen(r,dt,effects);
        #include "EncounterWorld.inl"
    }
    int nearest=0;double distance=1.e9;
    for(int i=0;i<SiteCount;++i){
        double sqr=(listener-pt(land(r.act).sites[i].p)).SizeSquared();
        if(sqr<distance){nearest=i;distance=sqr;}
    }
    if(region!=nearest){
        region=nearest;ambience=.1f;
        if(region!=5){insect=0;buzzed=false;}
    }
    const auto center=pt(land(r.act).sites[region].p);
    const float wind=FMath::Sin(time*1.76f+region)*.54f+FMath::Sin(time*3.67f)*.22f+.24f;
    if(audible&&(ambience-=dt)<=0){
        ambience=(region==7?5.1f:3.72f)+1.19f*FMath::Sin(2.4f*time);
        gust=1;
        cueAt(region==0?39:region==7?42:40,center,25,region==5?1.08f:.95f,mix);
    }
    gust=FMath::Max(0.f,gust-dt*.69f);
    const float entrance=guardianShot(r);
    if(entrance>=0&&entrance<1.f&&!heralded){
        sounds.Add({48,1.f,1.f,0.f});heralded=true;
    }
    if(!(r.act.started&16))heralded=false;
    // Pilots' lanterns. Their feet and the projected light stay over water.
    // A bend of the inlet can hide a light, never move it into the road.
    if(terrainStudy(r)<3&&(entrance<0||entrance>=1.f))for(int site:{0,1,3,5,6,7,8}){
        if(dungeon(r.act,site))continue;
        const auto& island=land(r.act).sites[site];
        const auto shore=pt(island.p);
        if((shore-listener).SizeSquared()>38*38)continue;
        for(int side:{-1,1}){
            const auto axis=radial(side*(site%2?1.34f:1.73f),1.f);
            const auto foot=shore+axis*(island.radius+1.28)-up*.61;
            const double sq=(foot-listener).SizeSquared();
            if(sq>22*22||onTrail(r.act,{float(foot.X),float(foot.Y)},-.65f)
                ||onTrail(r.act,{float(foot.X+1.5),float(foot.Y)},-.6f))continue;
            const float phi=2.71f*site+1.71f*side;
            const float yaw=side*90.f;
            const float sway=FMath::Sin(time*3+phi);
            Show(FenBell,foot,1.18,silk,black,spin(yaw));
            const auto light=foot+FVector(0,.439*side,1.655);
            Show(Glimmer,light,1.18,ink(0xff9629,.43f+.05f*sway));
            Show(Glimmer,foot+up*.086,FVector(1.76,1.14,1),ink(0xf47828,.24f));
            if(!quality||sq>18*18)continue;
            // The light breaks up on the ripples. The rushes share the orchard wind.
            Show(FenStalk,foot+FVector(.64,-.24*side,.02),1.3,silk,black,FRotator(7*wind,yaw,9*sway+5*gust));
            for(int j=0;j<5;++j){
                const auto bead=foot+FVector(-.29*j-.17,.439*side+.13*FMath::Sin(time*3+j),.089);
                Show(Needle,bead,FVector(.042,.31+.17*FMath::Sin(time*4+phi+2*j),1),
                    ink(0xffaa59,(.75f-.14f*j)*(.86f+.11f*sway)));
            }
            if(effects<.1f)continue;
            for(int m=0;m<(quality>1?3:1);++m){
                const float orbit=time*(1.2f+.31f*m)+phi+2.2f*m;
                const float flutter=FMath::Sin(31*time+phi+7*m);
                const auto bug=light+radial(orbit,.55f+.26f*m)+up*(.36*FMath::Sin(2*orbit)+.054*flutter-.17*m);
                const float size=.43f+.093f*m;
                FMovingCast::FInput wing;wing.cycle=(31*time+phi+7*m)/UE_TWO_PI;
                if(castRig->Draw(FMovingCast::Moth,0x900000000ull+site*10+(side+1)*2+m,bug,90+57.296f*orbit,size,m?ink(0xffe4c1):silk,black,wing))continue;
                for(int hand:{-1,1})Show(FenMoth,bug,FVector(size,size*hand,size),
                    m?ink(0xffe4c1):silk,black,FRotator(8,90+57.296f*orbit,hand*(49*flutter-14)));
            }
        }
    }
    if(!wideFen(r.act)&&(region==0||region==5)){
        const bool quay=region==0;
        for(int sign:{-1,1}){
            for(int j=0;j<(quality?24:8);++j){
                const float a=sign*(.69f+1.49f*j/(quality?24:8));
                const float sway=wind+gust+.3f*FMath::Sin(4*time+7*j);
                const auto root=center+radial(a,land(r.act).sites[region].radius-.72f);
                for(int k=0;k<3;++k){
                    const double h=.24+.065*((j+k)%4);
                    Show(Bolt,root+FVector(.11*k,.072*h*sway,h*.42),FVector(.026,.047,h),
                        ink(quay?0x91aa61:0xcb9232),black,FRotator(14*k,0,-13*sway+8*k));
                }
                if(quay){
                    const auto water=center+radial(a,13.87f+gust*1.24f);
                    if(!onTrail(r.act,{float(water.X),float(water.Y)},-1.f))
                        Show(Needle,water+FVector(0,.42*wind,-.52),FVector(.27+gust*.65,.054,1),
                            ink(0x9edad8,.89f),black,spin(90+a*57.3f));
                }
            }
        }
    }
    if(!wideFen(r.act)&&region==5){
        for(int s:{-1,1}){
            const auto bole=center+FVector(5.22,s*8.6,.35);
            const float flex=wind+.65f*gust;
            for(int k=0;k<4;++k){
                const auto branch=bole+FVector(.43*k,s*(.31*k-flex*.33),1.25+.56*k);
                Show(Bolt,branch,FVector(.19,.19,1.32),ink(0x562f33),black,FRotator(19,0,17*s-flex*6));
                Show(Bolt,branch+up*.91,FVector(1.26,1.58,.89),ink(k%2?0xce491f:0xff982a),black,spin(53*k));
                const float fall=FMath::Frac(time*.48f+.26f*k);
                if(effects>.05f)Show(Needle,branch+FVector(-fall*3,s*wind*fall*2,-fall*(1.14+.56*k)),
                    FVector(.19,.078,1),ink(0xff9a44),black,FRotator(180*fall,360*fall,17));
            }
        }
        const auto tuft=center+FVector(-1.45,-7.55,.32);
        if(!buzzed&&(tuft-listener).SizeSquared()<30){buzzed=true;insect=1;cueAt(41,tuft,9);}
        insect=FMath::Max(0.f,insect-dt*.73f);
        if(insect>0&&effects>.05f){
            const auto bug=tuft+FVector(FMath::Sin(12*insect),3.6*(1-insect),1.96*(1-insect));
            Show(Bolt,bug,FVector(.07,.109,.056),ink(0xe9c984));
            for(int s:{-1,1})Show(Needle,bug+FVector(.089*s,0,.051),FVector(.073,.036,1),silk,black,spin(s*FMath::Sin(41*time)*45));
        }
    }
    if(!wideFen(r.act)&&region==7&&quality&&effects>.1f)for(int i=0;i<11;++i){
        const float x=FMath::Frac(.36f*time+i*.193f);
        const auto stone=center+FVector(9.4-.18*i,-10+16*x,.18+.32*FMath::Sin(x*UE_PI));
        Show(Needle,stone,FVector(.65,.026,1),ink(0x87b6cd,FMath::Sin(UE_PI*x)*.66f),black,spin(83));
    }
}
