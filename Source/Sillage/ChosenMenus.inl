// Shared 1600 x 900 frame for the selected menu studies.
void menuFrame(const FString& name,const FString& section,bool hall=false){
    box(-x0,-y0,1600+2*x0,900+2*y0,ink);
    if(hall)atelierArt(13,0,0,1600,900,0,.23f,1,.375f);
    else atelierArt(14,0,0,1600,900,.207f,0,.58f,1);
    fade(0,0,1600,900,opacity(ink,.52f),opacity(ink,.98f),true);
    box(-x0,-y0,1600+2*x0,108+y0,ink);
    ring(84,54,29,amber,5,-HALF_PI,3);star(84,54,22,gilding);
    label(section,138,31,17,amber,0,478);
    title(name,137,67,50,pearl,0,478);
    line({-x0,108},{1600+x0,108},brass);diamond(800,108,8,amber);
}
void menuFoot(){
    box(-x0,818,1600+2*x0,82+y0,ink);
    line({-x0,818},{1600+x0,818},brass);diamond(800,818,6,amber);
}
bool menuBack(){
    const bool hot=over(45,826,214,66);
    arrow(76,859,-1,hot?amber:fog);
    label(u.page==Page::Pilots&&u.padHints?lang(TEXT("B    Back"),TEXT("B    Retour")):SKY_TEXT("Échap    Retour"),101,859,22,hot?jade:pearl,0,151);
    return esc||hot&&click;
}
// Stroked menu symbols use the same reference coordinates as the text.
void menuIcon(int icon,float x,float y,float radius,Color tint){
    auto pt=[&](float a,float b){return XY(x+radius*a,y+radius*b);};
    const float weight=FMath::Max(1.9f,.118f*radius);
    auto seg=[&](float a,float b,float c,float d){line(pt(a,b),pt(c,d),tint,weight);};
    if(icon==0){
        seg(-.96f,-.29f,-.63f,-.29f);seg(-.63f,-.29f,-.19f,-.71f);seg(-.19f,-.71f,-.19f,.71f);
        seg(-.19f,.71f,-.63f,.29f);seg(-.63f,.29f,-.96f,.29f);seg(-.96f,.29f,-.96f,-.29f);
        for(float a:{.54f,.96f})for(int i=-6;i<6;++i){
            const float t=.16f*i;
            seg(a*FMath::Cos(t),a*FMath::Sin(t),a*FMath::Cos(t+.16f),a*FMath::Sin(t+.16f));
        }
    }else if(icon==1||icon==4||icon==6){
        rim20(x-radius,y-radius*.68f,2*radius,1.36f*radius,tint,weight);
        if(icon==4){
            for(int i=-2;i<=2;++i)seg(.35f*i-.075f,-.23f,.35f*i+.075f,-.23f);
            seg(-.51f,.26f,.51f,.26f);
        }else if(icon==1){seg(0,.68f,0,1);seg(-.55f,1,.55f,1);}
        else{seg(-.55f,-.7f,-.55f,-1.09f);seg(-.55f,-1.09f,1.3f,-1.09f);seg(1.3f,-1.09f,1.3f,.32f);}
    }else if(icon==2){
        seg(-.54f,.32f,.55f,-.77f);seg(.55f,-.77f,.91f,-.91f);seg(.91f,-.91f,.77f,-.55f);seg(.77f,-.55f,-.32f,.54f);
        seg(-.83f,.03f,-.03f,.83f);seg(-.43f,.43f,-.9f,.9f);
    }else if(icon==3){
        for(float a:{-1.f,1.f})for(int i=-8;i<8;++i){
            float t=.125f*i;
            seg(t,a*.58f*(1-t*t),t+.125f,a*.58f*(1-(t+.125f)*(t+.125f)));
        }
        ring(x,y,radius*.29f,tint,16,0,weight);
    }else if(icon==5){
        for(float a:{-.41f,.41f}){
            ring(x+radius*a,y-radius*.39f,radius*.32f,tint,14,0,weight);
            seg(a-.49f,.64f,a-.34f,.21f);seg(a-.34f,.21f,a+.34f,.21f);seg(a+.34f,.21f,a+.49f,.64f);seg(a-.49f,.64f,a+.49f,.64f);
        }
    }else if(icon==7){
        seg(-.84f,-.06f,-.21f,.59f);seg(-.21f,.59f,.89f,-.61f);
    }else if(icon==8){
        ring(x,y,radius*.87f,tint,24,0,weight);seg(-.9f,0,.9f,0);
        for(float a:{-1.f,1.f}){seg(0,-.9f,.4f*a,0);seg(.4f*a,0,0,.9f);}
    }else if(icon==9)lock20(x,y,.8f*radius,tint);
    else if(icon==10){
        rim20(x-radius,y-radius,radius*2,radius*2,tint,weight);
        for(int a=-1;a<=1;a++)diamond(x+radius*.54f*a,y+radius*.54f*a,radius*.18f,tint);
    }else if(icon==11){
        for(float a:{-.52f,.04f,.60f}){seg(-.91f,a+.32f,0,a-.32f);seg(0,a-.32f,.91f,a+.32f);}
    }
}
bool menuBtn(float x,float y,float w,float h,const FString& text,bool chosen=false,bool main=false,bool enabled=true,int icon=-1){
    const bool hot=enabled&&over(x,y,w,h);
    const Color tint=enabled?(main?amber:hot||chosen?jade:brass):steel;
    tablet(x,y,w,h,enabled&&main?amber:hot||chosen?azure:deep,tint);
    if(main&&enabled){
        fade(x+8,y+5,w/2-8,h-10,amber,gilding);fade(x+w/2,y+5,w/2-8,h-10,gilding,amber);
        rim20(x+5,y+5,w-10,h-10,hot?ink:brass,hot?2:1);
    }
    if(chosen)diamond(x+w/2,y+h-3,5,tint);
    const Color fontColor=!enabled?opacity(fog,.7f):main?ink:chosen||hot?jade:pearl;
    const float size=main?28:25;
    const float space=icon<0?0:37;
    if(icon>=0){
        const float extent=FMath::Min(w-space-21,width(text,size)*u.access.textScale());
        menuIcon(icon,x+(w-extent-space)*.5f+11,y+h/2,12,fontColor);
    }
    label(text,x+(w+space)/2,y+h/2,size,fontColor,.5f,w-space-21);
    return hot&&click;
}
void menuFace(int hero,float x,float y,float size){
    box(x,y,size,size,deep);
    atelierArt(FMath::Clamp(hero,0,8),x,y,size,size,.19f,.15f,.62f,.62f);
    rim20(x,y,size,size,brass);
}
void menuKits(int hero,float x,float y,bool available){
    const TCHAR* names[]={TEXT("I"),TEXT("II"),TEXT("III")};
    const auto active=u.collection.rack.wardrobe.active[hero];
    for(int j=0;j<3;++j){
        const bool pick=menuBtn(x+j*58,y,51,50,names[j],active==j,false,available);
        if(available&&active!=j&&(pick||u.key==EKeys::Gamepad_FaceButton_Left&&j==(active+1)%3))request(Action::SwitchKit,j);
    }
}
void pilots(){
    const int delta=dx?dx:dy;
    if(delta){u.pilot=(u.pilot+delta+9)%9;u.sound=1;}
    const int k=u.pilot;
    const bool open=p.pilots&(1u<<k);
    box(-x0,-y0,1600+2*x0,900+2*y0,ink);
    atelierArt(14,0,0,1600,900,.291f,0,.58f,1);
    fade(0,0,1600,360,opacity(ink,.90f),opacity(ink,.19f),true);
    fade(0,360,1600,370,opacity(ink,.19f),ink,true);box(0,730,1600,100,ink);
    fade(0,0,390,730,opacity(ink,.75f),opacity(ink,0));fade(1210,0,390,730,opacity(ink,0),opacity(ink,.75f));
    label(lang(TEXT("P L A Y   S O L O    /    C A M P A I G N"),TEXT("J O U E R   E N   S O L O   /   C A M P A G N E")),800,46,19,amber,.5f);
    title(fr(flight::Pilots[k].name),800,95,70,pearl,.5f,930);
    const int effort[]={1,2,1,3,1,2,2,3,3};
    int grade=effort[k];
    label(grade==1?lang(TEXT("Easy to learn"),TEXT("Accessible")):grade==2?lang(TEXT("Intermediate"),TEXT("Intermédiaire")):lang(TEXT("Advanced"),TEXT("Avancé")),807,151,21,amber,1,195);
    for(int j=0;j<3;++j)diamond(837+j*22,151,6,j<grade?amber:steel);
    for(int side:{-1,1}){
        const int id=(k+side+9)%9;
        const float cx=800+side*522;
        const bool warm=over(cx-195,164,390,423);
        atelierArt(id,cx-190,164,380,380,0,0,1,1,warm?1.f:.52f);
        if(!(p.pilots&(1<<id)))lock20(cx,196,16,amber);
        arrow(cx+side*139,560,side,warm?jade:gilding);
        label(fr(flight::Pilots[id].name),cx,560,27,warm?jade:pearl,.5f,247);
        if(warm&&click){u.pilot=id;u.sound=1;return;}
    }
    for(int j=0;j<3;++j){
        const double radius=168+j*12;
        for(int a=0;a<48;++a){
            auto pos=[&](int n){return XY(800+radius*FMath::Cos(PI*n/24),573+(23+j*3)*FMath::Sin(PI*n/24));};
            line(pos(a),pos(a+1),opacity(amber,j==1?.52f:.26f),2);
        }
    }
    float sway=u.access.reducedMotion?0:3*FMath::Sin(u.time*1.45f);
    atelierArt(k,519+sway,73,562,562);
    if(!open)lock20(800,421,36,amber);
    label(open?FString(heroRhythm(k)):fr(flight::Unlock[k]),800,624,24,open?fog:amber,.5f,1200);
    const FString keyText[]={lang(TEXT("Automatic"),TEXT("Automatique")),
        u.padHints?lang(TEXT("Y   Powers"),TEXT("Y   Pouvoirs")):bind(Power),shiftKey()};
    const FString moves[]={heroAttack(k),fr(flight::Powers[k].name),fr(flight::Skills[k].name)};
    for(int j=0;j<3;++j){
        float x=143+442*j;
        bool hot=over(x,662,430,88);
        box(x,662,430,88,hot?azure:deep);rim20(x,662,430,88,hot?jade:steel);
        if(j==0)weapon(x+43,706,21,k,amber);
        if(j==1)star(x+43,706,20,amber);
        if(j==2)menuIcon(11,x+43,706,19,amber);
        label(keyText[j],x+81,690,20,jade,0,291);
        label(moves[j],x+81,722,24,pearl,0,291);
        arrow(x+398,706,1,fog);
        if(hot&&click){if(j==2){u.helpReturn=Page::Pilots;set(Page::Abilities);}else openSheet(Page::Pilots,1);return;}
    }
    if(u.key==EKeys::P||u.key==EKeys::Gamepad_FaceButton_Top){openSheet(Page::Pilots,1);return;}
    if(u.key==EKeys::LeftShift||u.key==EKeys::RightShift){u.helpReturn=Page::Pilots;set(Page::Abilities);}
    menuFoot();
    if(menuBack()){if(!open)u.pilot=0;set(Page::Home);return;}
    if((menuBtn(287,831,160,56,u.padHints?TEXT("RT   Talents"):SKY_TEXT("T   Talents"),false,false,open)||u.key==EKeys::T||u.key==EKeys::Gamepad_RightTrigger)&&open){openTalents(Page::Pilots);return;}
    if((menuBtn(469,831,199,56,lang(TEXT("I   Armory"),TEXT("I   Armurerie")),false,false,open)||u.key==EKeys::I)&&open){
        u.back=Page::Pilots;u.atelierEntry=0;set(Page::Armory);
    }
    menuKits(k,694,834,open);
    label(SKY_TEXT("Graine"),897,859,22,fog,0,98);
    box(995,832,154,53,deep);rim20(995,832,154,53,over(995,832,154,53)?jade:steel);
    label(u.seed?FString::Printf(TEXT("%u"),u.seed):TEXT("Auto"),1072,859,21,pearl,.5f,139);
    int number=digit(u.key);
    if(number>=0&&uint64(u.seed)*10+number<=MAX_uint32)u.seed=u.seed*10+number;
    if(u.key==EKeys::BackSpace)u.seed/=10;
    if(u.key==EKeys::Delete||hit(995,832,154,53))u.seed=0;
    menuIcon(10,1190,859,12,over(1160,832,61,53)?jade:pearl);
    if(hit(1160,832,61,53))u.seed=uint32(FMath::RandRange(100000,999999));
    if((menuBtn(1245,826,300,66,open?SKY_TEXT("Au combat"):SKY_TEXT("Héros verrouillé"),false,true,open,2)||accept)&&open)request(Action::Start);
}
