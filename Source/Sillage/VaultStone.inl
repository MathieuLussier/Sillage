// Additional triangles in the cached terrain mesh. Walls follow the exact
// capsule/disc union. The camera faces +X, so the near wall is cut away.
for(int site:{6,7})if(dungeon(r.act,site)){
    const auto center=pt(map.sites[site].p);
    const auto mouth=pt(chamber(r.act,site,0));
    const auto mid=pt(chamber(r.act,site,1));
    const float room=map.sites[site].radius;
    const bool crypt=site==7;
    const C slate=ink(crypt?0x504c69:0x365759),edge=ink(crypt?0xaf8c66:0x6fb4a5);
    const C night=ink(crypt?0x191626:0x112028),flame=ink(crypt?0xffaf4a:0x48ffe4,1.7f);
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
        if(col%4==0){
            const auto pillar=base+out*.19;
            const double height=tiers*.68+.59;
            brick(pillar,across*.58,out*.78,height,night);
            for(double z:{.53,height-.17})brick(pillar+up*z,across*.64,out*.82,.13,edge);
            // Blind buttresses only. Reserve a complete lintel for an actual exit.
            if(tiers>1)brick(pillar+out*.49,across*.42,out*.72,height*.86,slate);
            const auto light=pillar+up*height;
            Show(Brazier,light,.73,silk,flame*.08f);
            Show(Glimmer,light+up*.79,2.28,flame*.5f);
            Show(Glimmer,p-out*.65+up*.045,4.48,flame*.19f);
        }
    };
    for(int hall=0;hall<2;++hall){
        const auto a=hall?mid:mouth,b=hall?center:mid;
        const auto dir=(b-a).GetSafeNormal();
        const FVector flank(-dir.Y,dir.X,0);
        const double radius=hall?5.4:6.25;
        const auto z=up*(hall?-.056:-.069);
        const auto run=(b-a)/14.;
        for(int j=0;j<14;++j){
            const auto p=a+run*(j+.5);
            for(int k=-4;k<=4;++k){
                const auto tile=p+flank*(2*radius*k/9.)+z;
                const bool runner=FMath::Abs(k)<=1;
                C tint=runner?ink(crypt?0x6c293c:0x215755):slate;
                pave(tile,run*.499,flank*(radius/9.),tint*cutter.FRandRange(.78f,1.2f));
            }
            for(int sign:{-1,1}){
                const auto border=p+flank*(sign*radius/3.)+z+up*.01;
                Show(Ray,border,FVector(run.Size(),.075,1),edge,black,dir.Rotation());
                if(j%2==0)wall(p+run*.5+flank*(sign*radius),flank*sign,run.Size(),j/2+hall*7);
            }
        }
    }
    // The two corridors turn around a shared disc. This stone landing
    // covers the whole turn, including the outer wedge between the strips.
    for(int sector=0;sector<32;++sector){
        const auto a=radial(UE_TWO_PI*sector/32,1),b=radial(UE_TWO_PI*(sector+1)/32,1);
        const auto p=mid-up*.09;
        face(p+a*.18,p+a*6.34,p+b*6.34,p+b*.18,slate*.75f);
        face(p+a*5.93+up*.005,p+a*6.17+up*.005,p+b*6.17+up*.005,p+b*5.93+up*.005,edge*.72f);
        const auto unit=(a+b).GetSafeNormal();
        if(unit.X>.68)wall(mid+unit*6.25,unit,.63,sector);
    }
    const auto rise=(mid-mouth).GetSafeNormal();
    const FVector cross(-rise.Y,rise.X,0);
    for(int j=0;j<5;++j){
        const auto sill=mouth-rise*(.34+j*.68)-up*(.08+.009*j);
        face(sill-rise*.34-cross*4.2,sill+rise*.34-cross*4.2,sill+rise*.34+cross*4.2,sill-rise*.34+cross*4.2,slate*(.83f+.06f*j));
        Show(Ray,sill+rise*.27+up*.006,FVector(.095,8.4,1),edge,black,rise.Rotation());
    }
    // Mosaic and central rosette. Quieter colours under the live seal.
    for(int i=-12;i<=12;++i)for(int j=-12;j<=12;++j){
        const auto xy=east*(i*1.57)+north*(j*1.57);
        if(xy.Size()>room+.22)continue;
        C hue=slate*cutter.FRandRange(.72f,1.04f);
        if(xy.Size()>room-3.4)hue*=.69f;
        const auto p=center+xy-up*.038;
        pave(p,east*.785,north*.785,hue);
        if((i+j)%3==0)Show(Ray,p+up*.012,FVector(.23,.23,1),edge*.65f,black,spin(45));
    }
    for(int i=0;i<48;++i){
        const auto axis=radial(UE_TWO_PI*i/48,1);
        wall(center+axis*room,axis,room*.066,i);
        if(i%6==0){
            Show(Needle,center+axis*3.42-up*.012,FVector(2.45,.51,1),edge*.59f,black,axis.Rotation());
            Show(Needle,center+axis*4.74-up*.012,FVector(1.19,.18,1),edge*.59f,black,axis.Rotation());
        }
    }
    for(float radius:{1.94f,2.1f,5.61f,5.86f,room-2.6f})
        Show(Edge,center-up*.012,radius,edge*.73f);
}
