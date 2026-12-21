// Home A. Use the same art on the banner and the destination tiles as in the atelier.
void home(){
    u.back=Page::Home;
    box(-x0,-y0,1600+2*x0,900+2*y0,hex(0x07111e));
    // The hero in the library panorama stays on the right third of the safe frame.
    atelierArt(12,0,0,1600,783,.212f,0,.663f,1);
    fade(0,241,1600,543,opacity(ink,0),hex(0x07111e),true);
    box(0,0,65,822,hex(0x08101c));
    fade(65,0,399,822,hex(0x08101c),opacity(hex(0x07121f),.94f));
    fade(464,0,608,822,opacity(hex(0x07121f),.94f),opacity(ink,0));
    bank();
    title(TEXT("Sillage"),340,125,113,pearl,.5f,500);
    label(SKY_TEXT("L E   S E R M E N T   D E S   C E N D R E S"),340,192,20,amber,.5f,448);
    const int horizontal=dx+int(u.key==EKeys::Gamepad_DPad_Right)-int(u.key==EKeys::Gamepad_DPad_Left);
    const int vertical=dy+int(u.key==EKeys::Gamepad_DPad_Down)-int(u.key==EKeys::Gamepad_DPad_Up);
    // The two columns meet at the footer. Preserve the original action IDs.
    constexpr int order[]={0,1,10,3,4,11,15,2,12,13,14,5,6,7,8,9};
    if(vertical||horizontal){
        int pos=0;
        for(int j=0;j<16;++j)if(order[j]==u.focus)pos=j;
        if(horizontal){
            if(pos==1||pos==2)pos=3-pos;
            else if(pos<7)pos=7;
            else if(pos<11)pos=pos==7&&horizontal<0?3:7+(pos-7+horizontal+4)%4;
            else pos=11+(pos-11+horizontal+5)%5;
        }else if(pos>=7&&pos<=10)pos=vertical>0?11:6;
        else if(pos>10)pos=vertical>0?0:7;
        else pos=(pos+16+vertical)%16;
        focus(order[pos]);
    }
    int chosen=-1;
    auto target=[&](int id,float x,float y,float w,float h){
        bool on=selected(id,x,y,w,h);
        if(hit(x,y,w,h)||(on&&(accept||u.key==EKeys::Gamepad_FaceButton_Bottom)))chosen=id;
        return on;
    };
    auto rule=[&](float x,float y,float w,const TCHAR* caption,float gap){
        line({x,y},{x+w/2-gap,y},brass);line({x+w/2+gap,y},{x+w,y},brass);
        title(caption,x+w/2,y,29,amber,.5f,2*gap-18);
    };
    bool onSolo=target(0,85,232,510,86);
    fade(85,232,255,86,hex(0xdaa251),hex(0xffebac));
    fade(340,232,255,86,hex(0xffebac),hex(0xeebf6a));
    rim20(85,232,510,86,onSolo?gilding:brass,onSolo?2:1);
    rim20(90,237,500,76,brass);
    title(u.savedWave[1]?lang(TEXT("Resume solo"),TEXT("Reprendre en solo")):lang(TEXT("Play solo"),TEXT("Jouer en solo")),323,275,36,ink,.5f,407);
    arrow(u.savedWave[1]?531:477,275,1,ink,6);
    for(int j=0;j<2;++j){
        float x=85+261*j;
        bool on=target(j?10:1,x,330,249,68);
        box(x,330,249,68,on?jade:hex(0x113037));
        rim20(x,330,249,68,jade);rim20(x+5,335,239,58,opacity(brass,.6f));
        label(j?lang(TEXT("Join"),TEXT("Rejoindre")):lang(TEXT("Create lobby"),TEXT("Créer un salon")),x+124,364,25,on?ink:jade,.5f,218);
    }
    rule(85,441,510,lang(TEXT("Preparation"),TEXT("Préparatifs")),90);
    const TCHAR* master=lang(TEXT("Masteries"),TEXT("Maîtrises"));
    int ready=0;
    for(int i=0;i<flight::NPilots;++i)if(flight::canTrain(p,i))ready+=FMath::Max(0,int(flight::points(p,i)));
    for(int j=0;j<3;++j){
        float y=510+70*j;
        bool on=target(j==2?11:j+3,85,y-35,510,70);
        if(on)fade(85,y-34,510,68,azure,opacity(azure,0));
        title(j==0?TEXT("Talents"):j==1?master:lang(TEXT("Achievements"),TEXT("Succès")),91,y,30,on?amber:pearl,0,248);
        FString detail=j==0?num(ready)+(ready==1?TEXT(" point"):TEXT(" points")):j==1?FString(lang(TEXT("Permanent bonuses"),TEXT("Bonus permanents"))):num(FMath::CountBits(p.goals&actGoals))+TEXT(" / ")+num(FMath::CountBits(actGoals));
        label(detail,589,y,23,jade,1,232);
        line({85,y+34},{595,y+34},opacity(brass,.68f));
    }
    bool camp20=target(15,85,726,510,60);
    ring(97,766,5,amber,4,0,2);
    label(lang(TEXT("Visit camp"),TEXT("Visiter le campement")),124,766,24,camp20?jade:amber,0,456);
    // Only the host or solo player chooses. A resume always uses the stored tag.
    if(u.lobby.study){
        auto& choice=u.lobby.study;
        const bool padLeft=u.key==EKeys::Gamepad_LeftShoulder,padRight=u.key==EKeys::Gamepad_RightShoulder;
        if(padLeft||padRight)choice=1+(choice+(padRight?0:1))%3;
        tablet(730,341,808,168,opacity(ink,.94f),brass);
        label(lang(TEXT("FIELD TEST   /   NEXT NEW RUN"),TEXT("ESSAI   /   PROCHAINE PARTIE")),754,370,21,amber,0,524);
        label(u.padHints?TEXT("LB   /   RB"):TEXT("1     2     3"),1513,370,21,fog,1,175);
        for(int j=1;j<=3;++j){
            const float left=751+(j-1)*258;
            const bool hot=over(left,391,250,62);
            if(hit(left,391,250,62)||u.key==(j==1?EKeys::One:j==2?EKeys::Two:EKeys::Three)){
                choice=j;u.sound=1;
            }
            const bool chosenMap=choice==j;
            tablet(left,391,250,62,chosenMap?jade:hot?azure:ink,chosenMap||hot?pearl:steel);
            if(chosenMap)diamond(left+17,422,5,ink);
            label(studyTitle(j),left+128,422,23,chosenMap?ink:pearl,.5f,204);
        }
        label(lang(TEXT("The host chooses. Resuming keeps your map. Separate test profile."),
                   TEXT("L’hôte choisit. La reprise garde la carte. Profil d’essai séparé.")),754,480,21,fog,0,755);
    }
    rule(730,552,808,lang(TEXT("Workshop"),TEXT("Atelier")),63);
    const auto& rack=u.collection.rack;
    int count=0;
    for(int i=0;i<rack.capacity();++i)count+=rack.at(i).piece!=0;
    int countdown=3600-int(FDateTime::UtcNow().ToUnixTimestamp()%3600);
    const TCHAR* tabs[]={lang(TEXT("Armory"),TEXT("Armurerie")),TEXT("Forge"),lang(TEXT("Merchant"),TEXT("Marchand")),lang(TEXT("Vault"),TEXT("Coffre"))};
    const FString hints[]={lang(TEXT("3 loadouts"),TEXT("3 configurations")),lang(TEXT("Modify an item"),TEXT("Modifier un objet")),
        FString::Printf(TEXT("Rotation · %02d:%02d"),countdown/60,countdown%60),
        u.newFinds?num(u.newFinds)+lang(TEXT(" new"),TEXT(" nouveautés")):num(count)+TEXT(" / ")+num(rack.capacity())+lang(TEXT(" slots"),TEXT(" places"))};
    for(int j=0;j<4;++j){
        float x=730+206*j;
        bool on=target(j?11+j:2,x,586,190,186);
        if(!j)atelierArt(13,x,586,190,186,0,.20f,1,.65f);
        else atelierArt(j==1?10:11,x,586,190,186,j==3?.501f:0.f,j==3?.504f:0.f,.495f,j==1?.98f:.49f);
        fade(x,644,190,128,opacity(ink,0),ink,true);
        box(x,710,190,62,opacity(ink,.48f));
        rim20(x,586,190,186,on||(!j&&u.focus==0)?jade:brass,on?3:1.5f);
        rim20(x+5,591,180,176,opacity(on?jade:brass,.6f));
        if(on)diamond(x+95,586,7,jade);
        title(tabs[j],x+16,718,29,on?jade:pearl,0,159);
        label(hints[j],x+16,745,20,fog,0,158);
    }
    box(-x0,822,1600+2*x0,78+y0,ink);
    line({-x0,822},{1600+x0,822},brass);
    const TCHAR* links[]={SKY_TEXT("Chroniques"),lang(TEXT("Combat Guide"),TEXT("Guide de combat")),SKY_TEXT("Réglages"),SKY_TEXT("Crédits"),SKY_TEXT("Quitter")};
    constexpr float lx[]={56,193,1252,1375,1474};
    for(int i=0;i<5;++i){
        bool on=target(5+i,lx[i]-9,830,i==1?211:i==0?137:i==2?123:99,62);
        label(links[i],lx[i],862,22,on?jade:pearl,0,i==1?190:i==0?126:i==2?112:87);
    }
    label(actVersion(),800,862,17,fog,.5f);
    if(u.key==EKeys::C)chosen=1;
    if(u.key==EKeys::J)chosen=10;
    if(u.key==EKeys::I)chosen=2;
    if(u.key==EKeys::T)chosen=3;
    if(u.key==EKeys::H)chosen=11;
    if(u.key==EKeys::G)chosen=6;
    if(u.key==EKeys::B)chosen=15;
    if(u.key==EKeys::Gamepad_Special_Right)chosen=7;
    if(esc||u.key==EKeys::Gamepad_FaceButton_Right)chosen=9;
    if(chosen<0)return;
    if(chosen==15){homeCamp();return;}
    if(chosen==2||(chosen>=12&&chosen<=14)){
        u.atelierEntry=chosen==2?0:chosen-11;u.market=false;
        set(Page::Armory);return;
    }
    const Page dest[]={Page::Workshop,Page::Log,Page::Guide,Page::Options,Page::Credits,Page::Exit};
    if(chosen==11){set(Page::Achievements);return;}
    if(chosen==1||chosen==10){
        u.heroMenu=false;u.roomEdit=0;u.roomFilter=1;u.hostFilter.Reset();u.lobby.local=false;
        u.lobby.wantPublic=true;u.lobby.resume=false;u.lobby.editing=false;u.lobby.campaign=true;
    }
    if(chosen==10){
        set(Page::Company);u.lobby.campaign=true;
        if(!u.lobby.nick.IsEmpty())request(Action::Browse);
        else u.lobby.editing=true;
    }else if(chosen==0)request(Action::PlaySolo,1);
    else if(chosen==1)request(Action::Host);
    else if(chosen==3)openTalents(Page::Home);
    else set(dest[chosen-4]);
}
