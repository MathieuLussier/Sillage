const TCHAR* stationLabel(int id)const{
    const TCHAR* names[]={lang(TEXT("Masteries"),TEXT("Maîtrises")),lang(TEXT("Talents"),TEXT("Talents")),lang(TEXT("Armory"),TEXT("Armurerie")),
        lang(TEXT("Merchant"),TEXT("Marchand")),lang(TEXT("War table"),TEXT("Table de guerre")),lang(TEXT("Training"),TEXT("Entraînement"))};
    return names[id];
}
void homeCamp(){
    {
        auto& c=u.lobby;
        c.camp=true;c.table=c.resume=c.editing=false;c.destination=-1;
        c.pilot=u.pilot;c.walkers[0]={};c.walkers[0].move(0,{},0);
        set(Page::Company);
    }
}
void campMenu(){
    auto& c=u.lobby;
    const bool room=u.page==Page::Lobby;
    const int self=room?c.seat:0;
    const auto& hero=c.walkers[self];
    const int k=c.resume?c.savedPilot:c.pilot;
    auto project=[&](flight::V at,float z){
        auto point=hud.Project(FVector(at.x*100,at.y*100,z*100));
        return XY(point.X/scale-x0,point.Y/scale-y0);
    };
    int near=haven::nearby(hero.p),go=-1;
    if(c.table){
        box(-x0,-y0,1600+x0*2,900+y0*2,opacity(ink,.75f));
        tablet(402,193,796,514,deep,brass);
        title(stationLabel(haven::Map),800,270,49,pearl,.5f,725);
        if(room){
            label(modeName(c.campaign),800,363,39,jade,.5f);
            label(lang(TEXT("Gather your party and ready up in the lobby."),TEXT("Rassemblez le groupe et confirmez dans le salon.")),800,440,24,fog,.5f,675);
            if(link(535,514,530,lang(TEXT("Open lobby"),TEXT("Ouvrir le salon")))||accept){c.table=c.camp=false;}
        }else{
            nav(2);
            label(actTitle(),800,335,25,jade,.5f,682);
            if(button(0,FString(TEXT("Solo    /    "))+runAction(),518,397,564,64)){
                if(p.pilots&(1<<k))u.pilot=k;
                c.table=c.camp=false;request(Action::PlaySolo,1);
            }
            if(button(1,lang(TEXT("Host or join"),TEXT("Héberger ou rejoindre")),518,492,564,64,true,jade)){
                c.table=c.camp=false;u.focus=0;
            }
        }
        if(link(604,613,392,lang(TEXT("Esc   Back"),TEXT("Échap   Retour")))||esc)c.table=false;
        return;
    }
    struct Badge{float x,y,w,h;};
    Badge labels[haven::Total+4]{};int placed=0;
    if(!u.practice){
        for(int j=0;j<haven::Total;++j){
            auto pt=project(haven::sites[j],j==haven::Map?1.64f:j==haven::Dummy?1.55f:2.36f);
            if(pt.Y<89||pt.Y>724||pt.X<88||pt.X>1512)continue;
            float x=float(pt.X)-104,y=float(pt.Y)-21;
            labels[placed++]={x+104,y+21,104,21};
            const bool hot=over(x,y,208,42),close=near==j;
            tablet(x,y,208,42,opacity(close?azure:ink,.92f),close||hot?jade:brass);
            label((close?FString(TEXT("E    ")):FString())+stationLabel(j),x+104,y+21,21,close?jade:hot?pearl:gilding,.5f,188);
            if(hot&&click){
                if(close)go=j;
                else {c.destination=j;u.sound=1;}
            }
        }
    }
    if(room)for(int i=0;i<4;++i)if(c.mask&(1<<i)){
        const auto& m=c.party[i];auto a=project(c.walkers[i].p,2.52f);
        if(a.Y<90||a.Y>717||a.X<34||a.X>1566)continue;
        float w=FMath::Clamp(m.name.Len()*12.f+22,74.f,176.f);
        // Keep names above the visitors clear of station labels and each other.
        for(int pass=0;pass<placed;++pass){
            float from=a.Y;
            for(int j=0;j<placed;++j){
                const auto& b=labels[j];
                if(FMath::Abs(a.X-b.x)<w*.5f+b.w+4&&FMath::Abs(a.Y-b.y)<b.h+17)a.Y=b.y-b.h-18;
            }
            if(a.Y==from)break;
        }
        if(a.Y<111)continue;
        labels[placed++]={float(a.X),float(a.Y),w*.5f,15};
        box(a.X-.5f*w,a.Y-15,w,30,opacity(ink,.86f));
        label(m.name,a.X,a.Y,19,i==self?jade:pearl,.5f,w-9);
    }
    tablet(30,24,415,71,opacity(ink,.94f),brass);
    crest(68,60,23,amber);
    title(lang(TEXT("Emberhold"),TEXT("Fort-Braise")),110,59,32,pearl,0,305);
    if(room){
        if(c.host&&!c.local&&!c.resume&&!u.practice){
            if((link(30,104,415,TEXT("V    ")+visibilityText())||u.key==EKeys::V)&&!c.listing)
                request(Action::Visibility);
            if(!c.listingError.IsEmpty()||(c.indexLate&&c.open&&c.mask!=15)){
                tablet(30,158,415,44,opacity(ink,.94f),brass);
                label(c.listingError.IsEmpty()?lang(TEXT("Share the invitation code"),TEXT("Partage le code d’invitation")):c.listingError,237,180,21,amber,.5f,390);
            }
        }else if(!u.practice){
            tablet(30,104,415,49,opacity(ink,.94f),brass);
            label(visibilityText(),237,128,23,jade,.5f,388);
        }
        for(int i=0;i<4;++i)if(c.mask&(1<<i)){
            const auto& m=c.party[i];
            const float x=465+189.f*i;
            tablet(x,30,179,56,opacity(ink,.92f),m.ready?jade:brass);
            diamond(x+20,58,6,m.ready?jade:fog);
            label(m.name,x+39,58,21,m.ready?jade:pearl,0,128);
        }
    }else{
        label(lang(TEXT("Solo"),TEXT("Solo")),545,58,27,pearl,.5f);
    }
    tablet(1252,24,318,71,opacity(ink,.94f),brass);
    const FString balance=num(p.coins)+lang(TEXT("  shards"),TEXT("  éclats"));
    const float half=FMath::Min(122.f,.5f*width(balance,26*u.access.textScale()));
    shardIcon(1407-half,59,18);
    label(balance,1426,59,26,gilding,.5f,244);
    if(u.practice){
        const auto& test=*u.practice;
        tablet(241,646,1118,231,opacity(ink,.95f),brass);
        const FString options[]={lang(TEXT("Basic attack"),TEXT("Attaque de base")),fr(flight::Powers[k].name),fr(flight::Skills[k].name),lang(TEXT("Play all"),TEXT("Tout jouer"))};
        const int current=u.demoMode==4?(test.seconds<2?1:test.seconds<5?2:3):u.demoMode;
        title(current?options[current-1]:FString(stationLabel(haven::Dummy)),800,686,29,amber,.5f,900);
        const float elapsed=FMath::Max(1.f,test.seconds+test.tick/60.f);
        label(num(int(test.dealt/elapsed))+TEXT("  DPS      •      ")+num(int(test.dealt))+lang(TEXT(" damage"),TEXT(" dégâts")),800,729,30,jade,.5f);
        for(int j=0;j<4;++j){
            const float sx=260+j*272;
            const bool hot=over(sx,755,263,49);
            actionFace(sx,755,263,49,num(j+1)+TEXT("  ")+options[j],hot||current==j+1,jade);
            if((click&&hot)||digit(u.key)==j+1||(dx&&j==(u.demoMode+dx+3)%4)){
                u.demoMode=j+1;request(Action::Practice);return;
            }
        }
        label(lang(TEXT("Right click   Power      Shift   Technique      R   Free practice"),TEXT("Clic droit   Pouvoir      Maj   Technique      R   Essai libre")),695,841,21,fog,.5f,843);
        if(esc||u.key==EKeys::E||link(1140,818,189,lang(TEXT("Leave"),TEXT("Quitter")))){u.practice.Reset();u.demoMode=0;}
        else if(u.key==EKeys::R){u.demoMode=0;request(Action::Practice);}
        return;
    }
    tablet(25,750,1550,126,opacity(ink,.96f),brass);
    if(link(44,767,292,room?lang(TEXT("B   Lobby"),TEXT("B   Salon")):lang(TEXT("B   Home"),TEXT("B   Accueil")))||u.key==EKeys::B||esc){
        c.camp=false;c.destination=-1;if(!room)set(Page::Home);return;
    }
    if(!c.ready&&!c.resume){
        int delta=dx;
        if(link(355,767,58,TEXT("<")))delta=-1;
        if(link(634,767,58,TEXT(">")))delta=1;
        if(delta){
            c.pilot=(c.pilot+flight::NPilots+delta)%flight::NPilots;
            c.gear=u.collection.rack.kit(c.pilot);
            c.imprint=u.collection.rack.imprint(c.pilot);
        }
    }
    label(fr(flight::Pilots[k].name),524,791,23,pearl,.5f,204);
    if(link(710,767,207,lang(TEXT("I   Armory"),TEXT("I   Armurerie")))||u.key==EKeys::I)go=haven::Armourer;
    if(link(927,767,181,TEXT("T   Talents"))||u.key==EKeys::T)go=haven::Library;
    if(link(1118,767,157,lang(TEXT("F  Masteries"),TEXT("F  Maîtrises")))||u.key==EKeys::F)go=haven::Smith;
    if(room){
        const bool canLaunch=c.host&&c.ready&&(!c.resume||c.mask==c.partyMask)&&c.mask>1&&((c.mask&2)==0||c.party[1].ready)&&((c.mask&4)==0||c.party[2].ready)&&((c.mask&8)==0||c.party[3].ready);
        auto* command=canLaunch?lang(TEXT("Start battle"),TEXT("Lancer le combat")):
            c.ready?lang(TEXT("Unready"),TEXT("Annuler")):lang(TEXT("Ready up"),TEXT("Je suis prêt"));
        if((link(1285,767,266,command)||accept)&&!c.unreadySeq){
            if(canLaunch)request(Action::Launch);
            else c.ready=!c.ready;
        }
    }else if(link(1285,767,266,stationLabel(haven::Map))||accept)go=haven::Map;
    label(lang(TEXT("Move or click a sign    •    E   Interact     P   Powers     M   War table"),TEXT("Déplacez-vous ou cliquez sur une enseigne    •    E   Interagir     P   Pouvoirs     M   Table de guerre")),62,844,21,fog,0,981);
    if(room){
        label(c.resume?lang(TEXT("Resume"),TEXT("Reprise")):modeName(c.campaign),1246,844,21,jade,1,182);
        if(link(1285,819,266,lang(TEXT("Copy invitation"),TEXT("Copier le code"))))request(Action::Invite);
    }else label(lang(TEXT("Personal camp"),TEXT("Camp personnel")),1530,844,22,jade,1,324);
    if(u.key==EKeys::P){u.preview.Reset();u.inspectPowers=true;u.powerNumbers=false;u.showArts=false;}
    if(u.key==EKeys::M)go=haven::Map;
    if(u.key==EKeys::E)go=near;
    if(c.destination>=0&&near==c.destination)go=near;
    if(go<0)return;
    u.sound=2;c.destination=-1;
    if(go==haven::Map){c.table=true;u.focus=0;return;}
    c.ready=false;u.back=u.page;
    if(go==haven::Dummy){request(Action::Practice);return;}
    u.demoMode=0;
    if(go==haven::Smith)set(Page::Workshop);
    if(go==haven::Library){u.treeHero=k;set(Page::Tree);}
    if(go==haven::Armourer||go==haven::Vendor){u.market=go==haven::Vendor;set(Page::Armory);}
}
