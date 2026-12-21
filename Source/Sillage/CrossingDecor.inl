// Contact roots are baked in Wetlands. Only draw the upper silhouettes near
// the camera, cutting a canopy away if it would hide a hero or a danger.
for(const auto& item:flight::groveObjects(r.act)){
    const auto root=pt(item.box.p);
    if((root-listener).SizeSquared2D()>72*72)continue;
    const auto axis=pt(item.box.axis);
    const auto flank=FVector::CrossProduct(FVector::UpVector,axis);
    const auto lift=FVector::UpVector;
    const auto rot=axis.Rotation();
    const auto hides=[&](flight::V pos,double width){
        const auto delta=pt(pos)-root;
        return delta.X>-.8&&delta.X<7.4&&FMath::Abs(delta.Y)<width;
    };
    const bool house=item.kind==flight::GroveKind::Lodge;
    const double width=house?4.4:2.52*item.size;
    bool cut=hides(r.p,width);
    if(ui.lobby.playing)for(int i=0;i<4&&!cut;++i)
        if(ui.lobby.mask&(1<<i))cut=hides(ui.lobby.party[i].pose.p,width);
    if(modules6){
        cut|=inDangerSight(r,root,width);
        // Terrain cuts use the same measured footprint, never a hidden wall.
        if(item.kind==flight::GroveKind::Rampart){
            Landmark(sector6,5,root-lift*.08,FVector(1,1,cut?.27:1.),rot,silk);
            continue;
        }
        if(item.kind==flight::GroveKind::Headstone){
            Landmark(sector6,4,root-lift*.07,FVector(1,1,cut?.33:1.),rot,silk);
            continue;
        }
        if(!house){
            const bool alternate=item.kind!=flight::GroveKind::Cedar;
            if(!cut)Landmark(sector6,alternate?1:0,root-lift*.11,FVector(item.size),rot,silk);
            else Show(Ray,root+lift*.016,FVector(2*item.box.half.x,2*item.box.half.y,1),ink(DistrictLight[sector6].ridge),black,rot);
            if(!cut&&quality)Landmark(sector6,6,root-axis*.83-lift*.113,FVector(.72*item.size),rot,silk);
            continue;
        }
    }
    if(item.kind==flight::GroveKind::Rampart){
        for(int end:{-1,1})Show(MarshRush,root+flank*(end*2.59)+axis*.51,.83,silk);
        // Broken limestone wall. The base is continuous and matches the box.
        for(int row=0;row<3;++row)for(int stone=-2;stone<=2;++stone){
            if(row==2&&stone>=0)continue;
            Show(Grave,root+flank*(stone*1.07)+lift*(row*.51-.19),FVector(.67,.64,.62),
                ink(row==2?0xc4beac:0x807c75),black,rot);
        }
    }else if(item.kind==flight::GroveKind::Headstone){
        Show(FenGrave,root-lift*.13,.92,ink(0xb3c1bc),black,rot);
        Show(Mire,root-axis*.74-lift*.05,.63,ink(0x696c46),black,rot);
    }else if(house){
        const float scale=item.size/1.36f;
        if(!cut&&modules6)Facade(sector6,root-lift*.063,axis,scale);
        else if(!cut)Show(MarshLodge,root-lift*.24,item.size,
                     scale<.94f?ink(0xebae77):ink(0xb9cdcc),ink(0x0a0a13),rot);
        else{
            Show(Ray,root+lift*.012,FVector(4.96*scale,6.30*scale,1),ink(0x423027),black,rot);
            for(int sign:{-1,1}){
                Show(Ray,root+lift*.04+axis*(2.36*scale*sign),FVector(.24,6.3*scale,1),ink(0xc39369),black,rot);
                Show(Ray,root+lift*.04+flank*(3.03*scale*sign),FVector(4.96*scale,.24,1),ink(0xc39369),black,rot);
            }
        }
        const auto torch=root-axis*(4.42*scale)+flank*(2.44*scale);
        Show(Brazier,torch-lift*.1,.87,silk,black,rot);
        Show(Glimmer,torch+lift*1.13,2.6,ink(0xffaa47,.57f));
        for(int post:{-1,1}){
            const auto sill=root+flank*(3.01*post*scale);
            if(modules6)Landmark(sector6,6,sill-lift*.123,FVector(.93),rot,silk);
            else for(int herb=0;herb<4;++herb)
                Show(MarshRush,sill+axis*(herb-2.),.85,silk,black,spin(herb*53));
        }
    }else if(!cut){
        const bool willow=item.kind==flight::GroveKind::Willow;
        const bool dead=item.kind==flight::GroveKind::Dead;
        Show(dead?Snag:willow?Willow:MarshCedar,root-lift*.28,item.size,
             ink(dead?0xb98466:willow?0xb4c982:0x98bd85),ink(0x050907),rot);
    }
}
