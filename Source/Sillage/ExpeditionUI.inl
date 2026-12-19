// One adventure. Solo and co-op use the same act.
const TCHAR* modeName(bool)const{return lang(TEXT("Act I"),TEXT("Acte I"));}
const TCHAR* actTitle()const{return lang(TEXT("The Gloamfen"),TEXT("Les Marais du Crépuscule"));}
const TCHAR* actVersion()const{return TEXT("2.0.0-alpha.19.1");}
const TCHAR* runAction()const{
    return u.savedWave[1]?lang(TEXT("Resume run"),TEXT("Reprendre")):lang(TEXT("Start run"),TEXT("Nouvelle partie"));
}
void soloBadge(){
    tablet(944,118,426,54,opacity(ink,.92f),brass);
    label(FString(TEXT("Solo     /     "))+modeName(u.campaign),1157,145,25,amber,.5f,397);
}
void modeIcon(float x,float y,int i,Color col){
    if(i==0){
        // Crossed blades
        for(float d:{-1.f,1.f}){
            line({x-17*d,y+19},{x+17*d,y-19},col,3);
            line({x-17*d,y+6},{x-5*d,y+17},col,3);
            diamond(x+17*d,y-19,4,col);
        }
    }else if(i==1){
        XY a(x-17,y+16),b(x-6,y-3),c(x+10,y+5),d(x+17,y-16);
        line(a,b,col,2);line(b,c,col,2);line(c,d,col,2);
        for(XY point:{a,b,c,d})diamond(point.X,point.Y,5,col);
    }else if(i==2){
        for(int j=-1;j<=1;++j){
            const float cx=x+17*j,cy=y+(j?1:-8);
            ring(cx,cy-4,6,col,12,0,2);
            line({cx-7,cy+12},{cx,cy+6},col,2.5f);
            line({cx,cy+6},{cx+7,cy+12},col,2.5f);
        }
    }else if(i==3)relic(x,y,22,flight::Aegis,col);
    else{
        for(float sign:{-1.f,1.f}){
            line({x,y+12},{x+17*sign,y-8},col,2.5f);
            diamond(x+17*sign,y-8,5,col);
        }
        line({x,y-14},{x,y+15},col,2.5f);
        diamond(x,y+14,7,col);star(x,y-15,9,col);
    }
}
void homeModes(const TCHAR* const* secondary){
    if(dy){
        int i=u.focus==10?1:u.focus;
        if(i==11)focus(dy<0?3:4);
        else if(i<4)focus(i==0&&dy<0?7:i==3&&dy>0?11:i+dy);
        else if(dy<0)focus(i<7?11:i-3);
        else focus(i<7?i+3:0);
    }
    if(dx)focus(u.focus==1?10:u.focus==10?1:(u.focus<4||u.focus==11)?4:4+((u.focus-4+dx+6)%6));
    u.back=Page::Home;
    int chosen=-1;
    for(int i=0;i<5;++i){
        const float y=i?427+78.f*i:303.f;
        const float h=i?70.f:132.f;
        if(i==1){
            tablet(89,447,542,128,opacity(azure,.94f),jade);
            modeIcon(124,475,2,jade);
            title(lang(TEXT("Multiplayer"),TEXT("Multijoueur")),164,475,28,pearl,0,266);
            label(lang(TEXT("Co-op   •   2–4"),TEXT("Coop   •   2–4")),604,475,21,jade,1,164);
            if(button(1,lang(TEXT("C    Create"),TEXT("C    Créer")),102,504,252,56,true,jade)||u.key==EKeys::C)chosen=1;
            if(button(10,lang(TEXT("J    Join"),TEXT("J    Rejoindre")),366,504,252,56,true,jade)||u.key==EKeys::J)chosen=10;
            continue;
        }
        const bool on=selected(i==4?11:i,89,y,542,h);
        const Color accent=on?ink:i==1?jade:amber;
        tablet(89,y,542,h,on?gilding:opacity(deep,.94f),on||!i?amber:opacity(brass,.78f));
        if(on)fade(98,y+6,524,h-12,opacity(amber,.76f),opacity(gilding,.6f));
        if(!i){
            trim(96,y+7,528,h-14,opacity(accent,.62f),21);
            crest(146,y+65,32,accent);
            title(u.savedWave[1]?lang(TEXT("Resume solo"),TEXT("Reprendre en solo")):
                lang(TEXT("Play solo"),TEXT("Jouer en solo")),204,y+46,37,on?ink:pearl,0,379);
            FString detail=u.savedWave[1]?fr(flight::Pilots[u.savedHero[1]].name):FString(actTitle());
            label(detail,206,y+89,22,on?ink:fog,0,357);
            arrow(592,y+65,1,accent,9);
        }else{
            if(i==4)star(139,y+35,21,accent);
            else modeIcon(139,y+35,i+1,accent);
            const auto* name=i==2?lang(TEXT("Armory"),TEXT("Armurerie")):i==3?TEXT("Talents"):lang(TEXT("Achievements"),TEXT("Succès"));
            const auto* tag=i==2?TEXT("I"):i==3?TEXT("T"):TEXT("H");
            FString detail;
            if(i==2&&u.newFinds)detail=FString(lang(TEXT("New gear in your vault   •   "),TEXT("Nouveautés dans le coffre   •   ")))+num(u.newFinds);
            else if(i==2)detail=lang(TEXT("Compare, equip and upgrade your gear"),TEXT("Comparer, équiper et renforcer les objets"));
            else if(i==4)detail=num(FMath::CountBits(p.goals&actGoals))+TEXT(" / ")+num(FMath::CountBits(actGoals))+lang(TEXT("    •    Act I"),TEXT("    •    Acte I"));
            else{
                int ready=0;
                for(int j=0;j<flight::NPilots;++j)if(flight::canTrain(p,j)&&flight::points(p,j)>0)++ready;
                detail=ready?FString(lang(TEXT("Heroes with points to spend   •   "),TEXT("Héros avec des points à dépenser   •   ")))+num(ready):
                    FString(lang(TEXT("View mastery and train your heroes"),TEXT("Maîtrise et talents de chaque héros")));
                if(ready)diamond(559,y+22,6,on?ink:jade);
            }
            title(name,188,y+22,29,on?ink:pearl,0,328);
            label(tag,600,y+22,20,accent,1,50);
            label(detail,188,y+50,21,on?ink:fog,0,409);
        }
        if((on&&accept)||hit(89,y,542,h)||(i==2&&u.key==EKeys::I)||(i==3&&u.key==EKeys::T)||(i==4&&u.key==EKeys::H))chosen=i==4?11:i;
    }
    const Page dest[]={Page::Workshop,Page::Log,Page::Guide,Page::Options,Page::Credits,Page::Exit};
    for(int j=0;j<6;++j){
        float x=739.f+266*(j%3),y=688.f+67*(j/3);
        bool on=selected(4+j,x,y,253,55);
        tablet(x,y,253,55,on?gilding:opacity(ink,.91f),on?amber:brass);
        label(secondary[j],x+126,y+28,25,on?ink:pearl,.5f,226);
        if((on&&accept)||hit(x,y,253,55)||(j==2&&u.key==EKeys::G))chosen=4+j;
    }
    if(u.noticeUntil<=u.time&&!u.inCamp()){
        const TCHAR* details[]={lang(TEXT("Pick your hero and enter the marsh"),TEXT("Choisissez votre héros et entrez dans les Marais")),
            lang(TEXT("Host a public or private game"),TEXT("Hébergez une partie publique ou privée")),
            lang(TEXT("Change gear between runs"),TEXT("Changez d’équipement entre les parties")),
            lang(TEXT("Prepare three builds for each hero"),TEXT("Préparez trois arbres pour chaque héros")),
            lang(TEXT("Invest shards in permanent upgrades"),TEXT("Dépensez vos éclats en bonus permanents")),
            lang(TEXT("Browse the creatures and powers you know"),TEXT("Retrouvez les créatures et pouvoirs connus")),
            lang(TEXT("Learn the controls and look up combat tips"),TEXT("Retrouvez commandes et conseils de combat")),
            lang(TEXT("Adjust readability, sound and graphics"),TEXT("Réglez la lisibilité, le son et les graphismes")),
            lang(TEXT("Discover the artists behind Sillage"),TEXT("Découvrez les artistes de Sillage")),
            lang(TEXT("Close Sillage"),TEXT("Fermer Sillage")),
            lang(TEXT("Browse public games or enter a private code"),TEXT("Parcourez les parties publiques ou entrez un code")),
            lang(TEXT("View trophies earned in the marsh"),TEXT("Consultez les trophées des Marais"))};
        if(u.focus>=0&&u.focus<int(UE_ARRAY_COUNT(details))){
            const auto* hint=(!u.focus&&u.savedWave[1])?lang(TEXT("Continue at your last solo checkpoint"),TEXT("Reprenez au dernier point de sauvegarde solo")):details[u.focus];
            tablet(1082,601,444,49,opacity(ink,.91f),steel);
            label(hint,1304,625,21,pearl,.5f,416);
        }
    }
    if(chosen<0)return;
    if(chosen==11){set(Page::Achievements);return;}
    if(chosen==10){
        set(Page::Company);u.lobby.campaign=true;
        if(!u.lobby.nick.IsEmpty())request(Action::Browse);
        else u.lobby.editing=true;
    }
    else if(chosen==0)request(Action::PlaySolo,1);
    else if(chosen<3)set(chosen==1?Page::Company:Page::Armory);
    else if(chosen==3)openTalents(Page::Home);
    else set(dest[chosen-4]);
}
void settingsLink(){
    if(link(1094,214,412,lang(TEXT("N    Co-op options"),TEXT("N    Options coop")))||u.key==EKeys::N)set(Page::Network);
}
void skillLink(Page from){
    if(link(914,730,442,lang(TEXT("Shift    /    Class techniques"),TEXT("Maj    /    Techniques de classe")))||u.key==EKeys::LeftShift||u.key==EKeys::RightShift){
        u.helpReturn=from;set(Page::Abilities);
    }
}
void roads(){
    if(r.vault.room){vaultChoice();return;}
    if(u.journalOpen){roadJournal();return;}
    backdrop();
    auto& c=u.lobby;
    const bool group=c.playing;
    const int k=FMath::Clamp(r.wave-1,0,9);
    const auto& route=r.route;
    const int lanes=flight::roadCount(r);
    if(route.flags)skyline(route);
    if(route.flags)label(chronicleLine(route),1505,70,22,jade,1,1090);
    top(lang(TEXT("The Broken Crown"),TEXT("La couronne brisée")),false);
    label(FString(lang(TEXT("CHAPTER    "),TEXT("CHAPITRE    ")))+num(k+1)+TEXT(" / 10"),1500,152,28,amber,1);
    tablet(88,244,1422,295,hex(0x102535),brass);
    FRandomStream random(r.seed);
    // The coastline, place names and roads share a seed with the run.
    for(int j=0;j<115;++j){
        float x=random.FRandRange(108,1450),y=random.FRandRange(257,522);
        line({x,y},{x+random.FRandRange(6,26),y},opacity(jade,.19f),1);
    }
    for(int i=0;i<5;++i){
        float x=234+i*283.f,y=395+22*FMath::Sin(4.f*i);
        Color land[]={hex(0x275553),hex(0x634b43),hex(0x453958),hex(0x34546c),hex(0x643c3d)};
        XY points[16];
        for(int j=0;j<16;++j){
            float f=UE_TWO_PI*j/16;
            points[j]={x+FMath::Cos(f)*random.FRandRange(110,132),y+FMath::Sin(f)*random.FRandRange(84,114)};
        }
        for(int j=0;j<16;++j){
            XY a=points[j],b=points[(j+1)%16];
            tri({x,y},a,b,land[i],opacity(land[i],.61f),opacity(land[i],.61f));
            line(a,b,opacity(brass,.58f),1.6f);
        }
        for(int j=0;j<15;++j){
            float xx=x+random.FRandRange(-81,81),yy=y+random.FRandRange(-54,54);
            float h=random.FRandRange(9,40);
            tri({xx-h*.59f,yy},{xx,yy-h},{xx+h*.68f,yy},opacity(ink,.65f));
            tri({xx-h*.59f,yy},{xx,yy-h},{xx-2,yy-h*.3f},opacity(gilding,.24f));
        }
    }
    auto spot=[](int n,int lane){return XY(170+n*139.f,385+(lane==2?0:lane?72:-72)+22*FMath::Sin(n*1.7f));};
    auto path=[&](XY a,XY b,Color tint,float widthPx){
        for(int d=0;d<11;++d)line(a+(b-a)*(d/11.),a+(b-a)*((d+.68)/11.),tint,widthPx);
    };
    auto paths=[&](int n){return route.trail[n]==3||(n==k&&lanes==3)?3:2;};
    for(int n=0;n<9;++n)for(int a=0;a<paths(n);++a)for(int b=0;b<paths(n+1);++b){
        bool taken=route.trail[n]==a+1&&route.trail[n+1]==b+1;
        bool active=n+1==k&&route.trail[n]==a+1;
        path(spot(n,a),spot(n+1,b),taken?jade:active?amber:opacity(pearl,.26f),taken||active?3.2f:1.4f);
    }
    for(int n=0;n<10;++n)for(int a=0;a<paths(n);++a){
        XY v=spot(n,a);
        bool here=n==k,done=route.trail[n]==a+1,boss=n%5==4;
        auto color=a==2?hex(0x80fff6):here?amber:done?jade:boss?ember:fog;
        float radius=here?24:boss?22:15;
        diamond(v.X,v.Y,radius+3,ink);diamond(v.X,v.Y,radius,color);diamond(v.X,v.Y,radius-3,deep);
        if(here){
            ring(v.X,v.Y,radius+4+2*FMath::Sin(u.time*4),opacity(amber,.78f),36,0,1.7f);
            label(num(a+1),v.X,v.Y,23,pearl,.5f);
        }else if(boss)crest(v.X,v.Y,13,color);
        else if(done)star(v.X,v.Y,9,color);
        else diamond(v.X,v.Y,4,color);
    }
    const TCHAR* kind[]={lang(TEXT("Mountain spring"),TEXT("Source claire")),lang(TEXT("Ambush"),TEXT("Embuscade")),
        lang(TEXT("Sanctuary"),TEXT("Sanctuaire")),lang(TEXT("Sunken dungeon"),TEXT("Donjon englouti")),lang(TEXT("Guardian"),TEXT("Gardien")),lang(TEXT("Hidden path"),TEXT("Voie secrète"))};
    const TCHAR* effect[]={lang(TEXT("Recover 22 HP."),TEXT("Récupère 22 PV.")),lang(TEXT("+12 coins. Foes have 18% more HP."),TEXT("+12 pièces. Ennemis renforcés de 18 %.")),
        lang(TEXT("Gain 32 shield."),TEXT("Gagne 32 de bouclier.")),lang(TEXT("Explore up to 3 chambers. Extract to keep the loot."),TEXT("Jusqu’à 3 salles. Extrais le butin pour le garder.")),
        lang(TEXT("Hold the golden circles to break the ritual."),TEXT("Occupez les cercles dorés pour briser le rituel.")),
        lang(TEXT("Marked foes fire volleys and explode. +2 finds."),TEXT("Les marqués tirent et explosent. +2 trouvailles."))};
    if(dx||dy)focus((u.focus+lanes+dx+dy)%lanes);
    if(u.focus>=lanes)u.focus=0;
    for(int slot=0;slot<lanes;++slot){
        int realm=flight::destination(r,slot),event=flight::encounter(r,slot);
        const float w=lanes==3?462:700,x=88+(w+(lanes==3?18:22))*slot;
        bool locked=group&&c.chosen>=0;
        bool best=locked?slot==c.chosen:selected(slot,x,562,w,212);
        Color color=best?amber:slot==2?jade:brass;
        tablet(x,562,w,212,best?azure:opacity(deep,.96f),color);
        int total=c.ballots[0]+c.ballots[1]+c.ballots[2];
        float chance=total?100.f*c.ballots[slot]/total:100.f/lanes;
        auto suffix=group?FString(TEXT("    •    "))+num(c.ballots[slot])+(c.ballots[slot]==1?TEXT(" vote"):TEXT(" votes"))+
            TEXT("    /    ")+decimal(chance,total==3||(!total&&lanes==3)?1:0)+TEXT(" %"):FString();
        label(num(slot+1)+TEXT("    /    ")+kind[event]+suffix,x+24,594,23,best?gilding:jade,0,w-48);
        FString place=event==5?(k==3?lang(TEXT("Lantern Pass"),TEXT("Col des lanternes")):k==7?lang(TEXT("Blood moon"),TEXT("Lune de sang")):
            lang(TEXT("Starfall"),TEXT("Chute des astres"))):fr(flight::Regions[realm]);
        title(place,x+24,642,lanes==3?33:38,pearl,0,w-48);
        const TCHAR* vow=route.flags?decision(r.wave,slot):TEXT("");
        if(*vow)label(vow,x+24,689,23,best?gilding:jade,0,w-48);
        if(lanes==3&&!*vow)paragraph(effect[event],x+24,688,22,w-48,fog);
        else label(effect[event],x+24,*vow?736:711,23,fog,0,w-48);
        if(!locked&&age>.16f&&((best&&accept)||hit(x,562,w,212)||digit(u.key)==slot+1))
            request(Action::Road,slot);
    }
    if(route.flags&&(u.key==EKeys::J||link(group?88:424,808,265,lang(TEXT("J    Journal"),TEXT("J    Journal"))))){u.journalOpen=true;u.sound=2;}
    if(group)label(FString(lang(TEXT("Each vote adds one ticket   •   Weighted draw     /     "),TEXT("Un billet par vote   •   Tirage pondéré     /     ")))+num(c.secondsLeft)+TEXT(" s"),945,831,25,jade,.5f,1100);
    else{
        label(lang(TEXT("Choose a path    /    Decisions shape the ending"),TEXT("Choisis ta route    /    Tes choix changent la fin")),1500,834,24,fog,1,773);
        if(esc||link(88,808,320,lang(TEXT("Esc   Save and exit"),TEXT("Échap   Sauvegarder"))))request(Action::Suspend);
    }
}
void networkPage(){
    backdrop();top(lang(TEXT("Co-op options"),TEXT("Options coop")),false);
    nav(3);
    const TCHAR* options[]={lang(TEXT("Network statistics"),TEXT("Statistiques réseau")),lang(TEXT("Party markers"),TEXT("Marqueurs de groupe")),lang(TEXT("Host checkpoints"),TEXT("Sauvegarde de l’hôte"))};
    const TCHAR* hints[]={lang(TEXT("Show round-trip time and missing snapshots. The host sees the highest latency."),TEXT("Affiche la latence et les images réseau perdues. L’hôte voit la latence maximale.")),
        lang(TEXT("Middle click to mark a location for 3.5 s. Turn off to hide markers and disable sending."),TEXT("Clic molette pour indiquer un point pendant 3,5 s. Désactive aussi l’envoi si décoché.")),
        lang(TEXT("Save every 5 s and on exit. Host a private room in Resume mode with the original group."),TEXT("Sauvegarde toutes les 5 s et à la sortie. Reprends en privé avec le groupe d’origine."))};
    for(int i=0;i<3;++i){
        float y=265+i*159.f;
        bool on=(u.networkPrefs&(1<<i))!=0;
        tablet(95,y,1410,137,u.focus==i?azure:deep,brass);
        label(options[i],135,y+43,32,pearl);
        label(hints[i],135,y+96,23,fog,0,1010);
        if(button(i,on?lang(TEXT("On"),TEXT("Oui")):lang(TEXT("Off"),TEXT("Non")),1190,y+36,272,63,true,on?jade:amber))request(Action::NetworkPref,i);
    }
    if(back())set(Page::Options);
}
void skills(){
    backdrop();top(lang(TEXT("Class techniques"),TEXT("Techniques de classe")),false);
    nav(9);
    for(int i=0;i<9;++i){
        float y=239+i*59.f;
        if(button(i,fr(flight::Pilots[i].name),90,y,463,53))u.focus=i;
    }
    const auto& skill=flight::Skills[u.focus];
    tablet(590,239,920,525,opacity(deep,.93f),brass);
    ring(1050,342,66,brass);weapon(1050,342,41,u.focus,amber);
    title(fr(skill.name),1050,471,53,pearl,.5f,815);
    label(FString(lang(TEXT("SHIFT     /     Cooldown   "),TEXT("MAJ     /     Recharge   ")))+decimal(skill.cooldown,0)+TEXT(" s"),1050,540,28,jade,.5f);
    paragraph(fr(skill.details),656,610,29,790,pearl,0,true);
    if(over(641,316,820,412))inspectArea(641,316,820,412,fr(skill.name),terms(fr(skill.details))|Recovery,decimal(skill.cooldown)+TEXT(" s  •  ")+shiftKey(),&previewRun(u.focus,false));
    inspectButton(824,797,453);
    if(back())set(u.helpReturn);
}
