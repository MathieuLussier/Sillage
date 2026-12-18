// Small constructions over open water, modelled into the existing terrain
// batch. Keep a low silhouette on the near shore. The cut-away test includes
// the projected top of each landmark so it cannot hide a player on a bend.
auto panel=[&](FVector a,FVector b,FVector c,FVector d,C hue){
    int start=vertices.Num();
    for(auto v:{a,b,c,d}){
        vertices.Add(v*100);
        pigments.Add(hue.ToFColor(false));
        uv.Emplace((v.X+v.Z)*.24,v.Y*.24);
    }
    indices.Append({start,start+1,start+2,start,start+2,start+3});
};
auto timber=[&](FVector a,FVector b,double width,double taper,C hue){
    const auto axis=(b-a).GetSafeNormal();
    const auto u=FVector::CrossProduct(axis,FMath::Abs(axis.Z)<.92?up:FVector::ForwardVector).GetSafeNormal();
    const auto v=FVector::CrossProduct(axis,u);
    const FVector x[]={u,v,-u,-v};
    for(int k=0;k<4;++k){
        auto side=x[k],next=x[(k+1)%4];
        panel(a+side*width,a+next*width,b+next*taper,b+side*taper,hue*(.53f+.21f*k));
    }
    panel(b+u*taper,b+v*taper,b-u*taper,b-v*taper,hue*1.32f);
};
const auto oak=ink(0x754340),rope=ink(0xb28d61),bark=ink(0x38283b);
const FVector along(0,1,0),back(1,0,0);
FRandomStream builder(r.seed^0x8f422);
auto freeBank=[&](FVector p,float extent,float top){
    if(!still(p,extent)||!still(p+back*.64*top,extent)||inVault(float(p.X),float(p.Y),extent+2))return false;
    if((p-pt(Portcullis)).SizeSquared()<19*19)return false;
    for(auto& prior:largeProps)if((prior-p).SizeSquared()<8*8)return false;
    return true;
};
auto placeBank=[&](FVector foot,int biome,float a){
    largeProps.Add(foot);
    const FVector right=radial(a,1);
    shadeBank(foot,3.09f,3.55f,.69f);
    // Fishing frames. Hand-laid buoy line with a curved diamond net.
    if(biome==Wharf){
        auto net=[&](double x,double h){
            return foot+right*x+up*(1.69+.095*x*x+.19*x-h*(1.26-.11*x*x));
        };
        for(int sign:{-1,1}){
            auto p=foot+right*(2.55*sign);
            timber(p-up*.32,p+up*(2.65+.48*sign),.21,.14,oak);
            for(int j=0;j<3;++j)
                timber(net(sign*2.55,-.19*j),net(sign*2.55,-.19*j)+up*.068,.165,.17,rope);
        }
        for(int k=0;k<12;++k){
            const double x=-2.55+k*.425;
            timber(net(x,0),net(x+.425,0),.04,.04,rope);
            for(int j=0;j<3;++j){
                const auto top=net(x,j/3.);
                timber(top,net(x+.425,(j+1)/3.),.017,.017,rope*.71f);
                timber(net(x+.425,j/3.),net(x,(j+1)/3.),.017,.017,rope*.71f);
            }
            if(k%3==0)Show(Bolt,net(x,.02),FVector(.105,.105,.19),ink(k%2?0xffb946:0xd27447));
        }
        bankLife.Add({net(2.55,0)+up*.37,.88f,a*57.3f,Crow});
    }else if(biome==Weald){
        // Elder boughs, breathing bells and sweeps of luminous lichen.
        Show(MarshCedar,foot,FVector(1.34,1.34,1.22),ink(0x9dffe5),ink(0x061012),spin(a*57.3f));
        for(int k=0;k<5;++k){
            const auto root=radial(1.256f*k+a,1);
            const auto bend=foot+root*1.92+up*.87;
            timber(foot+up*2.29,bend,.46,.27,oak);
            timber(bend,foot+root*3.05-up*.17,.27,.04,bark);
            const auto sprig=bend-up*.085;
            Show(MarshCap,sprig,.55,ink(0x97f6d3));
        }
        for(int sign:{-1,1}){
            const auto tip=foot-back*.77+along*(2.32*sign)+up*(4.39+.38*sign);
            timber(foot+up*3.2,tip,.3,.085,oak);
            for(int j=0;j<4;++j){
                auto p=tip+(up*.17+back*.22+along*.46*sign)*(j-2);
                timber(tip,p,.091,.046,bark);
                bankLife.Add({p,.72f+j*.21f,sign*37.f,Branch});
            }
        }
    }else if(biome==Peat){
        // The bleached ribs of a drowned leviathan rise out of amber pools.
        const auto bone=ink(0xc19470);
        for(int k=-2;k<=2;++k){
            const auto vertebra=foot+right*(k*1.24);
            timber(vertebra-right*.43,vertebra+right*.43+up*.16,.4,.35,bone*.68f);
            for(int sign:{-1,1}){
                const auto u=FVector(-right.Y,right.X,0)*sign;
                const double size=1.-.108*FMath::Abs(k);
                const auto base=vertebra+u*.24-up*.18;
                const auto elbow=base+(u*1.52+up*.99)*size;
                const auto bend=elbow+(u*.14+up*1.27)*size;
                const auto tip=bend+(up*.96-u*.72)*size;
                timber(base,elbow,.34,.24,bone*.78f);
                timber(elbow,bend,.26,.17,bone);
                if((k+sign)%3)timber(bend,tip,.17,.027,bone*1.28f);
            }
        }
        bankLife.Add({foot+up*.11,1.62f,a*57.3f,Steam});
    }else if(biome==Hamlet){
        // Old tide mill. The sail hub fixes all four vanes to the facade.
        auto hub=foot+up*4.86;
        for(int j=0;j<8;++j){
            const auto q=radial(j*UE_PI/4,1),v=radial((j+1)*UE_PI/4,1);
            panel(foot+q*2.06,foot+v*2.06,hub+v*1.29,hub+q*1.29,ink(j%2?0x845747:0xa57758));
            timber(foot+q*2.08,hub+q*1.32,.16,.11,bark);
            panel(hub+q*1.76,hub+v*1.76,hub+up*1.93+v*.17,hub+up*1.93+q*.17,ink(j%2?0x443451:0x2c3049));
            timber(hub+q*1.74,hub+v*1.74,.12,.12,rope);
        }
        for(int sign:{-1,1}){
            const auto sill=foot-back*1.67+up*2.36+along*(sign*.72);
            panel(sill-along*.22,sill+along*.22,sill+along*.22+up*.61,sill-along*.22+up*.61,ink(0xffb145));
            Show(Glimmer,sill+up*.38,1.84,ink(0xff892f,.39f));
        }
        hub-=up*.63;
        timber(hub,hub-back*2.6,.31,.22,oak);
        bankLife.Add({hub-back*2.32,1.f,0,Vane});
    }else if(biome==Abbey){
        // Remnant of a blue rose window. A blind traceried wall, no door.
        const auto center=foot+up*2.53;
        const auto stone=ink(0x6c8495);
        for(int sign:{-1,1}){
            auto pillar=foot+along*(sign*2.09);
            timber(pillar-up*.2,pillar+up*4.52,.46,.28,stone);
            timber(pillar+up*4.52,pillar+up*5.62,.47,.02,rope);
        }
        for(int j=0;j<16;++j){
            auto ring=[&](float idx){return along*FMath::Cos(idx*UE_PI/8)+up*FMath::Sin(idx*UE_PI/8);};
            const auto u=ring(j),v=ring(j+1);
            timber(center+u*2,center+v*2,.22,.22,stone);
            timber(center+u*.6,center+v*.6,.076,.076,rope);
            if(j%2==0)timber(center+u*.6,center+u*2,.09,.09,rope);
            if(j==3||j==4||j==10)continue;
            panel(center+u*.69,center+v*.69,center+v*1.83,center+u*1.83,ink(j%2?0x429ab7:0x3d568e));
            panel(center+u*.55,center+v*.55,center+v*.04,center+u*.04,ink(j%2?0xe3c784:0xffeca0));
        }
        bankLife.Add({center-back*.32,1.7f,0,Candle});
    }else{
        // A dark crown rising from fractured basalt beyond the causeway.
        for(int j=-2;j<=2;++j){
            const auto p=foot+right*j;
            const auto cap=p+up*(3.84-1.28*FMath::Abs(j))+right*(j*.26);
            timber(p-up*.84,cap,.72,.29,ink(0x54375c));
            timber(cap-up*.4,cap,.34,.33,ink(0xb57d61));
            timber(cap,cap+up*1.47,.4,.012,ink(0x9d58ac));
            bankLife.Add({cap,.88f,a*57.3f,Chimes});
        }
    }
};
for(int site=0;site<SiteCount;++site){
    const auto& room=map.sites[site];
    const bool underground=dungeon(r.act,site);
    const auto center=pt(underground?chamber(r.act,site,0):room.p);
    const int biome=sectorOf(site);
    const float radius=underground?map.spans[30+2*(site-6)].radius:room.radius;
    for(int side:{-1,1}){
        for(int n=0;n<16;++n){
            const float phi=(1.41f-.17f*n)*side;
            const auto foot=center+radial(phi,radius+3.64f)-up*.61;
            if(!freeBank(foot,3.3f,biome==Weald?8:6))continue;
            placeBank(foot,biome,phi+UE_PI*.5f);break;
        }
    }
}
// Alternate the landmark side on long stretches of empty bank. Keep
// repetitions sparse, especially with several roads crossing one wetland.
for(int i=0;i<map.spanCount;++i){
    if(i>=30&&i<34)continue;
    const auto& edge=map.spans[i];
    const auto start=pt(map.node[edge.a]),finish=pt(map.node[edge.b]);
    const auto axis=(finish-start).GetSafeNormal();
    const float theta=FMath::Atan2(float(axis.Y),float(axis.X));
    if((finish-start).Size()<16)continue;
    const int sign=i%2?1:-1;
    auto foot=(finish+start)*.5+FVector(-axis.Y,axis.X,0)*sign*(edge.radius+3.48)-up*.61;
    const int biome=fenSector(r.act,{float(foot.X),float(foot.Y)});
    if(biome==Hamlet||!freeBank(foot,3.38f,biome==Weald?8:6))continue;
    placeBank(foot,biome,theta);
}
// Tufts, stepping planks and washes of light remain visible even at minimum
// quality. Short broken strokes keep these well apart from threat circles.
for(int i=0;i<map.spanCount;++i){
    if(i>=30&&i<34)continue;
    const auto& edge=map.spans[i];
    const auto start=pt(map.node[edge.a]),finish=pt(map.node[edge.b]);
    const auto axis=(finish-start).GetSafeNormal();
    const FVector flank(-axis.Y,axis.X,0);
    const int count=FMath::Max(1,int((finish-start).Size()/3.1));
    for(int k=0;k<count;++k){
        const auto spot=start+(finish-start)*((k+.5)/count);
        if(inVault(float(spot.X),float(spot.Y),1.2f))continue;
        const int biome=fenSector(r.act,{float(spot.X),float(spot.Y)});
        constexpr int highlights[]={0xffbe5e,0x91eb89,0xff9357,0xffac59,0x83caee,0xba86e0};
        if((i+k)%4==0){
            Show(Glimmer,spot+up*.008,FVector(2.61,6.8,1),ink(highlights[biome],.121f),black,spin(36));
            if(biome==Weald||biome==Hamlet)bankLife.Add({spot+flank*3,.94f,0,Wisp});
        }
        if(biome==Wharf&&(k+i)%5<2){
            const auto base=spot-up*.036;
            for(int j=-2;j<3;++j){
                const auto center=base+axis*(.53*j)+flank*builder.FRandRange(-.4f,.4f);
                auto width=flank*builder.FRandRange(1.35f,2.04f);
                const auto u=axis*.24;
                const auto color=ink(j%2?0x6d493e:0x875d46);
                panel(center-u-width,center-u+width,center+u+width,center+u-width,color);
                for(int sign:{-1,1}){
                    const auto nail=center+width*(sign*.81)+up*.004;
                    panel(nail-u*.26,nail-flank*.066,nail+u*.26,nail+flank*.066,bark);
                }
            }
        }
        const int side=k%2?1:-1;
        const auto bank=spot+flank*side*edge.radius*.74;
        auto sample=sampleMarsh(map,float(bank.X),float(bank.Y));
        if(sample.road<3||sample.shore<.81f||inVault(float(bank.X),float(bank.Y),1.3f))continue;
        for(int j=0;j<(quality?7:4);++j){
            const auto p=bank+axis*builder.FRandRange(-1.2f,1.2f)+flank*builder.FRandRange(-.66f,.66f)-up*.064;
            const auto u=radial(builder.FRandRange(-3,3),builder.FRandRange(.065f,.18f));
            const auto v=FVector(-u.Y,u.X,.02)*1.55;
            panel(p-u,p-v,p+u,p+v,ink(highlights[biome],builder.FRandRange(.17f,.49f)));
        }
    }
}

// Ground silhouettes tell the same story in the centre of each clearing,
// where the tall scenery on the far bank falls outside the combat camera.
// Keep every fragment below ankle height and outside the encounter centre.
auto tile=[&](FVector p,FVector x,FVector y,C color){
    panel(p-x-y,p+x-y,p+x+y,p-x+y,color*.63f);
    p+=up*.012;
    panel(p-x-y*.89,p+x*.94-y*.93,p+x*.91+y*.95,p-x*.94+y*.97,color);
    p+=up*.007;
    panel(p-x-y*.89,p+x*.94-y*.93,p+x*.94-y*.77,p-x*.93-y*.74,color*1.46f);
};
auto fall=[&](FVector center,int count,int biome,float radius){
    constexpr int plumage[][3]={
        {0x8c9445,0xb2873a,0xdbad49},{0x6ea144,0x90bf57,0x3d8056},
        {0x554047,0x997460,0x7e5c48},{0xb95827,0xe6902c,0xf7bc45},
        {0x48798e,0x467a66,0x448295},{0xa46994,0x895596,0x94628a}
    };
    for(int k=0;k<count;++k){
        const float theta=builder.FRandRange(-UE_PI,UE_PI);
        auto p=center+radial(theta,radius*builder.FRand())+up*builder.FRandRange(.007f,.029f);
        auto tip=radial(theta+.85f,builder.FRandRange(.059f,.26f));
        auto spread=FVector(-tip.Y,tip.X,0)*.54;
        auto stem=p-tip;
        const auto hue=ink(plumage[biome][k%3],builder.FRandRange(.42f,1.19f));
        tip+=p+up*builder.FRandRange(.01f,.084f);
        panel(stem,p+spread,tip,p+up*.03,hue);
        panel(stem,p-spread,tip,p+up*.03,hue*.63f);
    }
};
for(int site:{1,2,3,5,8}){
    const auto base=pt(map.sites[site].p)-up*.041;
    const int biome=sectorOf(site);
    for(int n=0;n<8;++n){
        const float phi=UE_PI*.25f*(n+.31f)+builder.FRandRange(-.139f,.139f);
        const auto u=radial(phi,1),v=FVector(-u.Y,u.X,0);
        const auto p=base+u*((n%2?8.78:11.31)+builder.FRandRange(-.57f,.72f));
        if(biome==Weald){
            // Ferns branching from exposed roots. The trunks themselves
            // remain beyond the walking envelope.
            FVector prev=p+u*1.71;
            auto trunk=prev;
            for(int j=0;j<9;++j){
                float length=1-.081f*j;
                const auto next=prev-u*(.59*length)+v*(.22*FMath::Sin(2.6f*j+n));
                timber(prev,next,.177*length,.138*length,ink(0x695141));
                for(int side:{-1,1}){
                    auto start=next+up*.091*length;
                    auto leafTip=start+(v*(.88*side)-u*.48+up*.136)*length;
                    auto middle=(start+leafTip)*.5;
                    auto hue=ink(j%2?0x579846:0x8dae46);
                    panel(start,middle+u*.13,leafTip,middle+up*.074,hue);
                    panel(start,middle-u*.13,leafTip,middle+up*.074,hue*.57f);
                }
                prev=next;
            }
            fall(trunk,quality?29:14,biome,1.94f);
            bankLife.Add({trunk,.76f,phi*57.3f,Wisp});
            bankLife.Add({p,.91f,phi*57.3f,Reed});
            Show(Glimmer,p+up*.116,3.29,ink(0xc7ea52,.24f));
        }else if(biome==Peat){
            // Dark polygonal cinders with an ember under the raised lip.
            auto seam=p;
            for(int j=0;j<5;++j){
                const auto next=seam-u*builder.FRandRange(.38f,1.11f)+v*builder.FRandRange(-.68f,.68f);
                panel(seam-v*.21,seam+v*.27,next+v*.094,next-v*.166,ink(0x2c202e));
                panel(seam-v*.07+up*.012,seam+v*.04+up*.012,next+v*.01+up*.012,next-v*.06+up*.012,ink(0xc46132));
                seam=next;
                if(j%2==0){
                    auto rock=next+v*builder.FRandRange(.43f,.71f);
                    tile(rock,u*.37,v*.286,ink(0x52424b));
                }
            }
            bankLife.Add({p+up*.086,.71f,phi*57.3f,Steam});
            Show(Glimmer,seam+up*.12,2.76,ink(0xe67631,.29f));
            fall(seam,quality?18:9,biome,1.24f);
        }else if(biome==Hamlet){
            // A fallen wheel, chipped paving and a carpet of orchard leaves.
            const auto wheel=p+up*.085;
            if(n%3==0){
                for(int j=0;j<12;++j){
                    const auto spoke=radial(j*UE_PI/6,1.22f);
                    if((j+n)%7==0)continue;
                    timber(wheel+spoke,wheel+radial((j+1)*UE_PI/6,1.22f),.113,.115,oak);
                    if(j%2)timber(wheel,wheel+spoke,.094,.072,rope*.69f);
                }
                timber(wheel-up*.09,wheel+up*.11,.19,.19,rope);
            }
            for(int j=0;j<12;++j){
                const auto cobble=p-u*(2.3+(j%4)*.59)+v*((j/4)*.85-.81);
                if(builder.FRand()<.26f)continue;
                tile(cobble,u*.277,v*.402,ink(j%2?0x89594b:0x9c6450));
            }
            fall(wheel,quality?61:31,biome,2.06f);
            fall(p-u*2.66,quality?34:17,biome,1.95f);
            bankLife.Add({p,.87f,0,Wisp});
        }else{
            // Boards splayed out from the old watch jetty. Never stack
            // this second set across the planks of a through road.
            if(sampleMarsh(map,float(p.X),float(p.Y)).road<4.12f)continue;
            for(int j=0;j<6;++j){
                auto center=p+v*(.44*j-1.4)+u*(.39*FMath::Sin(n+j*1.81f));
                tile(center,u*builder.FRandRange(.56f,1.34f),v*.205,ink(j%2?0x684237:0x825345));
            }
            fall(p,quality?27:14,biome,1.9f);
        }
    }
}
// Two winding lines of reddish setts survive in the orchard, hinting at
// the street that once led towards the mill.
const auto street=pt(map.sites[5].p)-up*.042;
for(int side:{-1,1})for(int j=-11;j<12;++j){
    if(builder.FRand()<.21f)continue;
    const auto p=street+along*(j*.82)+back*(.67*FMath::Sin(.36f*j)+side*3.69);
    tile(p,back*.29,along*.39,ink(0x754238));
    if(j%3==0)fall(p,14,Hamlet,1.1f);
}
