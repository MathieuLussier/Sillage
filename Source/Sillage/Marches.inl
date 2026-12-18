// The Amber Marches. Every causeway and island follows the same capsule or
// disk as onTrail(). All positions are world-space metres. The walking plane
// stays at z=0 so the controller's screen-to-ground ray remains exact.
void FWindStage::Marches(const flight::Run& r)
{
    using namespace flight;
    const FVector up=FVector::UpVector;
    const C bronze=ink(0xac7946), chalk=ink(0xb1a378), basalt=ink(0x223644);
    const C clay=ink(0x815941), slate=ink(0x47616a);
    FRandomStream wind(r.seed^0x749c3a);
    auto range=[&](float a,float b){return wind.FRandRange(a,b);};
    auto wet=[](FVector p,float room){
        return !onTrail({float(p.X),float(p.Y)},-room);
    };
    auto plate=[&](FVector p,double l,double w,float yaw,C pigment){
        Show(Ray,p,FVector(l,w,1),pigment,black,spin(yaw));
    };

    // Layered green water. Breaking reflections flatten in the direction of
    // the current. The waves that move are confined to the camera in Beacons.
    plate(-up*2.62,480,480,0,ink(0x123748));
    for(int i=-2;i<=2;++i)for(int j=-1;j<=1;++j){
        const FVector center(42*i,42*j,-2.57+.012*i+.003*j);
        Show(Winter,center,FVector(1.48,1.64,1),ink(0x297c96),ink(0x0b2232),spin(range(-30,30)));
    }
    for(int j=0;j<(quality==2?1450:quality==1?660:220);++j){
        FVector p(range(-82,89),range(-58,58),range(-2.50f,-2.43f));
        if(!wet(p,0))continue;
        Show(Needle,p,FVector(range(.41f,2.6f),range(.025f,.145f),1),
            ink(j%7?0x246172:0x4d958e),black,spin(range(73,83)));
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
        deck(-2.35,2.4f,ink(0x205969));
        deck(-2.28,1.74f,ink(0x2d7677));
        deck(-2.21,1.52f,ink(0x192c39));
        for(int i=0;i<8;++i)deck(-2.05+.231*i,.69f-i*.044f,i==6?slate*.57f:basalt);
        deck(-.28,.35f,ink(0x8a8264));
        deck(-.24,.24f,ink(0x232d3d));
        deck(-.21,.07f,bronze);
        deck(-.18,-.06f,top);
    };
    int pathId=0;
    for(const auto& path:PathsAct){
        const FVector a=pt(SitesAct[path.a].p),b=pt(SitesAct[path.b].p);
        foundation(pathId++,(a+b)*.5,float((b-a).Size()),path.radius,float((b-a).Rotation().Yaw),ink(0x31544d));
    }
    constexpr int grass[SiteCount]={0x476352,0x485846,0x3a6154,0x4c5155,0x363749,0x65433d,0x395b5c,0x33394a,0x4b555b};
    for(int i=0;i<SiteCount;++i){
        const auto& site=SitesAct[i];
        foundation(pathId+i,pt(site.p),0,site.radius,0,ink(grass[i]));
        Show(Winter,pt(site.p)-up*(.154-.001*i),FVector(.043*site.radius,.043*site.radius,1),
            ink(grass[i],1.45f),ink(0x192521),spin(51.f*i));
    }
    // Fractured cliff faces, moss and fire-warmed crowns. Tall objects only
    // grow where their projected tops cannot stand between camera and road.
    auto bank=[&](FVector p,FVector out,int region,int step){
        if(!wet(p+out*.15f,0))return;
        const float facing=float(out.Rotation().Yaw);
        Show(Grave,p+out*.43-up*2.31,FVector(.78,1.24,1.65),ink(0x738b90),ink(0x122233),spin(facing));
        const bool redWood=region==5;
        const bool crypt=region==7;
        const bool keep=region==3||region==4;
        const float height=range(.24f,.67f),tufts=range(.58f,1.26f);
        if(quality>0||step%2==0){
            Show(Grave,p+out*.38-up*.23,FVector(.75,1.08,height),ink(0xbbc2b4),black,spin(facing+21));
            Show(Moss,p-out*.52-up*.12,tufts,
                redWood?ink(0xffa643,1.6f):crypt?ink(0x86afff):ink(0xbdda87),black,spin(facing+82));
        }
        if(step%2||region==4)return;
        auto foot=p+out*1.82;
        if(!wet(foot,1.15f))return;
        const float k=range(.64f,1.14f);
        const int kind=crypt?Crystal:keep?Spire:region==8?GreatBlade:
            redWood||step%6==0?Elder:Pine;
        const float high=kind==GreatBlade?3.7f:kind==Spire||kind==Crystal?5.6f:8.4f;
        // An elevation of -55 degrees moves the projected top towards +X.
        // At a narrow inlet it is safer to leave just rock above the tide.
        const auto rise=FVector(high*k*.59,0,0);
        if(!wet(foot+rise,1.9f*k)||!wet(foot+rise*2,2.f*k))return;
        const bool autumn=redWood||(!crypt&&!keep&&region!=8&&step%8==0);
        const C tint=autumn?ink(0xff822b,3.25f):kind==Elder?ink(0xffd761,1.4f):
            crypt?ink(0x79eafb):keep?ink(0xe9cda2):ink(0x8cbbc6);
        const C fog=autumn?ink(0x461b15):ink(0x102439);
        Show(Grave,foot-up*1.96,FVector(1.72,1.42,1.37),ink(0x738085),fog,spin(facing+59));
        if(kind==GreatBlade)
            Show(kind,foot+up*1.52,3.4*k,silk,black,FRotator(148,facing,5));
        else Show(kind,foot-up*1.41,k,tint,fog,spin(range(0,360)));
    };
    for(int i=0;i<SiteCount;++i){
        const auto& site=SitesAct[i];
        const int pieces=FMath::CeilToInt(site.radius*3.35f);
        for(int j=0;j<pieces;++j){
            const auto normal=radial(j*UE_TWO_PI/pieces,1);
            bank(pt(site.p)+normal*site.radius,normal,i,j);
        }
    }
    for(const auto& path:PathsAct){
        const FVector a=pt(SitesAct[path.a].p),b=pt(SitesAct[path.b].p);
        const FVector d=(b-a).GetSafeNormal(),normal(-d.Y,d.X,0);
        int n=FMath::CeilToInt(float((b-a).Size())*.55f);
        for(int j=1;j<n;++j)for(int hand:{-1,1})
            bank(a+(b-a)*(double(j)/n)+normal*(path.radius*hand),normal*hand,path.b,j);
    }

    // The old highway is paved in two colours of limestone with a gilded
    // guide. The side routes are darker, irregular stepping stones. Preserve
    // this distinction even on the lowest preset or without colour vision.
    pathId=0;
    for(const auto& path:PathsAct){
        const bool highway=path.a<4&&path.b<=4;
        const auto& from=SitesAct[path.a];
        const auto& to=SitesAct[path.b];
        const FVector a=pt(from.p),b=pt(to.p);
        const FVector d=(b-a).GetSafeNormal(),side(-d.Y,d.X,0);
        const float yaw=float(d.Rotation().Yaw);
        const double length=(b-a).Size(),wide=highway?4.65:2.23;
        const double depth=-.132+pathId++*.0013;
        const FVector mid=(a+b)*.5+up*depth;
        const C road=highway?clay:slate;
        const double begin=path.a>4?1.63:from.radius*.44;
        const double end=length-(path.b>4?1.63:to.radius*.44);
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
            if(j%4==2){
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
                if(j%3)Show(Moss,base,range(.48f,1.09f),j%4?ink(0xa7d09e):ink(0xffce76),black,spin(j*37.f));
                else if((base-a).Size()>from.radius*.62&&(base-b).Size()>to.radius*.62)
                    Show(Grave,base,FVector(.49,.35,.29),ink(0x86939f),black,spin(yaw));
            }
        }
        for(int s:{-1,1}){
            const auto foot=mid+side*(s*(path.radius-.72))-d*(path.b==4?2.8:0.);
            Show(Disc,foot+up*.051,FVector(.84,.61,1),basalt);
            if(highway){
                Show(Brazier,foot,.79,silk);
                Show(Standard,foot+d*1.44,.73,silk,black,spin(yaw));
            }else Show(Obelisk,foot,.4,ink(0xacebd5));
        }
    }

    // Inlays mark the first approach. Only the crypt requires holding ground.
    auto mosaic=[&](int index,float radius,int rays,C body,C trim){
        const FVector center=pt(SitesAct[index].p);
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
        const FVector center=pt(SitesAct[i].p);
        const C surface[]={black,ink(0x6b5945),ink(0x456059),ink(0x515465)};
        mosaic(i,i==1?4.7f:i==2?3.85f:5.45f,8+4*i,surface[i],ink(0xdaa860));
        for(int j=0;j<6;++j){
            const auto p=center+radial((j+.5f)*UE_PI/3,actRadius(i)+.37f);
            Show(Disc,p-up*.029,FVector(.54,.47,1),basalt);
            Show(Spire,p-up*.06,FVector(.39,.39,.17),chalk);
        }
    }
    // The watch: warm braziers and an old rectangular parade ground.
    // The crossing: six petals with an aquamarine inlay. The last relay
    // sits between low crumbling lengths of castle wall.
    const auto watch=pt(SitesAct[1].p),crossing=pt(SitesAct[2].p),ramp=pt(SitesAct[3].p);
    Show(Bastion,watch-up*.085,FVector(.593,.58,1),ink(0xf8c591),ink(0x392221),spin(15));
    Show(Crypt,crossing-up*.018,FVector(.69,.69,1),ink(0x69a8a3),ink(0x1f3c36),spin(30));
    Show(Bastion,ramp-up*.088,FVector(.61,.64,1),ink(0x9e9cbb),ink(0x25283b),spin(-18));
    for(int s:{-1,1}){
        for(int hand:{-1,1}){
            const bool fork=s==1&&hand==-1;
            auto post=watch+FVector(fork?9.9:s*7.1,fork?-4.7:hand*6.64,-.09);
            Show(Disc,post+FVector(-.31,.29,.053),FVector(1.01,.63,1),ink(0x2e3037),black,spin(-29));
            Show(Brazier,post,.69,silk);
            Show(Standard,post+FVector(-.55*s,.77*hand,0),.51,silk,black,spin(s*18.f));
            const auto wall=ramp+FVector(s*9.31,hand*7.55,-.26);
            Show(Rampart,wall,FVector(.81,.65,.205),ink(0xb59286),black,spin(s*hand*38.f));
            Show(Ruin,wall-FVector(s*1.45,-hand*1.52,-.185),1.01,ink(0xc4b9ad));
            Show(Spire,wall+FVector(s*1.29,-hand*1.43,0),FVector(.73,.73,.36),ink(0xc1b8ba));
            for(int k=0;k<3;++k){
                const auto bed=radial((k+.5f)*UE_PI/6,11.3f);
                const auto pos=crossing+FVector(bed.X*s,bed.Y*hand,-.09);
                Show(Moss,pos,1.31,ink(0xffcb85,1.55f),black,spin(63.f*k));
                if(k==1)Show(Crystal,pos-up*.08,FVector(.62,.48,.33),ink(0x6efddd),ink(0x16544f));
            }
        }
    }
    // Ruined cloister and an avenue of red maples mark the Watch from the quay.
    for(int sign:{-1,1}){
        // Leave the orchard spur clear in projection, including the arch crown.
        const auto wood=watch+FVector(sign>0?10.4:4,sign*10.9,-.17);
        for(int j=0;j<4;++j){
            const auto base=wood+FVector(2.75*j-5.6,sign*(.88*j),-.11*j);
            Show(Ruin,base,FVector(.72,.86,.42+j*.16),ink(0xbaa193),black,spin(sign*13*j));
            if(j==1||j==3)Show(Elder,base+FVector(.45,sign*1.4,-.32),.57+.094*j,
                ink(j==1?0xff842b:0xfc4c22,3.1f),ink(0x48211c),spin(73*j));
            if(j==0||j==2)Show(Archway,base+FVector(.7,sign*1.16,-.68),.91,ink(0xffce95),black,spin(92));
        }
        for(int k=0;k<(quality?27:9);++k){
            const auto base=watch+FVector(range(-8.f,8.f),sign*range(5.42f,10.3f),-.089);
            Show(Moss,base,range(.53f,1.23f),ink(k%3?0xfe9d37:0xe75722,1.77f),black,spin(43*k));
            if(k%5==0)Show(Grave,base-up*.26,FVector(.44,.32,.39),ink(0xbba78e),black,spin(k*72));
        }
        for(int j=0;j<4;++j){
            const auto bankPos=crossing+FVector(j*3.66-5,sign*(10.1+.21*j),-.42);
            Show(Elder,bankPos,.79,ink(0x6fbca9,1.26f),ink(0x122638),spin(j*87));
            Show(Crystal,bankPos+FVector(-.25,-sign*2,.26),FVector(.68,.52,.52),ink(0x78ffd4),ink(0x165349));
            const auto crenel=ramp+FVector(5.6,sign*(4.5+j*2.14),-.27);
            Show(Rampart,crenel,FVector(.77,.73,.48),ink(0xbc9c95),black,spin(sign*3));
            if(j%2==1)Show(Standard,crenel+up*1.15,.76,silk);
        }
    }
    // A circle of amber lanterns frames the first fork and a series of
    // receding towers draws the eye from the quay to the cliff-top gate.
    const FVector quay=pt(SitesAct[0].p);
    for(int sign:{-1,1}){
        const auto foot=quay+FVector(5.64,sign*8.62,-.11);
        Show(Brazier,foot,.94,silk);
        Show(Standard,foot+FVector(.64,sign*1.24,0),.78,silk,black,spin(-14));
        Show(Grave,foot+FVector(-.78,sign*1.16,-.21),.84,slate);
        const auto tree=quay+FVector(2.95,sign*14.6,-1.2);
        Show(Elder,tree,1.34,ink(0xff9631,3.8f),ink(0x4b211b),spin(43.f*sign));
        Show(Grave,tree-up*1.07,FVector(2.04,2,1.76),ink(0x788b89));
        Show(Keep,quay+FVector(10.4,sign*16.7,-2.38),.42,ink(0xb7b6c6),ink(0x243246));
        Show(Rampart,quay+FVector(10.8,sign*20.6,-2.54),1.2,ink(0x978998));
    }
    // The northern orchard, the reliquary and the open-air crypt each have
    // distinct ground language so a room is identifiable without a HUD.
    const auto orchard=pt(SitesAct[5].p);
    Show(Rift,orchard-up*.061,FVector(.51,.51,1),ink(0xedac5a));
    // A trail of windblown leaves climbs the broken stairs beyond the red wall.
    const auto pathIn=orchard-watch;
    for(int i=0;i<53;++i){
        const float k=(i+.5f)/53.f;
        const auto spot=watch+pathIn*k+FVector(1.4*FMath::Sin(k*11)+range(-.7f,.7f),0,.021);
        Show(Needle,spot,FVector(.154,.066,1),ink(i%2?0xd6631c:0xef9b38),black,spin(i*71.f));
    }
    for(int i=0;i<8;++i){
        const auto top=orchard+FVector(7.4+i*.69,-1.35,-.14+i*.14);
        Show(Ray,top+up*.19,FVector(.74,3.16,1),ink(0xa78c78));
        for(int sign:{-1,1})Show(Grave,top+FVector(0,sign*2,-.31),FVector(.61,.49,.56),slate,black,spin(i*65.f));
    }
    Show(Briar,orchard+FVector(11.5,-1.35,.74),.73,silk);
    Show(Elder,orchard+FVector(10.59,8.1,-1.5),1.54,ink(0xff671b,4.2f),ink(0x441422),spin(27));
    Show(Elder,orchard+FVector(6.4,11.3,-1.12),1.09,ink(0xffac31,3.2f),ink(0x391f16));
    const auto vault=pt(SitesAct[6].p);
    mosaic(6,5.17f,8,ink(0x365961),ink(0x8cd5bd));
    for(int s:{-1,1}){
        Show(Spire,vault+FVector(5.4,s*8.8,-.35),FVector(.55,.55,.31),silk);
        Show(Archway,vault+FVector(s*4.21,-10.82,-1.4),1.02,silk,black,spin(-90));
    }
    const auto well=pt(SitesAct[7].p);
    Show(Bastion,well-up*.078,FVector(.71,.71,1),ink(0x8eaed3),ink(0x1c1d36));
    Show(Crypt,well-up*.065,FVector(.68,.68,1),ink(0x70cbde));
    for(int j=0;j<12;++j){
        const float a=j*UE_PI/6;
        const auto axis=radial(a,1);
        const auto p=well+axis*14.16-up*.14;
        if(j<=3)Show(Archway,p,.97,ink(0x98c5ec),black,FRotator(5,a*57.29578f,2*j));
        else Show(Ruin,p,1.16,ink(0xbfcadf),black,spin(41.f*j));
        Show(Grave,p+axis*1.11-up*.2,1.25,ink(0x949bc7),black,spin(31.f*j));
    }
    for(int j=0;j<3;++j){
        const auto p=pt(cryptTrap(j));
        Show(Disc,p-up*.044,1.17,ash);
        Show(Edge,p-up*.04,1.19,bronze);
        for(int s=-3;s<=3;++s)plate(p+FVector(0,s*.29,-.031),1.99-.083*s*s,.087,0,slate);
    }
    const auto spears=pt(SitesAct[8].p);
    Show(Bastion,spears-up*.045,FVector(.53,.53,1),ink(0xabaed6),ink(0x17162f),spin(24));
    for(int j=0;j<11;++j){
        const float a=(j-5)*.204f;
        const auto p=spears+radial(a,10.91f);
        Show(Grave,p-up*.51,1.48,slate,black,spin(j*36.f));
        Show(GreatBlade,p+up*range(1.17f,3.09f),range(2.45f,3.6f),silk,black,FRotator(161,j*31,9));
    }

    // The final dais is embedded in the cliff. Follow radial cracks to the
    // broken crown, leaving the entry causeway entirely unobstructed.
    const auto crown=pt(SitesAct[4].p);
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
        const auto& site=SitesAct[i];
        for(int j=0;j<(quality==2?21:quality?12:5);++j){
            const FVector drift=pt(site.p)+radial(range(0,UE_TWO_PI),site.radius*range(.49f,.92f));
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
    // Follow the replicated site flags. Effects do not decide when a road opens.
    const auto watch=pt(SitesAct[1].p);
    const auto tower=watch+FVector(2.25,-5.24,0);
    const bool rung=act.done&2;
    const float toll=rung?FMath::Clamp(act.next[1]/1.35f,0.f,1.f):0.f;
    const auto nearTower=eye-tower;
    const float height=.18f+.82f*FMath::SmoothStep(1.45f,3.3f,float(FMath::Max(FMath::Abs(nearTower.Y),FMath::Abs(nearTower.X-1.7))));
    Show(WatchTower,tower,FVector(.98,.98,height),silk,rung?lit*.08f:black);
    Show(CurfewBell,tower+up*(3.94*height),FVector(1,1,height),silk,rung?lit*.29f:black,
        FRotator(0,0,38*toll*FMath::Sin(toll*12)+3*FMath::Sin(time*2)));
    if(toll>0)Show(Ring,tower+up*.13,.5+9*(1-toll),lit*toll);
    const auto door=pt(SitesAct[3].p)+FVector(5.6,.65,0);
    const float openGate=act.done&8?1.f-FMath::SmoothStep(0.f,1.35f,act.next[3]):0.f;
    for(int sign:{-1,1})Show(Obelisk,door+FVector(0,sign*3.36,0),1.26,silk,openGate*lit*.08f);
    if(openGate<1)Show(IronGate,door-up*(openGate*3.8),1,silk);
    const auto grove=pt(SitesAct[2].p);
    const float roots=act.done&4?FMath::SmoothStep(0.f,1.35f,act.next[2]):1.f;
    for(int j=0;j<3;++j){
        const float a=(j-1)*.61f-.26f;
        const auto root=grove+radial(a,7.92f);
        if(roots>0)Show(Briar,root,FVector(roots,roots,roots),silk,black,spin(a*57.29578f));
        else Show(Gem,root+up*(.69+.12*FMath::Sin(j+time*3)),1.27,lit);
    }
    for(int j=0;j<r.nEnemies;++j){
        const auto& foe=r.enemies[j];
        const int site=act.origins[j];
        if(!watchLeader(site,foe.type))continue;
        const auto origin=pt(foe.p);
        Show(Diadem,origin+up*(2.72+.13*FMath::Sin(4*time)),.89,silk,amber*.28f,spin(time*45));
        if(site==2){
            const auto branch=origin-grove;
            for(int k=0;k<4;++k)
                Show(Briar,grove+branch*((k+.5)*.25),FVector(.43,.38,.48),silk,black,spin(branch.Rotation().Yaw+90));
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
                for(int side:{-1,1})Show(RookWing,bird,FVector(1,side,1),silk,black,
                    FRotator(7,a*57.29578f,side*51*FMath::Sin(17*age+k)));
            }
        }
    }
    for(int i=1;i<SiteCount;++i){
        const int bit=1<<i;
        const auto center=pt(SitesAct[i].p);
        if((center-eye).SizeSquared()>45*45)continue;
        const bool finished=(act.done&bit)!=0;
        const bool opened=i==1||i>4||(act.done&(bit>>1));
        const bool awake=(act.started&bit)!=0;
        const float reach=actRadius(i);
        const float phase=time*1.81f+i;
        if(i<=3||i==7){
            const auto hue=finished?lit:opened?(i==7?ink(0x90cfff):amber):unlit;
            if(i==7)Show(Edge,center+up*.016,reach,hue);
            if(i<4&&finished){
                const auto road=pt(SitesAct[i+1].p)-center;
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
                    const float a=(j+.5f)*UE_PI/3;
                    const auto p=center+radial(a,reach+.37f);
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
        }else if(i==6&&!finished){
            Show(Coffer,center,1.22,silk,amber*.062f);
            Show(Edge,center+up*.016,reach,amber);
            Show(Gem,center+up*(1.71+.14*FMath::Sin(phase)),2.21,amber,black,spin(time*40));
        }else if(!awake&&(i==5||i==8)){
            Show(Seal,center+up*.016,reach,ink(0xb9996f));
            Show(GreatBlade,center+up*1.77,2.12,silk,amber*.34f,FRotator(156,time*26,0));
        }
    }
    // Side-route treasure stays at its replicated position until this player
    // claims it. One to five floating facets encode rarity without colour.
    for(int i=1;i<SiteCount;++i){
        const int bit=1<<i;
        if(!(act.loot&bit))continue;
        const int gradeIndex=FMath::Clamp(act.quality[i],0,4);
        constexpr int hues[]={0xf6ebcf,0x56f6ac,0x63caff,0xc18aff,0xffba39};
        const auto hue=ink(hues[gradeIndex],1.55f);
        const auto root=pt(act.cache[i]);
        const float phase=time*(1.95f+gradeIndex*.31f)+i;
        Show(Coffer,root,.88,silk,hue*.082f);
        Show(Ring,root+up*.058,1.01,hue);
        Show(Edge,root+up*.036,2.5,hue*.64f);
        Show(Gem,root+up*(1.42+.11*FMath::Sin(phase)),2.68,hue,black,spin(phase*42));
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
        if(!onTrail({float(p.X),float(p.Y)},-1.25f)){
            Show(Needle,p+FVector(.24*u,.84*u,-2.35),FVector(k*1.5,.05,1),ink(0x70c4bd),black,spin(82));
            continue;
        }
        const auto leaf=p+FVector(2.3*u,.76*FMath::Sin(u*10+x),.11+4.85*(1-u));
        Show(Needle,leaf,FVector(.14*k,.07*k,1),ink(0xffb13b),black,FRotator(u*220,u*480,21));
        if(quality>1)
            Show(Gem,p+FVector(.4,.3*FMath::Sin(11*u),.19+1.68*u),.38*v,amber*k);
    }
}

// Keep the most audible source per family each frame, independent of array order.
void FWindStage::cueAt(int id,FVector at,float radius,float pitch,float loudness){
    if(!audible)return;
    const auto d=at-listener;
    const float gain=loudness*(1-FMath::SmoothStep(1.f,radius,float(d.Size())));
    if(gain<.035f)return;
    Sound next{id,pitch,gain,FMath::Clamp(float(d.Y/radius),-.68f,.68f)};
    for(auto& sound:sounds)if(sound.id==id){if(gain>sound.gain)sound=next;return;}
    sounds.Add(next);
}

void FWindStage::MarchLife(const flight::Run& r,float dt,float effects){
    using namespace flight;
    const auto up=FVector::UpVector;
    int nearest=0;double distance=1.e9;
    for(int i=0;i<SiteCount;++i){
        double sqr=(listener-pt(SitesAct[i].p)).SizeSquared();
        if(sqr<distance){nearest=i;distance=sqr;}
    }
    if(region!=nearest){
        region=nearest;ambience=.1f;
        if(region!=5){insect=0;buzzed=false;}
    }
    const auto center=pt(SitesAct[region].p);
    const float wind=FMath::Sin(time*1.76f+region)*.54f+FMath::Sin(time*3.67f)*.22f+.24f;
    if(audible&&(ambience-=dt)<=0){
        ambience=(region==7?5.1f:3.72f)+1.19f*FMath::Sin(2.4f*time);
        gust=1;
        cueAt(region==0?39:region==7?42:40,center,25,region==5?1.08f:.95f,mix);
    }
    gust=FMath::Max(0.f,gust-dt*.69f);
    if(!bellRang&&(r.act.done&2)){
        cueAt(44,pt(SitesAct[1].p),38);bellRang=true;
    }
    if(region==0||region==5){
        const bool quay=region==0;
        for(int sign:{-1,1}){
            for(int j=0;j<(quality?24:8);++j){
                const float a=sign*(.69f+1.49f*j/(quality?24:8));
                const float sway=wind+gust+.3f*FMath::Sin(4*time+7*j);
                const auto root=center+radial(a,SitesAct[region].radius-.72f);
                for(int k=0;k<3;++k){
                    const double h=.24+.065*((j+k)%4);
                    Show(Bolt,root+FVector(.11*k,.072*h*sway,h*.42),FVector(.026,.047,h),
                        ink(quay?0x91aa61:0xcb9232),black,FRotator(14*k,0,-13*sway+8*k));
                }
                if(quay){
                    const auto water=center+radial(a,13.87f+gust*1.24f);
                    if(!onTrail({float(water.X),float(water.Y)},-1.f))
                        Show(Needle,water+FVector(0,.42*wind,-2.22),FVector(.27+gust*.65,.054,1),
                            ink(0x9edad8,.89f),black,spin(90+a*57.3f));
                }
            }
        }
    }
    if(region==5){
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
    if(region==7&&quality&&effects>.1f)for(int i=0;i<11;++i){
        const float x=FMath::Frac(.36f*time+i*.193f);
        const auto stone=center+FVector(9.4-.18*i,-10+16*x,.18+.32*FMath::Sin(x*UE_PI));
        Show(Needle,stone,FVector(.65,.026,1),ink(0x87b6cd,FMath::Sin(UE_PI*x)*.66f),black,spin(83));
    }
}
