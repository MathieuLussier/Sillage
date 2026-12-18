// Attach the equipment to the same articulated pivots used by the hero mesh.
    auto fitting=[&](int slot,int mesh,FVector point,double size,FRotator orientation){
        uint16 item=heirlooms.pieces[slot];
        if(!item)return;
        constexpr int palette[]={0,0xff7043,0x67ebdb,0xa790ff};
        C hue=ink(palette[flight::design(item)]);
        C glow=hue*(.04f+flight::grade(item)*.076f);
        if(slot!=3){point=jointAt(point);orientation=(spine*orientation.Quaternion()).Rotator();}
        point.Z+=bob;
        Show(mesh,pos+root.RotateVector(point)*scale,size*scale,hue*.69f+silk*.29f,light+glow,(root*orientation.Quaternion()).Rotator());
    };
    fitting(1,CrestHelm,{0,0,1.78*h},w,FRotator::ZeroRotator);
    for(int side:{-1,1}){
        fitting(2,Pauldrons,{0,side*.39*w,1.31*h},.87*w,FRotator(0,0,side*8.f));
        const auto& leg=legs[side>0];
        fitting(3,Sabatons,FVector(0,side*.18*w,.84*h+raises[side>0]-bob)+leg.RotateVector({0,0,-.66*h}),w,leg.Rotator());
    }
    // Slot 0 modifies combat. Each class already carries its own weapon in hand.
    fitting(4,Gem,{.08,-.50*w,1.16*h},.92,FRotator::ZeroRotator);
    fitting(5,Gem,{.32,0,1.36*h},1.33,FRotator::ZeroRotator);
