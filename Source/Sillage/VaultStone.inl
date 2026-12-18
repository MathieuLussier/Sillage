// Additional triangles in the cached terrain mesh. Walls follow the exact
// capsule/disc union. The camera faces +X, so the near wall is cut away.
for(int site:{6,7})if(dungeon(r.act,site)){
    const auto center=pt(map.sites[site].p);
    const auto mouth=pt(chamber(r.act,site,0));
    const auto mid=pt(chamber(r.act,site,1));
    const float room=map.sites[site].radius;
    const int family=wide?hallFamily(r.act,site):site==7?0:2;
    // Crypt, mycelium grotto, submerged temple, iron gaol. Each combines
    // a distinct value range and silhouette so hue is never the only cue.
    struct Masonry{int floor,trim,shade,torch,runner;};
    constexpr Masonry palettes[]={
        {0x504c69,0xaf8c66,0x191626,0xffaf4a,0x6c293c},
        {0x30444c,0x6bd790,0x12202d,0x69ffc1,0x265a49},
        {0x365759,0x6fb4a5,0x112028,0x48ffe4,0x215755},
        {0x533b38,0xc07d49,0x221922,0xff9534,0x343039}
    };
    const auto& palette=palettes[family];
    const C slate=ink(palette.floor),edge=ink(palette.trim),night=ink(palette.shade),flame=ink(palette.torch,1.7f);
    const auto& alcove=map.annex[site-6];
    const float landing=map.spans[30+2*(site-6)].radius;
    const FVector east(1,0,0),north(0,1,0);
    auto face=[&](FVector a,FVector b,FVector c,FVector d,C hue){
        int base=vertices.Num();
        for(auto p:{a,b,c,d}){
            vertices.Add(p*100);
            pigments.Add(hue.ToFColor(false));
            uv.Emplace((p.X+p.Z)*.18,p.Y*.18);
        }
        indices.Append({base,base+1,base+2,base,base+2,base+3});
    };
    // Mortar joints, lit bevel, shaded faces. No per-block actor or draw.
    auto brick=[&](FVector p,FVector x,FVector y,double h,C hue){
        const auto v=up*h;
        face(p-x-y,p+x-y,p+x-y+v,p-x-y+v,hue*.56f);
        face(p-x+y,p+x+y,p+x+y+v,p-x+y+v,hue*.74f);
        face(p-x-y,p-x+y,p-x+y+v,p-x-y+v,hue*.78f);
        face(p+x-y,p+x+y,p+x+y+v,p+x-y+v,hue*.47f);
        p+=v;
        face(p-x-y,p-x+y,p+x+y,p+x-y,hue);
        p+=up*.002;
        face(p-x-y,p+x-y,p+x*.94-y*.93,p-x*.94-y*.93,hue*1.15f);
    };
    FRandomStream cutter(71+site*41+r.act.plan);
    auto pave=[&](FVector p,FVector x,FVector y,C hue){
        const auto a=x*.97,b=y*.957;
        face(p-x-y,p+x-y,p+x+y,p-x+y,night);
        p+=up*.004;
        face(p-a-b,p+a-b,p+a+b,p-a+b,hue);
        const auto rim=p+up*.002;
        face(rim-a-b,rim+a-b,rim+a-b*.91,rim-a-b*.91,hue*1.34f);
        face(rim+a+b,rim-a+b,rim-a+b*.89,rim+a+b*.89,hue*.65f);
    };
    auto wall=[&](FVector p,FVector out,double breadth,int col){
        // Reject masonry inside any other passage, including an adjoining room.
        const auto foot=p+out*.42;
        if(sampleMarsh(map,float(foot.X),float(foot.Y)).shore>-.22f)return;
        // Also protect the sides of the block at the mouth of an alcove.
        if(wide){
            const FVector tangent(-out.Y,out.X,0);
            for(double side:{-1.,1.}){
                const auto test=foot+tangent*(side*breadth*.92);
                if(sampleMarsh(map,float(test.X),float(test.Y)).shore>.12f)return;
            }
        }
        const FVector across(-out.Y,out.X,0);
        const auto x=across*breadth,y=out*.57;
        const int tiers=out.X<-.44?1:out.X<.16?3:5;
        const auto base=p+out*.66-up*.29;
        brick(base,x*1.04,y,.83,night);
        for(int j=0;j<tiers;++j){
            const auto st=base+up*(.64*j+.19);
            const C hue=slate*cutter.FRandRange(.72f,1.15f);
            if((j+col)%3==0){
                brick(st-x*.5,x*.482,y*.97,.612,hue);
                brick(st+x*.5,x*.482,y*.97,.612,hue*.8f);
            }else brick(st,x*.98,y,.612,hue);
        }
        const auto cap=base+up*(.64*tiers+.19);
        brick(cap,x*1.01,y*1.1,.17,slate*1.39f);
        if(wide&&tiers>1){
            if(family==0&&col%2==1){
                // Narrow tomb niches below a stepped keystone.
                const auto niche=base-out*.56+up*.47;
                brick(niche,across*(breadth*.74),out*.045,1.16,night);
                brick(niche+up*1.12,across*(breadth*.87),out*.093,.11,edge);
                Show(FenGrave,niche+out*.056,.67,ink(0xcab495),black,out.Rotation());
            }else if(family==1){
                // The grotto swallows the masonry in strata of wide caps.
                auto lip=cap+up*.086;
                Show(MarshRoot,lip, .49,ink(0x81c7ac),black,across.Rotation());
                if(col%2){
                    Show(MarshCap,lip,1.58,ink(0xacffb7),ink(0x092619),out.Rotation());
                    Show(Glimmer,lip+up*.79,2.96,flame*.29f);
                    bankLife.Add({lip,1,0,Spore});
                }
            }else if(family==2&&col%2){
                // Gold facets stand proud of a glazed turquoise lancet.
                const auto glass=base-out*.57+up*(tiers*.34);
                Show(Bolt,glass,FVector(.062,breadth*.62,tiers*.31),ink(0x3087a2),ink(0x134a68),out.Rotation());
                Show(Bolt,glass-out*.061,FVector(.081,breadth*.41,tiers*.16),ink(0xeab865),ink(0x311a0a),out.Rotation());
                Show(Glimmer,glass-out*.09,2.37,flame*.33f);
            }else if(family==3&&col%4){
                const auto cell=base-out*.56+up*.31;
                brick(cell,across*(breadth*.96),out*.06,.64*tiers-.26,night);
                for(int k=-2;k<=2;++k){
                    const auto bar=cell+across*(breadth*.39*k)-out*.088;
                    brick(bar,across*.057,out*.068,tiers*.64-.19,ink(k%2?0x595051:0x756459));
                }
                for(double z:{.21,.64*tiers-.45})brick(cell+up*z-out*.147,across*breadth,out*.042,.09,edge);
                if(col%3==1)bankLife.Add({cap-out*.82,1.3f,0,ChainLamp});
            }
        }
        if(col%4==0){
            const auto pillar=base+out*.19;
            const double height=tiers*.68+.59;
            brick(pillar,across*.58,out*.78,height,night);
            for(double z:{.53,height-.17})brick(pillar+up*z,across*.64,out*.82,.13,edge);
            // Blind buttresses only. Reserve a complete lintel for an actual exit.
            if(tiers>1)brick(pillar+out*.49,across*.42,out*.72,height*.86,slate);
            const auto light=pillar+up*height;
            if(wide&&family==1){
                Show(MarshCap,light,1.43,silk,flame*.06f);
                bankLife.Add({light,1.23f,0,Spore});
            }else if(wide&&family==2){
                Show(Bolt,light+up*.56,FVector(.37,.37,.86),ink(0x5effe9),flame*.23f);
                Show(Edge,light+up*.41,.46,ink(0xdda855));
            }else Show(Brazier,light,.73,silk,flame*.08f);
            Show(Glimmer,light+up*.79,2.28,flame*.5f);
            Show(Glimmer,p-out*.65+up*.045,4.48,flame*.19f);
        }
    };
    for(int hall=0;hall<2;++hall){
        const auto a=hall?mid:mouth,b=hall?center:mid;
        const auto dir=(b-a).GetSafeNormal();
        const FVector flank(-dir.Y,dir.X,0);
        const double radius=map.spans[30+2*(site-6)+hall].radius;
        const auto z=up*(hall?-.056:-.069);
        const auto run=(b-a)/14.;
        for(int j=0;j<14;++j){
            const auto p=a+run*(j+.5);
            for(int k=-4;k<=4;++k){
                const auto tile=p+flank*(2*radius*k/9.)+z;
                const bool runner=FMath::Abs(k)<=1;
                C tint=runner?ink(palette.runner):slate;
                pave(tile,run*.499,flank*(radius/9.),tint*cutter.FRandRange(.78f,1.2f));
            }
            for(int sign:{-1,1}){
                const auto border=p+flank*(sign*radius/3.)+z+up*.01;
                if(wide&&family==1){
                    Show(Needle,border,FVector(run.Size()*.48,.14,1),edge*.72f,black,dir.Rotation());
                    if(j%3)Show(Mire,border,.54,ink(0x92dc8e),black,spin(j*43));
                }else{
                    Show(Ray,border,FVector(run.Size(),.075,1),edge,black,dir.Rotation());
                    if(wide&&family==3&&j%3==1)for(int n=-3;n<=3;++n)
                        Show(Ray,border+dir*(n*.18)+flank*(sign*.46),FVector(.097,.74,1),night,black,dir.Rotation());
                }
                if(j%2==0)wall(p+run*.5+flank*(sign*radius),flank*sign,run.Size(),j/2+hall*7);
            }
        }
    }
    // The two corridors turn around a shared disc. This stone landing
    // covers the whole turn, including the outer wedge between the strips.
    for(int sector=0;sector<32;++sector){
        const auto a=radial(UE_TWO_PI*sector/32,1),b=radial(UE_TWO_PI*(sector+1)/32,1);
        const auto p=mid-up*.09;
        face(p+a*.18,p+a*(landing+.09),p+b*(landing+.09),p+b*.18,slate*.75f);
        face(p+a*(landing-.32)+up*.005,p+a*(landing-.08)+up*.005,
             p+b*(landing-.08)+up*.005,p+b*(landing-.32)+up*.005,edge*.72f);
        const auto unit=(a+b).GetSafeNormal();
        if(unit.X>.68||(wide&&unit.X<-.68))wall(mid+unit*landing,unit,landing*.101,sector);
    }
    if(alcove.radius){
        // The floor follows the exact round room and 3.6 m half-width of
        // closestTrail. Stop under the other floors to avoid coplanar z-fight.
        const auto end=pt(alcove.p);
        const auto axis=(end-mid).GetSafeNormal(),stepX=(end-mid)/12.;
        for(int n=0;n<12;++n){
            const auto q=mid+stepX*(n+.5);
            for(int j=-2;j<=2;++j){
                auto pos=q+north*(1.44*j)-up*.074;
                pave(pos,stepX*.499,north*.72,slate*cutter.FRandRange(.52f,.87f));
            }
            for(int sign:{-1,1})wall(q+north*(3.6*sign),north*sign,.68,n);
        }
        const auto floor=end-up*.045;
        for(int j=0;j<24;++j){
            const auto a=radial(UE_TWO_PI*j/24,1),b=radial(UE_TWO_PI*(j+1)/24,1);
            auto pos=floor+up*.005;
            face(floor,floor+a*alcove.radius,floor+b*alcove.radius,floor,night);
            face(pos+a*.16,pos+a*(alcove.radius-.06),pos+b*(alcove.radius-.06),pos+b*.16,
                slate*cutter.FRandRange(.63f,.95f));
            auto u=(a+b).GetSafeNormal();
            wall(end+u*alcove.radius,u,.791,j);
            if(j%4==0)Show(Needle,end+u*3.21-up*.022,FVector(1.59,.29,1),edge*.71f,black,u.Rotation());
        }
        Show(Edge,end-up*.013,4.85,edge*.81f);
        for(int j=0;j<3;++j){
            const auto fragment=mid+axis*(landing-.57+1.17*j)-up*.018;
            Show(Ray,fragment,FVector(.19,.19,1),edge*.67f,black,spin(45));
        }
    }
    const auto rise=(mid-mouth).GetSafeNormal();
    const FVector cross(-rise.Y,rise.X,0);
    for(int j=0;j<5;++j){
        const auto sill=mouth-rise*(.34+j*.68)-up*(.08+.009*j);
        face(sill-rise*.34-cross*4.2,sill+rise*.34-cross*4.2,sill+rise*.34+cross*4.2,sill-rise*.34+cross*4.2,slate*(.83f+.06f*j));
        Show(Ray,sill+rise*.27+up*.006,FVector(.095,8.4,1),edge,black,rise.Rotation());
    }
    // Mosaic and central rosette. Quieter colours under the live seal.
    const int reach=wide?FMath::CeilToInt((room+.22f)/1.57f):12;
    for(int i=-reach;i<=reach;++i)for(int j=-reach;j<=reach;++j){
        const auto xy=east*(i*1.57)+north*(j*1.57);
        if(xy.Size()>room+.22)continue;
        C hue=slate*cutter.FRandRange(.72f,1.04f);
        if(xy.Size()>room-3.4)hue*=.69f;
        const auto p=center+xy-up*.038;
        pave(p,east*.785,north*.785,hue);
        if(wide&&family==1){
            if(xy.Size()>room-2.84&&cutter.FRand()<.27f){
                Show(Mire,p,.93,silk);
                bankLife.Add({p,.96f,0,Spore});
            }
            if((i+j)%5==0)Show(Disc,p+up*.012,FVector(.51,.28,1),night*.88f,black,spin(33*j));
        }else if(wide&&family==2){
            if((i+j)%4==0){
                Show(Ray,p+up*.012,FVector(.84,.84,1),ink(0xa38351),black,spin(45));
                Show(Ray,p+up*.018,FVector(.66,.66,1),ink(0x25637e),black,spin(45));
            }
        }else if((i+j)%3==0)Show(Ray,p+up*.012,FVector(.23,.23,1),edge*.65f,black,spin(45));
    }
    for(int i=0;i<48;++i){
        const auto axis=radial(UE_TWO_PI*i/48,1);
        wall(center+axis*room,axis,room*.066,i);
        if(i%6==0&&!(wide&&family==3)){
            Show(Needle,center+axis*3.42-up*.012,FVector(2.45,.51,1),edge*.59f,black,axis.Rotation());
            Show(Needle,center+axis*4.74-up*.012,FVector(1.19,.18,1),edge*.59f,black,axis.Rotation());
        }
    }
    if(wide){
        // Reprise the wall motifs as flush inlays, visible from the middle
        // of even the largest arena. No pillar or cell blocks the way.
        const auto floor=center-up*.011;
        for(int j=0;j<8;++j){
            const float theta=j*UE_PI*.25f;
            const auto u=radial(theta,1),v=FVector(-u.Y,u.X,0);
            const auto p=floor+u*8.14;
            if(family==0){
                // Slate tomb lids with gilt nameplates.
                const auto q=p-up*.014;
                face(q-u*1.29-v*.62,q-u*1.29+v*.62,q+u*1.29+v*.62,q+u*1.29-v*.62,night);
                face(p-u*1.21-v*.55,p-u*1.21+v*.55,p+u*1.21+v*.55,p+u*1.21-v*.55,slate*.69f);
                Show(Ray,p+u*.47+up*.004,FVector(.61,.61,1),edge*.74f,black,spin(theta*57.3f+45));
                for(int k=0;k<3;++k)Show(Ray,p-u*(.17+k*.18)+up*.004,FVector(.043,.87-k*.13,1),edge*.69f,black,u.Rotation());
            }else if(family==1){
                Show(Mire,p,.94,ink(0x95d1b2));
                Show(MarshCap,p,.73,ink(0x81ffc8));
                Show(Glimmer,p+up*.19,2.99,flame*.21f);
                bankLife.Add({p,1.02f,0,Spore});
                for(int k=0;k<3;++k){
                    const auto stem=p+v*(k-1)*.55;
                    Show(Needle,stem-u*.74,FVector(.94,.23,1),edge*.61f,black,spin(theta*57.3f-k*8+12));
                }
            }else if(family==2){
                // Lapidary blue rosettes repeat the submerged rose window.
                for(int k=0;k<12;++k){
                    const auto t=radial(k*UE_PI/6,1);
                    const auto q=radial((k+1)*UE_PI/6,1);
                    face(p+t*.33,p+t*1.73,p+q*1.73,p+q*.33,ink(k%2?0x29848e:0x31537a));
                }
                Show(Edge,p+up*.004,1.79,ink(0xc89d54));
                Show(Disc,p+up*.004,.31,ink(0xe3b863));
                Show(Glimmer,p+up*.09,2.61,flame*.13f);
            }else if(j%2){
                // Broken iron links trail away from the central grate.
                for(int n=-1;n<=5;++n){
                    const auto link=floor+u*(4.42+n*.81)+v*(.27*FMath::Sin(n*1.5f+j));
                    Show(Ring,link,FVector(.67,n%2?.36:.18,1),edge*.52f,black,u.Rotation());
                    Show(Edge,link+up*.003,FVector(.61,n%2?.33:.17,1),edge*.93f,black,u.Rotation());
                }
                Show(Glimmer,p+up*.17,3.61,ink(0xdf8136,.19f));
            }
        }
    }
    if(wide&&family==3){
        for(int i=-7;i<=7;++i){
            const auto line=center+north*(.45*i)-up*.012;
            Show(Ray,line,FVector(6.4,.17,1),night);
            for(int sign:{-1,1})Show(Ray,line+east*(3.06*sign)+up*.004,FVector(.18,.22,1),edge);
        }
    }else for(float radius:{1.94f,2.1f,5.61f,5.86f,room-2.6f})
        Show(Edge,center-up*.012,radius,edge*.73f);
}
