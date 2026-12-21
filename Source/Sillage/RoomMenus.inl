// A real list entry is always resolved back to the unfiltered array in this frame.
void roomKeys(FString& field,int length){
    if(u.key==EKeys::BackSpace&&!field.IsEmpty())field.LeftChopInline(1);
    const FString input=u.key.GetDisplayName(false).ToString();
    if(input.Len()==1&&input[0]<128&&FChar::IsAlnum(input[0])&&field.Len()<length)field+=field.IsEmpty()?input:input.ToLower();
}
bool roomDialog(){
    auto& c=u.lobby;
    if(!u.roomEdit&&!u.heroMenu)return false;
    box(-x0,-y0,1600+2*x0,900+2*y0,opacity(ink,.88f));
    if(u.heroMenu){
        if(dx||dy)u.roomHero=(u.roomHero+9+(dx?dx:dy))%9;
        tablet(220,264,1160,345,deep,brass);
        title(lang(TEXT("Your hero"),TEXT("Votre héros")),800,323,40,amber,.5f);
        for(int i=0;i<9;i++){
            float x=286+116*i;
            menuFace(i,x,370,102);
            if(i==u.roomHero||over(x,370,102,102))rim20(x,370,102,102,jade,3);
            if(hit(x,370,102,102)||(i==u.roomHero&&accept)){
                c.pilot=i;c.gear=u.collection.rack.kit(i);c.imprint=u.collection.rack.imprint(i);
                u.heroMenu=false;c.ready=false;u.sound=2;
            }
        }
        label(fr(flight::Pilots[u.roomHero].name),800,524,28,jade,.5f);
        if(esc||accept||!over(220,264,1160,345)&&click)u.heroMenu=false;
        return true;
    }
    const bool naming=u.roomEdit==1;
    tablet(377,292,846,320,deep,brass);
    title(naming?lang(TEXT("Your name"),TEXT("Votre pseudo")):lang(TEXT("Reopen lobby?"),TEXT("Recréer le salon ?")),800,350,37,amber,.5f);
    if(naming){
        roomKeys(u.editName,14);
        label(u.editName+TEXT(" |"),800,416,32,jade,.5f);
    }
    label(u.page==Page::Browser?TEXT("A–Z   /   0–9"):lang(TEXT("Your invitation code will change."),TEXT("Votre code d’invitation changera.")),800,469,22,fog,.5f);
    if(menuBtn(437,514,350,63,SKY_TEXT("Annuler"))||esc){u.roomEdit=0;return true;}
    const bool allowed=(!naming||!u.editName.IsEmpty())&&(u.page!=Page::Lobby||(c.host&&c.mask<=1));
    if((menuBtn(818,514,350,63,lang(TEXT("Confirm"),TEXT("Confirmer")),false,true,allowed)||accept)&&allowed){
        if(naming)c.nick=u.editName;
        if(u.page!=Page::Browser)request(Action::RestartRoom,u.roomRestart);
        u.roomEdit=0;
    }
    return true;
}
void serverBrowser(){
    auto& c=u.lobby;
    menuFrame(lang(TEXT("Join"),TEXT("Rejoindre")),lang(TEXT("CO-OP    /    CAMPAIGN"),TEXT("COOPÉRATION    /    CAMPAGNE")));
    if(roomDialog())return;
    if(menuBtn(943,26,208,55,c.nick)){u.roomEdit=1;u.editName=c.nick;}
    menuFace(c.pilot,1174,17,73);
    if(menuBtn(1261,26,285,55,fr(flight::Pilots[c.pilot].name),true)){u.heroMenu=true;u.roomHero=c.pilot;}
    tablet(120,151,1360,115,deep,brass);lock20(175,209,16,amber);
    label(lang(TEXT("Private or LAN invite"),TEXT("Invitation privée ou locale")),220,209,26,pearl,0,520);
    const bool pasted=!u.stagedInvite.IsEmpty();
    const bool paste=menuBtn(738,180,365,58,pasted?lang(TEXT("Code ready"),TEXT("Code collé")):lang(TEXT("Paste code"),TEXT("Coller le code")),pasted,false,true,6);
    if(paste||(!c.editing&&u.key==EKeys::V))request(Action::Paste);
    if(menuBtn(1118,180,141,58,lang(TEXT("Enter"),TEXT("Entrer")),true,false,pasted))request(Action::Join,1);
    if(menuBtn(1274,180,176,58,lang(TEXT("Paste & join"),TEXT("Coller et entrer"))))request(Action::Join);
    label(lang(TEXT("PUBLIC PARTIES"),TEXT("SALONS PUBLICS")),122,327,23,amber);
    if(hit(617,297,316,58))c.editing=true;
    else if(click)c.editing=false;
    if(c.editing){
        roomKeys(u.hostFilter,14);c.offset=0;
        if(esc||accept){c.editing=false;esc=accept=false;}
    }
    menuBtn(617,297,316,58,c.editing?u.hostFilter+TEXT(" |"):u.hostFilter.IsEmpty()?FString(lang(TEXT("Find a host"),TEXT("Chercher un hôte"))):u.hostFilter,c.editing);
    if(menuBtn(949,297,253,58,num(u.roomFilter)+(u.roomFilter==1?lang(TEXT("+ free seat"),TEXT("+ place libre")):lang(TEXT("+ free seats"),TEXT("+ places libres"))))||(!c.editing&&u.key==EKeys::F)){
        u.roomFilter=u.roomFilter%3+1;c.offset=0;
    }
    if(menuBtn(1218,297,262,58,lang(TEXT("R    Refresh"),TEXT("R    Actualiser")))||(!c.editing&&u.key==EKeys::R))request(Action::Refresh);
    TArray<int,TInlineAllocator<32>> indices;
    for(int j=0;j<c.rows.Num();++j)
        if(4-c.rows[j].seats>=u.roomFilter&&(u.hostFilter.IsEmpty()||c.rows[j].host.Contains(u.hostFilter)))indices.Add(j);
    c.offset=FMath::Clamp(c.offset,0,FMath::Max(0,indices.Num()-1)/4*4);
    const int count=FMath::Min(4,indices.Num()-c.offset);
    const bool unavailable=!c.listingError.IsEmpty();
    if(!count||unavailable){
        const bool filtered=!c.rows.IsEmpty()&&!unavailable;
        label(unavailable?lang(TEXT("Search unavailable. You can still paste a code."),TEXT("Recherche indisponible. Vous pouvez coller un code.")):
            c.searching?lang(TEXT("Searching…"),TEXT("Recherche en cours…")):filtered?lang(TEXT("No matching parties"),TEXT("Aucun résultat")):
            lang(TEXT("No open parties yet"),TEXT("Aucun salon ouvert pour le moment")),800,487,34,pearl,.5f,1240);
        if(filtered){
            if(menuBtn(591,546,418,60,lang(TEXT("Clear filters"),TEXT("Effacer les filtres")),true)){
                u.roomFilter=1;u.hostFilter.Reset();c.offset=0;
            }
        }else label(unavailable?c.listingError:FString(lang(TEXT("Only public parties in the lobby or camp are listed."),TEXT("Seuls les groupes publics au salon ou au camp apparaissent."))),800,565,23,fog,.5f,1230);
    }else{
        nav(count);u.focus=FMath::Clamp(u.focus,0,count-1);
        for(int i=0;i<count;++i){
            const int source=indices[c.offset+i];
            const auto& room=c.rows[source];
            const float y=382+i*93;
            const bool on=selected(i,120,y,1360,82);
            box(120,y,1360,82,on?azure:deep);rim20(120,y,1360,82,on?jade:steel);
            crest(171,y+41,22,amber);
            label(room.host,223,y+27,26,pearl,0,603);
            label(modeName(true),223,y+57,20,fog,0,610);
            for(int j=0;j<4;++j){
                if(j<room.seats)diamond(961+j*30,y+41,8,jade);
                else ring(961+j*30,y+41,8,fog,4,0,1.5f);
            }
            label(num(room.seats)+TEXT(" / 4"),1140,y+41,24,jade,.5f);
            if(menuBtn(1253,y+14,202,54,lang(TEXT("Join"),TEXT("Rejoindre")),true)||(!c.editing&&accept&&on))request(Action::SelectRoom,source);
        }
        if(indices.Num()>4){
            if(menuBtn(624,759,78,44,TEXT("<"))||dx<0)c.offset=FMath::Max(0,c.offset-4);
            if((menuBtn(898,759,78,44,TEXT(">"))||dx>0)&&c.offset+4<indices.Num())c.offset+=4;
            label(num(1+c.offset/4)+TEXT(" / ")+num((indices.Num()+3)/4),800,780,22,pearl,.5f);
        }
    }
    menuFoot();
    if(menuBack())request(Action::Leave);
    label(c.searching?FString(lang(TEXT("Searching…"),TEXT("Recherche en cours…"))):FString(lang(TEXT("Compatible public parties   ·   "),TEXT("Salons publics compatibles   ·   ")))+actVersion(),696,858,20,fog,.5f,741);
    if(menuBtn(1132,831,412,55,lang(TEXT("Rejoin last party"),TEXT("Retrouver mon groupe")),false,false,!c.lastJoined.IsEmpty()))request(Action::SelectRoom,-1);
}
void companyMenu(){
    auto& c=u.lobby;
    if(u.inCamp()){campMenu();return;}
    const bool online=u.page==Page::Lobby;
    const bool host=!online||c.host;
    const bool changing=host&&(!online||c.mask<=1);
    const bool pending=online&&c.pending;
    const int count=online?FMath::CountBits(uint32(c.mask)):1;
    const int selectedHero=c.resume?c.savedPilot:c.pilot;
    menuFrame(lang(TEXT("Your lobby"),TEXT("Votre salon")),!c.resume&&c.study?lang(TEXT("ACT I    /    RANDOM MAP"),TEXT("ACTE I    /    CARTE ALÉATOIRE")):lang(TEXT("CO-OP    /    CAMPAIGN"),TEXT("COOPÉRATION    /    CAMPAGNE")));
    if(roomDialog())return;
    auto restart=[&](int mode){
        u.roomRestart=mode;u.roomEdit=2;u.sound=2;
    };
    const bool saved=c.canResume&&(u.networkPrefs&4);
    if(host){
        if(menuBtn(662,30,211,47,lang(TEXT("New run"),TEXT("Nouvelle partie")),!c.resume,false,changing)&&c.resume)restart(c.local?2:0);
        if(menuBtn(885,30,185,47,lang(TEXT("Resume"),TEXT("Reprendre")),c.resume,false,changing&&saved)&&!c.resume)restart(c.local?4:3);
    }
    if(menuBtn(1091,30,266,47,c.nick,false,false,changing)){
        u.roomEdit=1;u.editName=c.nick;u.roomRestart=c.resume?(c.local?4:3):c.local?2:c.wantPublic?0:1;
    }
    label(num(count)+TEXT(" / 4"),1530,54,28,amber,1);
    menuFoot();
    if(menuBack()){
        if(online)request(Action::Leave);
        else set(Page::Home);
        return;
    }
    const bool canChange=host&&!c.resume;
    for(int i=0;i<3;++i){
        // Guests receive the host's published state, never the host's pending preference.
        const bool isPublic=(host?c.wantPublic:c.open)&&!c.resume;
        const bool on=i==2?c.local:!c.local&&(i==int(!isPublic));
        const bool enabled=!on&&canChange&&((i==2||c.local)?changing:!pending&&!c.listing);
        const auto* text=i==2?lang(TEXT("Local network"),TEXT("Réseau local")):i?lang(TEXT("Private"),TEXT("Privé")):lang(TEXT("Public"),TEXT("Public"));
        if(menuBtn(70+155*i,151,i==2?212:143,53,text,on,false,on||enabled,i==2?1:8+i)&&enabled){
            if(i==2||c.local)restart(i);
            else request(Action::Visibility);
        }
    }
    if(u.key==EKeys::V&&canChange&&!pending&&!c.local&&!c.listing)request(Action::Visibility);
    const bool invite=online&&!pending&&!c.code.IsEmpty();
    const FString state=pending?lang(TEXT("Connecting…   ·   22 s maximum"),TEXT("Connexion…   ·   22 s maximum")):
        !online?lang(TEXT("Offline   ·   Choose a network"),TEXT("Hors ligne   ·   Choisissez un réseau")):visibilityText();
    label(state,622,177,22,c.indexLate||!c.listingError.IsEmpty()?amber:jade,0,578);
    if(menuBtn(1231,146,299,61,lang(TEXT("Copy code"),TEXT("Copier le code")),true,false,invite,6))request(Action::Invite);
    bool all=c.ready&&(count>=2||c.resume);
    for(int i=0;i<4;++i){
        float x=70+369*i;
        const bool me=i==c.seat;
        const bool present=(online&&(c.mask&(1<<i)))||(!online&&i==0)||(pending&&host&&i==0);
        const auto& member=c.party[i];
        const bool isReady=me?c.ready:member.ready;
        const int hero=me?selectedHero:FMath::Clamp(member.pilot,0,8);
        if(present)all&=isReady;
        const bool hot=over(x,239,353,433);
        tablet(x,239,353,433,opacity(ink,.92f),me?amber:hot?jade:steel);
        if(present){
            atelierArt(13,x+5,244,343,421,.01f,.05f,.98f,.87f);
            fade(x+5,244,343,99,opacity(ink,.82f),opacity(ink,0),true);
            fade(x+5,420,343,222,opacity(ink,0),ink,true);box(x+5,642,343,23,ink);
            const float drift=u.access.reducedMotion?0:2.8f*FMath::Sin(u.time*1.38f+i);
            atelierArt(hero,x+23+drift,240,307,307);
        }else{
            ring(x+176,394,39,brass);ring(x+176,394,34,brass);
            line({x+161,394},{x+191,394},amber,3);line({x+176,379},{x+176,409},amber,3);
        }
        const FString seat=i?FString(lang(TEXT("SEAT 0"),TEXT("PLACE 0")))+num(i+1):FString(lang(TEXT("HOST"),TEXT("HÔTE")));
        label(me?seat+lang(TEXT(" · YOU"),TEXT(" · VOUS")):seat,x+176,276,22,me?amber:gilding,.5f);
        if(me){diamond(x+176,239,11,amber);diamond(x+176,672,11,amber);}
        const bool cycle=present&&me&&!pending&&!c.resume&&!c.unreadySeq;
        bool stepped=false;
        if(cycle)for(int d:{-1,1}){
            const float ax=x+176+135*d;
            const bool lit=over(ax-27,543,54,51);
            tablet(ax-27,543,54,51,lit?azure:deep,lit?jade:amber);
            arrow(ax,568,d,lit?jade:amber,11);
            if(click&&lit){
                c.ready=false;c.pilot=(c.pilot+d+9)%9;
                c.gear=u.collection.rack.kit(c.pilot);c.imprint=u.collection.rack.imprint(c.pilot);
                u.roomHero=c.pilot;u.sound=1;stepped=true;all=false;
            }
        }
        label(present?(me?c.nick:member.name):FString(lang(TEXT("Open seat"),TEXT("Place libre"))),x+176,535,29,pearl,.5f,315);
        label(present?fr(flight::Pilots[hero].name):FString(lang(TEXT("Co-op"),TEXT("Coopération"))),x+176,568,21,cycle?amber:fog,.5f,cycle?205:320);
        if(present){
            const Color tint=isReady?jade:amber;
            rim20(x+74,599,205,47,steel);
            if(isReady)diamond(x+103,622,5,jade);
            label(isReady?lang(TEXT("Ready"),TEXT("Prêt")):lang(TEXT("Waiting"),TEXT("En attente")),x+176,622,21,tint,.5f,170);
            if(cycle&&hot&&click&&!stepped){c.ready=false;u.heroMenu=true;u.roomHero=c.pilot;}
        }else if(menuBtn(x+74,599,205,47,lang(TEXT("Invite"),TEXT("Inviter")),hot,false,invite))request(Action::Invite);
    }
    if(pending)return;
    if(!online){
        if(menuBtn(1128,825,399,66,lang(TEXT("Open lobby"),TEXT("Ouvrir le salon")),false,true)||accept)request(c.local?Action::Local:Action::Host);
        if(menuBtn(80,708,288,58,lang(TEXT("Browse"),TEXT("Rejoindre"))))request(Action::Browse);
        return;
    }
    if(menuBtn(70,711,241,56,lang(TEXT("Change hero"),TEXT("Changer de héros")),false,false,!c.resume)){
        c.ready=false;u.heroMenu=true;u.roomHero=c.pilot;
    }
    if(!c.ready&&!c.resume&&dx){c.pilot=(c.pilot+dx+9)%9;c.gear=u.collection.rack.kit(c.pilot);c.imprint=u.collection.rack.imprint(c.pilot);}
    menuKits(selectedHero,327,714,!c.ready&&!c.resume&&!c.unreadySeq);
    const bool equipment=menuBtn(518,711,190,56,lang(TEXT("I   Armory"),TEXT("I   Armurerie")))||u.key==EKeys::I;
    const bool talents=menuBtn(721,711,161,56,TEXT("T   Talents"))||u.key==EKeys::T;
    const bool mastery=menuBtn(895,711,190,56,lang(TEXT("F   Masteries"),TEXT("F   Maîtrises")))||u.key==EKeys::F;
    inspectButton(1098,714,183,true);
    if(equipment||talents||mastery){
        c.ready=false;u.back=u.page;u.atelierEntry=0;
        if(talents)u.treeHero=selectedHero;
        set(talents?Page::Tree:mastery?Page::Workshop:Page::Armory);return;
    }
    if(menuBtn(1294,711,234,56,lang(TEXT("B   Visit camp"),TEXT("B   Campement")))||u.key==EKeys::B){
        c.camp=true;c.table=false;c.destination=-1;return;
    }
    nav(host?2:1);
    const auto* message=!c.listingError.IsEmpty()?lang(TEXT("Listing failed. Share your code."),TEXT("Publication impossible. Partagez le code.")):
        c.resume?c.checkpointCampaign?lang(TEXT("Missing allies may rejoin later."),TEXT("Les absents peuvent rejoindre plus tard.")):lang(TEXT("Original party required"),TEXT("Groupe d’origine requis")):
        !host?lang(TEXT("The host starts the run."),TEXT("L’hôte lance la partie.")):
        count<2?lang(TEXT("Invite at least one ally."),TEXT("Invitez au moins un allié.")):
        all?lang(TEXT("Your party is ready."),TEXT("Votre groupe est prêt.")):lang(TEXT("All players must be ready."),TEXT("Tous les joueurs doivent être prêts."));
    label(message,589,859,21,fog,.5f,661);
    if(button(0,c.unreadySeq?lang(TEXT("Updating…"),TEXT("Mise à jour…")):c.ready?lang(TEXT("Ready · Cancel"),TEXT("Prêt · Annuler")):lang(TEXT("Ready up"),TEXT("Je suis prêt")),930,830,245,58,!c.unreadySeq,jade)&&!c.unreadySeq)c.ready=!c.ready;
    if(host&&(menuBtn(1193,826,340,66,lang(TEXT("Start run"),TEXT("Lancer la partie")),u.focus==1,true,all,2)||(accept&&u.focus==1))&&all)request(Action::Launch);
}
